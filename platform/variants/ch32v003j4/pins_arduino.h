/*
 * pins_arduino.h - CH32V003J4M6 (SOP8)
 *
 *  SOP8 ピン配置 (データシートで必ず確認すること)
 *    1 PD6/A6 + PA1/A1 (内部で共用)   8 PD1(SWIO) + PD4/A7 + PD5/A5 (内部で共用)
 *    2 VSS                             7 PC4/A2   T1CH4
 *    3 PA2/A0                          6 PC2      SCL
 *    4 VDD                             5 PC1      SDA
 *
 *  注意:
 *   - 8 番ピンは SWIO と共用。Ardulink (Arduino D8) はここに接続する。
 *     PD4/PD5 を出力にすると書き込みを妨げるので、使う場合は setup() 冒頭に
 *     delay(3000) などを入れておくと書き込みの復旧がしやすい。
 *   - Serial (TX=PD5, RX=PD6) は 8 番/1 番ピンを使うため SWIO と競合する。
 *   - SPI (PC5-PC7) はこのパッケージには出ていない。
 *
 * SPDX-License-Identifier: MIT
 */
#ifndef Pins_Arduino_h
#define Pins_Arduino_h

#include <stdint.h>

#ifndef PA1
#define PA1 0x01
#endif
#ifndef PA2
#define PA2 0x02
#endif
#ifndef PC0
#define PC0 0x20
#endif
#ifndef PC1
#define PC1 0x21
#endif
#ifndef PC2
#define PC2 0x22
#endif
#ifndef PC3
#define PC3 0x23
#endif
#ifndef PC4
#define PC4 0x24
#endif
#ifndef PC5
#define PC5 0x25
#endif
#ifndef PC6
#define PC6 0x26
#endif
#ifndef PC7
#define PC7 0x27
#endif
#ifndef PD0
#define PD0 0x30
#endif
#ifndef PD1
#define PD1 0x31
#endif
#ifndef PD2
#define PD2 0x32
#endif
#ifndef PD3
#define PD3 0x33
#endif
#ifndef PD4
#define PD4 0x34
#endif
#ifndef PD5
#define PD5 0x35
#endif
#ifndef PD6
#define PD6 0x36
#endif
#ifndef PD7
#define PD7 0x37
#endif

#define NUM_DIGITAL_PINS  0x38
#define NUM_ANALOG_INPUTS 8

#define PIN_A0 PA2
#define PIN_A1 PA1
#define PIN_A2 PC4
#define PIN_A3 PD2
#define PIN_A4 PD3
#define PIN_A5 PD5
#define PIN_A6 PD6
#define PIN_A7 PD4
static const uint8_t A0 = PIN_A0;
static const uint8_t A1 = PIN_A1;
static const uint8_t A2 = PIN_A2;
static const uint8_t A3 = PIN_A3;
static const uint8_t A4 = PIN_A4;
static const uint8_t A5 = PIN_A5;
static const uint8_t A6 = PIN_A6;
static const uint8_t A7 = PIN_A7;

#ifndef LED_BUILTIN
#define LED_BUILTIN PC4
#endif

#define PIN_SERIAL_TX PD5
#define PIN_SERIAL_RX PD6

#define PIN_WIRE_SDA PC1
#define PIN_WIRE_SCL PC2
static const uint8_t SDA = PIN_WIRE_SDA;
static const uint8_t SCL = PIN_WIRE_SCL;

/* SOP8 には出ていないが、ライブラリのコンパイルを通すために定義だけしておく */
#define PIN_SPI_SS   PC3
#define PIN_SPI_SCK  PC5
#define PIN_SPI_MOSI PC6
#define PIN_SPI_MISO PC7
static const uint8_t SS = PIN_SPI_SS;
static const uint8_t SCK = PIN_SPI_SCK;
static const uint8_t MOSI = PIN_SPI_MOSI;
static const uint8_t MISO = PIN_SPI_MISO;

#define digitalPinHasPWM(p) ((p) == PA1 || (p) == PC4 || (p) == PD4)

#define analogInputToDigitalPin(ch) \
    ((ch) == 0 ? PA2 : (ch) == 1 ? PA1 : (ch) == 2 ? PC4 : (ch) == 3 ? PD2 : \
     (ch) == 4 ? PD3 : (ch) == 5 ? PD5 : (ch) == 6 ? PD6 : (ch) == 7 ? PD4 : -1)

#endif /* Pins_Arduino_h */
