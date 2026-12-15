/*
 * SPI.h - SPI master for CH32V003 (SPI1: SCK=PC5, MOSI=PC6, MISO=PC7)
 *
 * CS (SS) はソフトウェア制御。SPI クロックは F_CPU / 2^n (n=1..8) から
 * 指定値以下で最も速いものが選ばれる (48 MHz 時: 24, 12, 6, 3 MHz ...)。
 *
 * SPDX-License-Identifier: MIT
 */
#ifndef _SPI_H_INCLUDED
#define _SPI_H_INCLUDED

#include <Arduino.h>

#define SPI_HAS_TRANSACTION 1

/* CTLR1 の CPOL(bit1)/CPHA(bit0) にそのまま対応 */
#define SPI_MODE0 0x00
#define SPI_MODE1 0x01
#define SPI_MODE2 0x02
#define SPI_MODE3 0x03

/* CTLR1 の BR[2:0] (F_CPU / 2^(BR+1)) */
#define SPI_CLOCK_DIV2   0x00
#define SPI_CLOCK_DIV4   0x01
#define SPI_CLOCK_DIV8   0x02
#define SPI_CLOCK_DIV16  0x03
#define SPI_CLOCK_DIV32  0x04
#define SPI_CLOCK_DIV64  0x05
#define SPI_CLOCK_DIV128 0x06
#define SPI_CLOCK_DIV256 0x07

class SPISettings
{
  public:
    SPISettings(uint32_t clock, uint8_t bitOrder, uint8_t dataMode) { init(clock, bitOrder, dataMode); }
    SPISettings() { init(4000000UL, MSBFIRST, SPI_MODE0); }

  private:
    void init(uint32_t clock, uint8_t bitOrder, uint8_t dataMode)
    {
        uint8_t br = 0;
        while (br < 7 && ((uint32_t)F_CPU >> (br + 1)) > clock) br++;
        cfg = (uint16_t)((br << 3) | (bitOrder == LSBFIRST ? 0x80u : 0u) | (dataMode & 0x03u));
        order = bitOrder;
    }
    uint16_t cfg = 0;
    uint8_t order = MSBFIRST;
    friend class SPIClass;
};

class SPIClass
{
  public:
    SPIClass() {}

    void begin(void);
    void end(void);

    void beginTransaction(SPISettings settings);
    void endTransaction(void) {}

    uint8_t transfer(uint8_t data);
    uint16_t transfer16(uint16_t data);
    void transfer(void *buf, size_t count);

    /* 旧 API */
    void setBitOrder(uint8_t bitOrder);
    void setDataMode(uint8_t dataMode);
    void setClockDivider(uint8_t clockDiv);

    void usingInterrupt(int interruptNumber) { (void)interruptNumber; }
    void notUsingInterrupt(int interruptNumber) { (void)interruptNumber; }
    void attachInterrupt(void) {}
    void detachInterrupt(void) {}

  private:
    void apply(uint16_t cfg);
    uint16_t _cfg = 0;
    uint8_t _order = MSBFIRST;
    bool _configured = false;
};

extern SPIClass SPI;

#endif
