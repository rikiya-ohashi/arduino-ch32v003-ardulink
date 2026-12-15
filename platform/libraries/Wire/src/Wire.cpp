/*
 * Wire.cpp - I2C master for CH32V003
 *
 * I2C1 は STM32F1 系と同じ構造 (CTLR1/CTLR2/STAR1/STAR2/CKCFGR)。
 * SB→ADDR→TxE/BTF (送信), ADDR→RxNE (受信) をポーリングで処理する。
 *
 * SPDX-License-Identifier: MIT
 */
#include "Wire.h"
#include "wiring_private.h"

#define W_CTLR1_PE    0x0001u
#define W_CTLR1_START 0x0100u
#define W_CTLR1_STOP  0x0200u
#define W_CTLR1_ACK   0x0400u

#define W_STAR1_SB    0x0001u
#define W_STAR1_ADDR  0x0002u
#define W_STAR1_BTF   0x0004u
#define W_STAR1_RXNE  0x0040u
#define W_STAR1_TXE   0x0080u
#define W_STAR1_BERR  0x0100u
#define W_STAR1_ARLO  0x0200u
#define W_STAR1_AF    0x0400u

#define W_STAR2_BUSY  0x0002u

/* waitStar1() の結果 */
#define WAIT_OK      0
#define WAIT_NACK    1
#define WAIT_TIMEOUT 2
#define WAIT_BUSERR  3

TwoWire Wire;

void TwoWire::hwInit(void)
{
    RCC->APB1PRSTR |= CH32_RCC_APB1_I2C1;
    RCC->APB1PRSTR &= ~CH32_RCC_APB1_I2C1;

    I2C1->CTLR1 = 0;
    I2C1->CTLR2 = (uint16_t)((F_CPU / 1000000UL) & 0x3Fu); /* FREQ = PCLK[MHz] */

    uint32_t ccr;
    if (_clock <= 100000UL) {
        ccr = F_CPU / (2UL * _clock);                 /* 標準モード: Thigh = Tlow */
        if (ccr < 4) ccr = 4;
        I2C1->CKCFGR = (uint16_t)(ccr & 0x0FFFu);
    } else {
        ccr = F_CPU / (3UL * _clock);                 /* 高速モード: Tlow/Thigh = 2 */
        if (ccr < 1) ccr = 1;
        I2C1->CKCFGR = (uint16_t)(0x8000u | (ccr & 0x0FFFu));
    }
    I2C1->CTLR1 = W_CTLR1_PE;
    _pendingRestart = false;
}

void TwoWire::begin(void)
{
    RCC->APB2PCENR |= CH32_RCC_APB2_GPIOC | CH32_RCC_APB2_AFIO;
    RCC->APB1PCENR |= CH32_RCC_APB1_I2C1;
    ch32_pin_config(PIN_WIRE_SDA, CH32_GPIO_AF_OD);
    ch32_pin_config(PIN_WIRE_SCL, CH32_GPIO_AF_OD);
    hwInit();
    _rxIdx = _rxLen = 0;
    _txLen = 0;
    _begun = true;
}

void TwoWire::end(void)
{
    if (!_begun) return;
    I2C1->CTLR1 = 0;
    RCC->APB1PCENR &= ~CH32_RCC_APB1_I2C1;
    ch32_pin_config(PIN_WIRE_SDA, CH32_GPIO_IN_FLOATING);
    ch32_pin_config(PIN_WIRE_SCL, CH32_GPIO_IN_FLOATING);
    _begun = false;
}

void TwoWire::setClock(uint32_t clock)
{
    _clock = clock ? clock : 100000UL;
    if (_clock > 400000UL) _clock = 400000UL;
    if (_begun) hwInit();
}

void TwoWire::setWireTimeout(uint32_t timeout_us, bool reset_with_timeout)
{
    _timeoutUs = timeout_us;
    _resetOnTimeout = reset_with_timeout;
    _timeoutFlag = false;
}

bool TwoWire::waitBusFree(void)
{
    uint32_t start = micros();
    while (I2C1->STAR2 & W_STAR2_BUSY) {
        if (_timeoutUs && (uint32_t)(micros() - start) > _timeoutUs) return false;
    }
    return true;
}

uint8_t TwoWire::waitStar1(uint16_t mask)
{
    uint32_t start = micros();
    for (;;) {
        uint16_t s = (uint16_t)I2C1->STAR1;
        if (s & mask) return WAIT_OK;
        if (s & W_STAR1_AF) return WAIT_NACK;
        if (s & (W_STAR1_BERR | W_STAR1_ARLO)) return WAIT_BUSERR;
        if (_timeoutUs && (uint32_t)(micros() - start) > _timeoutUs) return WAIT_TIMEOUT;
    }
}

/* エラー時の後始末: STOP を出してエラーフラグを落とす */
uint8_t TwoWire::fail(uint8_t code)
{
    I2C1->CTLR1 |= W_CTLR1_STOP;
    I2C1->STAR1 = (uint16_t)~(W_STAR1_AF | W_STAR1_BERR | W_STAR1_ARLO); /* rc_w0 */
    _pendingRestart = false;
    if (code == 5) {
        _timeoutFlag = true;
        if (_resetOnTimeout) hwInit();
    } else if (code == 4) {
        hwInit();
    }
    return code;
}

