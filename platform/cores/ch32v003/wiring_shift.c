/*
 * wiring_shift.c - shiftOut(), shiftIn()
 * SPDX-License-Identifier: MIT
 */
#include "Arduino.h"

void shiftOut(uint8_t dataPin, uint8_t clockPin, uint8_t bitOrder, uint8_t val)
{
    for (uint8_t i = 0; i < 8; i++) {
        if (bitOrder == LSBFIRST) {
            digitalWrite(dataPin, val & 1);
            val >>= 1;
        } else {
            digitalWrite(dataPin, (val & 0x80) != 0);
            val <<= 1;
        }
        digitalWrite(clockPin, HIGH);
        digitalWrite(clockPin, LOW);
    }
}

uint8_t shiftIn(uint8_t dataPin, uint8_t clockPin, uint8_t bitOrder)
{
    uint8_t value = 0;
    for (uint8_t i = 0; i < 8; i++) {
        digitalWrite(clockPin, HIGH);
        if (bitOrder == LSBFIRST) {
            value |= (uint8_t)(digitalRead(dataPin) << i);
        } else {
            value |= (uint8_t)(digitalRead(dataPin) << (7 - i));
        }
        digitalWrite(clockPin, LOW);
    }
    return value;
}
