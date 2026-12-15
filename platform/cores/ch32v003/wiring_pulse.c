/*
 * wiring_pulse.c - pulseIn(), pulseInLong()
 * SPDX-License-Identifier: MIT
 */
#include "Arduino.h"
#include "wiring_private.h"

unsigned long pulseIn(uint8_t pin, uint8_t state, unsigned long timeout)
{
    if (!ch32_pin_valid(pin)) return 0;

    GPIO_TypeDef *g = GpioOf(pin);
    uint32_t bit = 1UL << (pin & 0x0F);
    uint32_t want = state ? bit : 0;
    uint32_t start = micros();

    /* 計測中のパルスが終わるのを待つ */
    while ((g->INDR & bit) == want) {
        if ((uint32_t)(micros() - start) >= timeout) return 0;
    }
    /* パルス開始を待つ */
    while ((g->INDR & bit) != want) {
        if ((uint32_t)(micros() - start) >= timeout) return 0;
    }
    uint32_t pulse_start = micros();
    /* パルス終了を待つ */
    while ((g->INDR & bit) == want) {
        if ((uint32_t)(micros() - start) >= timeout) return 0;
    }
    return micros() - pulse_start;
}

unsigned long pulseInLong(uint8_t pin, uint8_t state, unsigned long timeout)
{
    return pulseIn(pin, state, timeout);
}