static uint8_t wait_to_code(uint8_t w, uint8_t nack_code)
{
    if (w == WAIT_NACK) return nack_code;
    if (w == WAIT_TIMEOUT) return 5;
    return 4;
}

uint8_t TwoWire::masterWrite(uint8_t address, const uint8_t *data, size_t len, bool sendStop)
{
    uint8_t w;

    if (!_begun) return 4;
    if (!_pendingRestart && !waitBusFree()) {
        _timeoutFlag = true;
        hwInit();
        return 5;
    }

    I2C1->CTLR1 |= W_CTLR1_START;
    if ((w = waitStar1(W_STAR1_SB)) != WAIT_OK) return fail(wait_to_code(w, 4));

    I2C1->DATAR = (uint8_t)(address << 1);
    if ((w = waitStar1(W_STAR1_ADDR)) != WAIT_OK) return fail(wait_to_code(w, 2));
    (void)I2C1->STAR2; /* STAR1 → STAR2 の読み出しで ADDR クリア */

    for (size_t i = 0; i < len; i++) {
        if ((w = waitStar1(W_STAR1_TXE)) != WAIT_OK) return fail(wait_to_code(w, 3));
        I2C1->DATAR = data[i];
    }
    if (len > 0) {
        if ((w = waitStar1(W_STAR1_BTF)) != WAIT_OK) return fail(wait_to_code(w, 3));
    }

    if (sendStop) {
        I2C1->CTLR1 |= W_CTLR1_STOP;
        _pendingRestart = false;
    } else {
        _pendingRestart = true; /* 次の START はリピーテッドスタートになる */
    }
    return 0;
}

void TwoWire::beginTransmission(uint8_t address)
{
    _txAddr = address;
    _txLen = 0;
    _transmitting = true;
}

uint8_t TwoWire::endTransmission(uint8_t sendStop)
{
    uint8_t r = masterWrite(_txAddr, _txBuf, _txLen, sendStop != 0);
    _txLen = 0;
    _transmitting = false;
    return r;
}

size_t TwoWire::write(uint8_t data)
{
    if (!_transmitting) return 0;
    if (_txLen >= WIRE_BUFFER_SIZE) {
        setWriteError();
        return 0;
    }
    _txBuf[_txLen++] = data;
    return 1;
}

size_t TwoWire::write(const uint8_t *data, size_t quantity)
{
    size_t i;
    for (i = 0; i < quantity; i++) {
        if (!write(data[i])) break;
    }
    return i;
}

uint8_t TwoWire::requestFrom(uint8_t address, uint8_t quantity, uint8_t sendStop)
{
    uint8_t w;

    _rxIdx = 0;
    _rxLen = 0;
    if (!_begun || quantity == 0) return 0;
    if (quantity > WIRE_BUFFER_SIZE) quantity = WIRE_BUFFER_SIZE;

    if (!_pendingRestart && !waitBusFree()) {
        _timeoutFlag = true;
        hwInit();
        return 0;
    }

    I2C1->CTLR1 |= W_CTLR1_ACK;
    I2C1->CTLR1 |= W_CTLR1_START;
    if ((w = waitStar1(W_STAR1_SB)) != WAIT_OK) {
        fail(wait_to_code(w, 4));
        return 0;
    }

    I2C1->DATAR = (uint8_t)((address << 1) | 1u);
    if ((w = waitStar1(W_STAR1_ADDR)) != WAIT_OK) {
        fail(wait_to_code(w, 2));
        return 0;
    }

    if (quantity == 1) {
        /* 1 バイト受信: ADDR クリア前に ACK を落とし、直後に STOP を予約する */
        I2C1->CTLR1 &= ~W_CTLR1_ACK;
        uint32_t irq = ch32_irq_save();
        (void)I2C1->STAR2;
        if (sendStop) I2C1->CTLR1 |= W_CTLR1_STOP;
        ch32_irq_restore(irq);

        if ((w = waitStar1(W_STAR1_RXNE)) != WAIT_OK) {
            fail(wait_to_code(w, 4));
            return 0;
        }
        _rxBuf[0] = (uint8_t)I2C1->DATAR;
        _rxLen = 1;
    } else {
        (void)I2C1->STAR2;
        for (uint8_t i = 0; i < quantity; i++) {
            if ((w = waitStar1(W_STAR1_RXNE)) != WAIT_OK) {
                fail(wait_to_code(w, 4));
                _rxLen = i;
                return i;
            }
            _rxBuf[i] = (uint8_t)I2C1->DATAR;
            if (i == quantity - 2) {
                /* 最後の 1 バイトを受信中に NACK と STOP を予約する */
                I2C1->CTLR1 &= ~W_CTLR1_ACK;
                if (sendStop) I2C1->CTLR1 |= W_CTLR1_STOP;
            }
        }
        _rxLen = quantity;
    }

    _pendingRestart = (sendStop == 0);
    return _rxLen;
}

int TwoWire::available(void)
{
    return _rxLen - _rxIdx;
}

int TwoWire::read(void)
{
    if (_rxIdx < _rxLen) return _rxBuf[_rxIdx++];
    return -1;
}

int TwoWire::peek(void)
{
    if (_rxIdx < _rxLen) return _rxBuf[_rxIdx];
    return -1;
}
