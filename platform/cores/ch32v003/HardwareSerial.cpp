/*
 * HardwareSerial.cpp - USART1 driver
 * SPDX-License-Identifier: MIT
 */
#include "Arduino.h"
#include "HardwareSerial.h"
#include "wiring_private.h"

/* USART STATR */
#define U_STATR_ORE   (1u << 3)
#define U_STATR_RXNE  (1u << 5)
#define U_STATR_TC    (1u << 6)
#define U_STATR_TXE   (1u << 7)
/* USART CTLR1 */
#define U_CTLR1_RE     (1u << 2)
#define U_CTLR1_TE     (1u << 3)
#define U_CTLR1_RXNEIE (1u << 5)
#define U_CTLR1_PS     (1u << 9)
#define U_CTLR1_PCE    (1u << 10)
#define U_CTLR1_M      (1u << 12)
#define U_CTLR1_UE     (1u << 13)

HardwareSerial Serial;

static int serial_stdout_write(const char *buf, int len)
{
    Serial.write((const uint8_t *)buf, (size_t)len);
    return len;
}

void HardwareSerial::begin(unsigned long baud, uint16_t config)
{
    if (baud == 0) baud = 115200;

    RCC->APB2PCENR |= CH32_RCC_APB2_USART1 | CH32_RCC_APB2_GPIOD | CH32_RCC_APB2_AFIO;

    /* PD5 = TX (代替機能 push-pull), PD6 = RX (入力プルアップ) */
    ch32_pin_config(PIN_SERIAL_TX, CH32_GPIO_AF_PP);
    GpioOf(PIN_SERIAL_RX)->BSHR = 1UL << (PIN_SERIAL_RX & 0x0F);
    ch32_pin_config(PIN_SERIAL_RX, CH32_GPIO_IN_PUPD);

    USART1->CTLR1 = 0;
    USART1->CTLR2 = ((config & 0x03u) == 0x02u) ? (2u << 12) : 0u; /* STOP[13:12] */
    USART1->CTLR3 = 0;
    USART1->BRR = (uint32_t)((F_CPU + baud / 2) / baud);

    uint32_t c1 = U_CTLR1_TE | U_CTLR1_RE | U_CTLR1_RXNEIE;
    uint32_t parity = (config >> 4) & 0x03u;
    if (parity != 0) {
        c1 |= U_CTLR1_M | U_CTLR1_PCE;   /* 8bit データ + パリティ = 9bit 長 */
        if (parity == 2) c1 |= U_CTLR1_PS;
    }

    _rx_head = 0;
    _rx_tail = 0;
    USART1->CTLR1 = c1 | U_CTLR1_UE;
    NVIC_EnableIRQ(USART1_IRQn);

    _begun = true;
    ch32_stdout_write = serial_stdout_write;
}

void HardwareSerial::end()
{
    if (!_begun) return;
    flush();
    NVIC_DisableIRQ(USART1_IRQn);
    USART1->CTLR1 = 0;
    _begun = false;
    _rx_head = _rx_tail = 0;
    ch32_stdout_write = 0;
}

int HardwareSerial::available(void)
{
    return (int)((uint16_t)(SERIAL_RX_BUFFER_SIZE + _rx_head - _rx_tail) % SERIAL_RX_BUFFER_SIZE);
}

int HardwareSerial::peek(void)
{
    if (_rx_head == _rx_tail) return -1;
    return _rx_buffer[_rx_tail];
}

int HardwareSerial::read(void)
{
    if (_rx_head == _rx_tail) return -1;
    uint8_t c = _rx_buffer[_rx_tail];
    _rx_tail = (uint16_t)((_rx_tail + 1) % SERIAL_RX_BUFFER_SIZE);
    return c;
}

int HardwareSerial::availableForWrite(void)
{
    if (!_begun) return 0;
    return (USART1->STATR & U_STATR_TXE) ? 1 : 0;
}

void HardwareSerial::flush(void)
{
    if (!_begun) return;
    while (!(USART1->STATR & U_STATR_TC)) {
    }
}

size_t HardwareSerial::write(uint8_t c)
{
    if (!_begun) return 0;   /* begin() 前に書くと USART が止まっていて永久待ちになるので捨てる */
    while (!(USART1->STATR & U_STATR_TXE)) {
    }
    USART1->DATAR = c;
    return 1;
}

size_t HardwareSerial::write(const uint8_t *buffer, size_t size)
{
    if (!_begun) return 0;
    for (size_t i = 0; i < size; i++) {
        while (!(USART1->STATR & U_STATR_TXE)) {
        }
        USART1->DATAR = buffer[i];
    }
    return size;
}

void HardwareSerial::_rx_complete_irq(uint8_t c)
{
    uint16_t next = (uint16_t)((_rx_head + 1) % SERIAL_RX_BUFFER_SIZE);
    if (next != _rx_tail) {     /* 満杯なら捨てる */
        _rx_buffer[_rx_head] = c;
        _rx_head = next;
    }
}

extern "C" void USART1_IRQHandler(void) CH32_ISR;
extern "C" void USART1_IRQHandler(void)
{
    uint32_t sr = USART1->STATR;
    if (sr & (U_STATR_RXNE | U_STATR_ORE)) {
        uint8_t c = (uint8_t)USART1->DATAR;  /* STATR→DATAR の読み出しで RXNE/ORE がクリアされる */
        Serial._rx_complete_irq(c);
    }
}

/* main.c の weak 版を置き換える (Serial を使うスケッチのときだけリンクされる) */
extern "C" void serialEventRun(void)
{
    if (serialEvent && Serial.available()) serialEvent();
}
