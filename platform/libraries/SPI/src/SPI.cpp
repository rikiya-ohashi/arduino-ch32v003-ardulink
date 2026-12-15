/*
 * SPI.cpp - SPI master for CH32V003
 * SPDX-License-Identifier: MIT
 */
#include "SPI.h"
#include "wiring_private.h"

#define S_CTLR1_MSTR 0x0004u
#define S_CTLR1_SPE  0x0040u
#define S_CTLR1_LSB  0x0080u
#define S_CTLR1_SSI  0x0100u
#define S_CTLR1_SSM  0x0200u
#define S_CFG_MASK   (0x0038u | S_CTLR1_LSB | 0x0003u) /* BR | LSBFIRST | CPOL/CPHA */

#define S_STATR_RXNE 0x0001u
#define S_STATR_TXE  0x0002u
#define S_STATR_BSY  0x0080u

SPIClass SPI;

void SPIClass::apply(uint16_t cfg)
{
    _cfg = (uint16_t)(cfg & S_CFG_MASK);
    if (SPI1->CTLR1 & S_CTLR1_SPE) {
        while (!(SPI1->STATR & S_STATR_TXE)) {
        }
        while (SPI1->STATR & S_STATR_BSY) {
        }
    }
    SPI1->CTLR1 = 0; /* 設定変更は SPE=0 で行う */
    SPI1->CTLR1 = (uint16_t)(_cfg | S_CTLR1_MSTR | S_CTLR1_SSM | S_CTLR1_SSI);
    SPI1->CTLR1 = (uint16_t)(_cfg | S_CTLR1_MSTR | S_CTLR1_SSM | S_CTLR1_SSI | S_CTLR1_SPE);
}

void SPIClass::begin(void)
{
    RCC->APB2PCENR |= CH32_RCC_APB2_GPIOC | CH32_RCC_APB2_AFIO | CH32_RCC_APB2_SPI1;
    ch32_pin_config(PIN_SPI_SCK, CH32_GPIO_AF_PP_FAST);
    ch32_pin_config(PIN_SPI_MOSI, CH32_GPIO_AF_PP_FAST);
    ch32_pin_config(PIN_SPI_MISO, CH32_GPIO_IN_FLOATING);

    if (!_configured) {
        SPISettings def;
        _cfg = def.cfg;
        _order = def.order;
        _configured = true;
    }
    apply(_cfg);
}

void SPIClass::end(void)
{
    while (SPI1->STATR & S_STATR_BSY) {
    }
    SPI1->CTLR1 = 0;
    RCC->APB2PCENR &= ~CH32_RCC_APB2_SPI1;
    ch32_pin_config(PIN_SPI_SCK, CH32_GPIO_IN_FLOATING);
    ch32_pin_config(PIN_SPI_MOSI, CH32_GPIO_IN_FLOATING);
}

void SPIClass::beginTransaction(SPISettings settings)
{
    _order = settings.order;
    _configured = true;
    if (settings.cfg != _cfg || !(SPI1->CTLR1 & S_CTLR1_SPE)) apply(settings.cfg);
}

uint8_t SPIClass::transfer(uint8_t data)
{
    while (!(SPI1->STATR & S_STATR_TXE)) {
    }
    SPI1->DATAR = data;
    while (!(SPI1->STATR & S_STATR_RXNE)) {
    }
    return (uint8_t)SPI1->DATAR;
}

uint16_t SPIClass::transfer16(uint16_t data)
{
    uint8_t hi, lo;
    if (_order == LSBFIRST) {
        lo = transfer((uint8_t)(data & 0xFF));
        hi = transfer((uint8_t)(data >> 8));
    } else {
        hi = transfer((uint8_t)(data >> 8));
        lo = transfer((uint8_t)(data & 0xFF));
    }
    return (uint16_t)((hi << 8) | lo);
}

void SPIClass::transfer(void *buf, size_t count)
{
    uint8_t *p = (uint8_t *)buf;
    while (count--) {
        *p = transfer(*p);
        p++;
    }
}

void SPIClass::setBitOrder(uint8_t bitOrder)
{
    _order = bitOrder;
    uint16_t cfg = (uint16_t)(_cfg & ~S_CTLR1_LSB);
    if (bitOrder == LSBFIRST) cfg |= S_CTLR1_LSB;
    apply(cfg);
}

void SPIClass::setDataMode(uint8_t dataMode)
{
    apply((uint16_t)((_cfg & ~0x0003u) | (dataMode & 0x03u)));
}

void SPIClass::setClockDivider(uint8_t clockDiv)
{
    apply((uint16_t)((_cfg & ~0x0038u) | ((clockDiv & 0x07u) << 3)));
}
