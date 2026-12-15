/*
 * wiring_digital.c - pinMode(), digitalWrite(), digitalRead()
 * SPDX-License-Identifier: MIT
 */
#include "Arduino.h"
#include "wiring_private.h"

void pinMode(uint8_t pin, uint8_t mode)
{
    if (!ch32_pin_valid(pin)) return;

    GPIO_TypeDef *g = GpioOf(pin);
    uint32_t bit = 1UL << (pin & 0x0F);
    uint32_t cfg;

    ch32_gpio_clock_enable(pin);

    switch (mode) {
    case OUTPUT:
        cfg = CH32_GPIO_OUT_PP;
        break;
    case OUTPUT_OPEN_DRAIN:
        cfg = CH32_GPIO_OUT_OD;
        break;
    case INPUT_PULLUP:
        g->BSHR = bit;          /* OUTDR=1 → プルアップ */
        cfg = CH32_GPIO_IN_PUPD;
        break;
    case INPUT_PULLDOWN:
        g->BCR = bit;           /* OUTDR=0 → プルダウン */
        cfg = CH32_GPIO_IN_PUPD;
        break;
    case INPUT_ANALOG:
        cfg = CH32_GPIO_IN_ANALOG;
        break;
    case INPUT:
    default:
        cfg = CH32_GPIO_IN_FLOATING;
        break;
    }
    ch32_pin_config(pin, cfg);
}

void digitalWrite(uint8_t pin, uint8_t val)
{
    if (!ch32_pin_valid(pin)) return;

    /* analogWrite() で PWM(代替機能出力) になっていたら通常の GPIO 出力に戻す */
    uint32_t cfg = ch32_pin_get_config(pin);
    if ((cfg & 0x3u) != 0 && (cfg & 0x8u) != 0) {
        ch32_pin_config(pin, cfg & ~0x8u);
    }

    uint32_t bit = 1UL << (pin & 0x0F);
    /* 入力(プルアップ/ダウン)モードのときは AVR と同様にプル方向の切り替えになる */
    GpioOf(pin)->BSHR = val ? bit : (bit << 16);
}

int digitalRead(uint8_t pin)
{
    if (!ch32_pin_valid(pin)) return LOW;
    return (GpioOf(pin)->INDR >> (pin & 0x0F)) & 1u ? HIGH : LOW;
}

void digitalToggle(uint8_t pin)
{
    if (!ch32_pin_valid(pin)) return;
    GPIO_TypeDef *g = GpioOf(pin);
    uint32_t bit = 1UL << (pin & 0x0F);
    g->BSHR = (g->OUTDR & bit) ? (bit << 16) : bit;
}
