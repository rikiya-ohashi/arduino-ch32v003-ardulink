/*
 * Arduino.h - Arduino API for CH32V003 (ch32fun based core)
 * SPDX-License-Identifier: MIT
 */
#ifndef Arduino_h
#define Arduino_h

/* C ライブラリのヘッダは ch32fun.h より先に読み込む。
 * (ch32fun.h は extern "C" の中で標準ヘッダを include する箇所があるため、
 *  C++ 用のラッパーヘッダを先に確定させておく) */
#include <stdint.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdarg.h>
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>

#include "ch32fun.h"

#include "avr/pgmspace.h"

/* ch32fun / WCH ヘッダ由来の同名マクロがあっても Arduino の値に揃える */
#undef HIGH
#undef LOW
#undef INPUT
#undef OUTPUT
#undef INPUT_PULLUP
#undef INPUT_PULLDOWN
#undef CHANGE
#undef FALLING
#undef RISING
#undef LSBFIRST
#undef MSBFIRST

#ifndef F_CPU
#define F_CPU FUNCONF_SYSTEM_CORE_CLOCK
#endif

#ifdef __cplusplus
extern "C" {
#endif

/* ---------------------------------------------------------------------------
 * Constants
 * ------------------------------------------------------------------------- */
#define HIGH 0x1
#define LOW  0x0

#define INPUT             0x0
#define OUTPUT            0x1
#define INPUT_PULLUP      0x2
#define INPUT_PULLDOWN    0x3
#define OUTPUT_OPEN_DRAIN 0x4
#define INPUT_ANALOG      0x5

#define PI          3.1415926535897932384626433832795
#define HALF_PI     1.5707963267948966192313216916398
#define TWO_PI      6.283185307179586476925286766559
#define DEG_TO_RAD  0.017453292519943295769236907684886
#define RAD_TO_DEG  57.295779513082320876798154814105
#define EULER       2.718281828459045235360287471352

#define LSBFIRST 0
#define MSBFIRST 1

#define CHANGE  1
#define FALLING 2
#define RISING  3

/* analogReference() 用 (CH32V003 の ADC 基準は VDD のみ) */
#ifndef DEFAULT
#define DEFAULT 0
#endif

#define NOT_A_PIN         0xFF
#define NOT_A_PORT        0xFF
#define NOT_AN_INTERRUPT  (-1)

/* ---------------------------------------------------------------------------
 * Macros
 * ------------------------------------------------------------------------- */
#ifndef __cplusplus
#ifndef min
#define min(a, b) ((a) < (b) ? (a) : (b))
#endif
#ifndef max
#define max(a, b) ((a) > (b) ? (a) : (b))
#endif
#endif

#define constrain(amt, low, high) ((amt) < (low) ? (low) : ((amt) > (high) ? (high) : (amt)))
#define radians(deg) ((deg) * DEG_TO_RAD)
#define degrees(rad) ((rad) * RAD_TO_DEG)
#define sq(x)        ((x) * (x))

#define lowByte(w)  ((uint8_t)((w) & 0xff))
#define highByte(w) ((uint8_t)((w) >> 8))

#define bitRead(value, bit)            (((value) >> (bit)) & 0x01)
#define bitSet(value, bit)             ((value) |= (1UL << (bit)))
#define bitClear(value, bit)           ((value) &= ~(1UL << (bit)))
#define bitToggle(value, bit)          ((value) ^= (1UL << (bit)))
#define bitWrite(value, bit, bitvalue) ((bitvalue) ? bitSet(value, bit) : bitClear(value, bit))
#define bit(b)                         (1UL << (b))
#ifndef _BV
#define _BV(b)                         (1UL << (b))
#endif

#define interrupts()   __enable_irq()
#define noInterrupts() __disable_irq()

#define clockCyclesPerMicrosecond()  (F_CPU / 1000000L)
#define clockCyclesToMicroseconds(a) ((a) / clockCyclesPerMicrosecond())
#define microsecondsToClockCycles(a) ((a) * clockCyclesPerMicrosecond())

/* ---------------------------------------------------------------------------
 * Pin helpers
 *   ピン番号 = ch32fun のピンコード  (port << 4) | pin
 *   PA1 = 0x01, PA2 = 0x02, PC0..PC7 = 0x20..0x27, PD0..PD7 = 0x30..0x37
 * ------------------------------------------------------------------------- */
#define digitalPinToPort(p)       ((uint8_t)((p) >> 4))
#define digitalPinToBitMask(p)    ((uint32_t)(1UL << ((p) & 0x0F)))
#define digitalPinToInterrupt(p)  (p)
#define portGpio(port)            ((GPIO_TypeDef *)(GPIOA_BASE + 0x400 * (port)))
#define portOutputRegister(port)  (&(portGpio(port)->OUTDR))
#define portInputRegister(port)   (&(portGpio(port)->INDR))
#define portSetRegister(port)     (&(portGpio(port)->BSHR))
#define portClearRegister(port)   (&(portGpio(port)->BCR))

/* ---------------------------------------------------------------------------
 * Types
 * ------------------------------------------------------------------------- */
typedef bool boolean;
typedef uint8_t byte;
typedef uint16_t word;
typedef void (*voidFuncPtr)(void);

/* ---------------------------------------------------------------------------
 * Core API
 * ------------------------------------------------------------------------- */
void init(void);
void initVariant(void);
void yield(void);

void pinMode(uint8_t pin, uint8_t mode);
void digitalWrite(uint8_t pin, uint8_t val);
int digitalRead(uint8_t pin);
void digitalToggle(uint8_t pin);

int analogRead(uint8_t pin);
void analogReference(uint8_t mode);
void analogReadResolution(int bits);
void analogWrite(uint8_t pin, int val);
void analogWriteResolution(int bits);
void analogWriteFrequency(uint32_t freq);

unsigned long millis(void);
unsigned long micros(void);
void delay(unsigned long ms);
void delayMicroseconds(unsigned int us);

unsigned long pulseIn(uint8_t pin, uint8_t state, unsigned long timeout);
unsigned long pulseInLong(uint8_t pin, uint8_t state, unsigned long timeout);

void shiftOut(uint8_t dataPin, uint8_t clockPin, uint8_t bitOrder, uint8_t val);
uint8_t shiftIn(uint8_t dataPin, uint8_t clockPin, uint8_t bitOrder);

void attachInterrupt(uint8_t pin, voidFuncPtr userFunc, int mode);
void detachInterrupt(uint8_t pin);

/* 数値 → 文字列 (avr-libc 互換) */
char *ltoa(long value, char *str, int radix);
char *ultoa(unsigned long value, char *str, int radix);
char *dtostrf(double val, signed char width, unsigned char prec, char *sout);

/* スケッチ側 */
void setup(void);
void loop(void);

#ifdef __cplusplus
} /* extern "C" */
#endif

#include "pins_arduino.h"

#ifdef __cplusplus
#include "WCharacter.h"
#include "WString.h"
#include "HardwareSerial.h"

/* C++ では std::min/max と衝突しないようテンプレートで提供 (ArduinoCore-API と同方式) */
#ifdef min
#undef min
#endif
#ifdef max
#undef max
#endif
template <class T, class L>
static inline auto min(const T &a, const L &b) -> decltype((b < a) ? b : a)
{
    return (b < a) ? b : a;
}
template <class T, class L>
static inline auto max(const T &a, const L &b) -> decltype((b < a) ? b : a)
{
    return (a < b) ? b : a;
}

uint16_t makeWord(uint16_t w);
uint16_t makeWord(uint8_t h, uint8_t l);
#define word(...) makeWord(__VA_ARGS__)

unsigned long pulseIn(uint8_t pin, uint8_t state, unsigned long timeout = 1000000UL);
unsigned long pulseInLong(uint8_t pin, uint8_t state, unsigned long timeout = 1000000UL);

void randomSeed(unsigned long seed);
long random(long howbig);
long random(long howsmall, long howbig);
long map(long x, long in_min, long in_max, long out_min, long out_max);
#endif /* __cplusplus */

#endif /* Arduino_h */
