/*
 * WInterrupts.c - attachInterrupt() / detachInterrupt() (EXTI line 0..7)
 *
 * CH32V003 の EXTI はライン n = 各ポートの n 番ピン。1 ラインにつき 1 ポートしか
 * 選べないので、PC3 と PD3 を同時に割り込みに使うことはできない。
 * attachInterrupt() の第 1 引数はピン番号 (digitalPinToInterrupt(pin) == pin)。
 *
 * SPDX-License-Identifier: MIT
 */
#include "Arduino.h"
#include "wiring_private.h"

static volatile voidFuncPtr s_isr[8];

void attachInterrupt(uint8_t pin, voidFuncPtr userFunc, int mode)
{
    if (!ch32_pin_valid(pin)) return;

    uint8_t line = (uint8_t)(pin & 0x07);
    uint32_t port = (uint32_t)(pin >> 4);  /* EXTICR: 00=PA, 10=PC, 11=PD */
    uint32_t bit = 1UL << line;

    RCC->APB2PCENR |= CH32_RCC_APB2_AFIO;
    ch32_gpio_clock_enable(pin);

    uint32_t irq = ch32_irq_save();
    EXTI->INTENR &= ~bit;
    AFIO->EXTICR = (AFIO->EXTICR & ~(3UL << (line * 2))) | (port << (line * 2));
    s_isr[line] = userFunc;

    /* 注意: CHANGE(1) と HIGH(1) は同じ値。レベル割り込みは無いので LOW は FALLING で代用 */
    switch (mode) {
    case RISING:
        EXTI->RTENR |= bit;
        EXTI->FTENR &= ~bit;
        break;
    case FALLING:
    case LOW:
        EXTI->RTENR &= ~bit;
        EXTI->FTENR |= bit;
        break;
    case CHANGE:
    default:
        EXTI->RTENR |= bit;
        EXTI->FTENR |= bit;
        break;
    }
    EXTI->INTFR = bit;   /* 保留フラグをクリア (1 書き込みでクリア) */
    EXTI->INTENR |= bit;
    ch32_irq_restore(irq);

    NVIC_EnableIRQ(EXTI7_0_IRQn);
}

void detachInterrupt(uint8_t pin)
{
    if (!ch32_pin_valid(pin)) return;
    uint8_t line = (uint8_t)(pin & 0x07);
    uint32_t bit = 1UL << line;

    uint32_t irq = ch32_irq_save();
    EXTI->INTENR &= ~bit;
    EXTI->RTENR &= ~bit;
    EXTI->FTENR &= ~bit;
    EXTI->INTFR = bit;
    s_isr[line] = 0;
    ch32_irq_restore(irq);
}

void EXTI7_0_IRQHandler(void) CH32_ISR;
void EXTI7_0_IRQHandler(void)
{
    uint32_t pending = EXTI->INTFR & EXTI->INTENR & 0xFFu;
    EXTI->INTFR = pending;
    for (uint8_t i = 0; i < 8; i++) {
        if (pending & (1UL << i)) {
            voidFuncPtr f = s_isr[i];
            if (f) f();
        }
    }
}
