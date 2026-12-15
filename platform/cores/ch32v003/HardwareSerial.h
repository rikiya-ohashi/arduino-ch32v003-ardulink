/*
 * HardwareSerial.h - USART1 (TX=PD5, RX=PD6)
 *
 * 送信はブロッキング (RAM 節約のため送信バッファなし)、受信は割り込み + リングバッファ。
 * Serial.begin() 後は printf()/putchar() の出力も Serial に流れる。
 *
 * SPDX-License-Identifier: MIT
 */
#ifndef HardwareSerial_h
#define HardwareSerial_h

#include <inttypes.h>
#include "Stream.h"

#ifndef SERIAL_RX_BUFFER_SIZE
#define SERIAL_RX_BUFFER_SIZE 64
#endif

/* config: bit[1:0] = stop (0:1bit, 2:2bit), bit[5:4] = parity (0:none, 1:even, 2:odd) */
#define SERIAL_8N1 0x00
#define SERIAL_8N2 0x02
#define SERIAL_8E1 0x10
#define SERIAL_8E2 0x12
#define SERIAL_8O1 0x20
#define SERIAL_8O2 0x22

class HardwareSerial : public Stream
{
  public:
    HardwareSerial() {}

    void begin(unsigned long baud) { begin(baud, SERIAL_8N1); }
    void begin(unsigned long baud, uint16_t config);
    void end();

    int available(void) override;
    int peek(void) override;
    int read(void) override;
    int availableForWrite(void) override;
    void flush(void) override;
    size_t write(uint8_t c) override;
    size_t write(const uint8_t *buffer, size_t size) override;
    inline size_t write(unsigned long n) { return write((uint8_t)n); }
    inline size_t write(long n) { return write((uint8_t)n); }
    inline size_t write(unsigned int n) { return write((uint8_t)n); }
    inline size_t write(int n) { return write((uint8_t)n); }
    using Print::write;

    operator bool() { return true; }

    /* 割り込みハンドラから呼ばれる (ユーザーは使わない) */
    void _rx_complete_irq(uint8_t c);

  private:
    volatile uint16_t _rx_head = 0;
    volatile uint16_t _rx_tail = 0;
    uint8_t _rx_buffer[SERIAL_RX_BUFFER_SIZE] = {};
    bool _begun = false;
};

extern HardwareSerial Serial;

/* スケッチで定義すると loop() の後に呼ばれる */
extern void serialEvent(void) __attribute__((weak));

#endif
