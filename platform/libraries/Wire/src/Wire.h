/*
 * Wire.h - I2C master for CH32V003 (I2C1, SDA=PC1, SCL=PC2)
 *
 * Arduino Wire 互換 (マスターのみ)。SDA/SCL には外付けプルアップ (4.7k 程度) が必要。
 * endTransmission() の戻り値:
 *   0 成功 / 1 バッファ超過 / 2 アドレスで NACK / 3 データで NACK / 4 その他 / 5 タイムアウト
 *
 * SPDX-License-Identifier: MIT
 */
#ifndef TwoWire_h
#define TwoWire_h

#include <Arduino.h>

#ifndef WIRE_BUFFER_SIZE
#define WIRE_BUFFER_SIZE 32
#endif
#define BUFFER_LENGTH WIRE_BUFFER_SIZE

#define WIRE_HAS_END 1
#define WIRE_HAS_TIMEOUT 1

class TwoWire : public Stream
{
  public:
    TwoWire() {}

    void begin(void);
    void begin(uint8_t address) { (void)address; begin(); } /* スレーブ非対応 */
    void begin(int address) { begin((uint8_t)address); }
    void end(void);
    void setClock(uint32_t clock);

    void setWireTimeout(uint32_t timeout_us = 25000, bool reset_with_timeout = false);
    bool getWireTimeoutFlag(void) { return _timeoutFlag; }
    void clearWireTimeoutFlag(void) { _timeoutFlag = false; }

    void beginTransmission(uint8_t address);
    void beginTransmission(int address) { beginTransmission((uint8_t)address); }
    uint8_t endTransmission(void) { return endTransmission((uint8_t)1); }
    uint8_t endTransmission(uint8_t sendStop);

    uint8_t requestFrom(uint8_t address, uint8_t quantity) { return requestFrom(address, quantity, (uint8_t)1); }
    uint8_t requestFrom(uint8_t address, uint8_t quantity, uint8_t sendStop);
    uint8_t requestFrom(int address, int quantity) { return requestFrom((uint8_t)address, (uint8_t)quantity, (uint8_t)1); }
    uint8_t requestFrom(int address, int quantity, int sendStop)
    {
        return requestFrom((uint8_t)address, (uint8_t)quantity, (uint8_t)sendStop);
    }

    size_t write(uint8_t data) override;
    size_t write(const uint8_t *data, size_t quantity) override;
    inline size_t write(unsigned long n) { return write((uint8_t)n); }
    inline size_t write(long n) { return write((uint8_t)n); }
    inline size_t write(unsigned int n) { return write((uint8_t)n); }
    inline size_t write(int n) { return write((uint8_t)n); }
    using Print::write;

    int available(void) override;
    int read(void) override;
    int peek(void) override;
    void flush(void) override {}

  private:
    void hwInit(void);
    bool waitBusFree(void);
    uint8_t waitStar1(uint16_t mask);
    uint8_t fail(uint8_t code);
    uint8_t masterWrite(uint8_t address, const uint8_t *data, size_t len, bool sendStop);

    uint8_t _rxBuf[WIRE_BUFFER_SIZE] = {};
    uint8_t _rxIdx = 0;
    uint8_t _rxLen = 0;
    uint8_t _txBuf[WIRE_BUFFER_SIZE] = {};
    uint8_t _txLen = 0;
    uint8_t _txAddr = 0;
    bool _transmitting = false;
    bool _begun = false;
    bool _pendingRestart = false;
    bool _timeoutFlag = false;
    bool _resetOnTimeout = false;
    uint32_t _clock = 100000;
    uint32_t _timeoutUs = 25000;
};

extern TwoWire Wire;

#endif
