/*
 * pins_arduino.h - CH32V006F8U6 (QFN20) / CH32V006F8P6 (TSSOP20)
 *
 * ピン番号は ch32fun のピンコード (port << 4 | pin) をそのまま使う。
 * スケッチでは PC0, PD4 のようにピン名で指定するのがおすすめ。
 *
 * 使える GPIO とペリフェラルの既定 (リマップ 0) の割り当ては CH32V003F4 と同じ
 * (ch32fun と WCH 公式サンプル EVT の記載で確認):
 *
 *   ピン  機能                          ピン  機能
 *   PA1   A1  T1CH2                     PC5   SCK
 *   PA2   A0                            PC6   MOSI
 *   PC0   T2CH3                         PC7   MISO
 *   PC1   SDA                           PD0   -
 *   PC2   SCL                           PD1   SWIO  ← Ardulink (Arduino D8) に接続
 *   PC3   T1CH3                         PD2   A3  T1CH1
 *   PC4   A2  T1CH4                     PD3   A4  T2CH2
 *                                       PD4   A7  T2CH1
 *                                       PD5   A5  UTX
 *                                       PD6   A6  URX
 *                                       PD7   NRST (T2CH4)
 *
 * パッケージ上のピン番号 (何番ピンが PD1 か等) はデータシートで確認すること。
 * ADC は 12bit (analogReadResolution(12) で全ビット取得、既定は 10bit)。
 *
 * SPDX-License-Identifier: MIT
 */
#ifndef Pins_Arduino_h
#define Pins_Arduino_h

#include <stdint.h>

/* ch32fun のヘッダが定義していない場合の保険 */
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

/* アナログ入力 (ADC チャネル 0..7) */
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

/* オンボード LED はボードによって違う (PD0 / PD4 / PD6 / PC0 がよく使われる) */
#ifndef LED_BUILTIN
#define LED_BUILTIN PD0
#endif

/* Serial (USART1, 既定配置) */
#define PIN_SERIAL_TX PD5
#define PIN_SERIAL_RX PD6

/* Wire (I2C1, 既定配置) - 外付けプルアップ抵抗が必要 */
#define PIN_WIRE_SDA PC1
#define PIN_WIRE_SCL PC2
static const uint8_t SDA = PIN_WIRE_SDA;
static const uint8_t SCL = PIN_WIRE_SCL;

/* SPI (SPI1, 既定配置)。CS はソフトウェア制御 (SS は任意ピン) */
#define PIN_SPI_SS   PC3
#define PIN_SPI_SCK  PC5
#define PIN_SPI_MOSI PC6
#define PIN_SPI_MISO PC7
static const uint8_t SS = PIN_SPI_SS;
static const uint8_t SCK = PIN_SPI_SCK;
static const uint8_t MOSI = PIN_SPI_MOSI;
static const uint8_t MISO = PIN_SPI_MISO;

#define digitalPinHasPWM(p) \
    ((p) == PD2 || (p) == PA1 || (p) == PC3 || (p) == PC4 || \
     (p) == PD4 || (p) == PD3 || (p) == PC0 || (p) == PD7)

#define analogInputToDigitalPin(ch) \
    ((ch) == 0 ? PA2 : (ch) == 1 ? PA1 : (ch) == 2 ? PC4 : (ch) == 3 ? PD2 : \
     (ch) == 4 ? PD3 : (ch) == 5 ? PD5 : (ch) == 6 ? PD6 : (ch) == 7 ? PD4 : -1)

#endif /* Pins_Arduino_h */
