/*
 * wiring.c - init(), millis(), micros(), delay(), delayMicroseconds()
 *
 * SysTick (32bit アップカウンタ, HCLK) を自走させ、比較一致割り込みを 1ms ごとに
 * 発生させて millis を数える。micros は「最後の 1ms 境界の CNT 値」との差分で求める
 * ので、割り込みが遅れても正しい値を返す (CNT 一周 = 約 89 秒 @48MHz まで)。
 *
 * SPDX-License-Identifier: MIT
 */
#include "Arduino.h"
#include "wiring_private.h"

#define TICKS_PER_MS ((uint32_t)(F_CPU / 1000UL))
#define TICKS_PER_US ((uint32_t)(F_CPU / 1000000UL))

/* SysTick CTLR bits */
#define CH32_SYSTICK_STE   (1UL << 0)  /* counter enable */
#define CH32_SYSTICK_STIE  (1UL << 1)  /* interrupt enable */
#define CH32_SYSTICK_STCLK (1UL << 2)  /* 1: HCLK, 0: HCLK/8 */

static volatile uint32_t s_millis;     /* 経過ミリ秒 */
static volatile uint32_t s_tick_base;  /* s_millis に対応する CNT 値 */

void SysTick_Handler(void) CH32_ISR;
void SysTick_Handler(void)
{
    uint32_t base = s_tick_base;
    uint32_t m = s_millis;

    SysTick->SR = 0;
    for (;;) {
        uint32_t now = SysTick->CNT;
        while ((uint32_t)(now - base) >= TICKS_PER_MS) {
            base += TICKS_PER_MS;
            m++;
        }
        SysTick->CMP = base + TICKS_PER_MS;
        /* 次の境界をまだ過ぎていなければ OK (過ぎていたら取りこぼしを避けるため再計算) */
        if ((uint32_t)(SysTick->CNT - base) < TICKS_PER_MS) break;
    }
    s_tick_base = base;  /* micros() との整合性のため base → millis の順で更新 */
    s_millis = m;
}

void init(void)
{
    RCC->APB2PCENR |= CH32_RCC_APB2_AFIO | CH32_RCC_APB2_GPIOA |
                      CH32_RCC_APB2_GPIOC | CH32_RCC_APB2_GPIOD;

    /* SysTick: HCLK, 自走 (自動リロードなし) */
    SysTick->CTLR = CH32_SYSTICK_STE | CH32_SYSTICK_STCLK;
    s_millis = 0;
    s_tick_base = SysTick->CNT;
    SysTick->CMP = s_tick_base + TICKS_PER_MS;
    SysTick->SR = 0;
    SysTick->CTLR = CH32_SYSTICK_STE | CH32_SYSTICK_STIE | CH32_SYSTICK_STCLK;
    NVIC_EnableIRQ(SysTick_IRQn);

    __enable_irq();
}

unsigned long millis(void)
{
    return s_millis;
}

unsigned long micros(void)
{
    uint32_t m, base, cnt;
    do {
        m = s_millis;
        base = s_tick_base;
        cnt = SysTick->CNT;
    } while (m != s_millis);
    return m * 1000UL + (cnt - base) / TICKS_PER_US;
}

void delay(unsigned long ms)
{
    if (ms == 0) return;
    uint32_t start = micros();
    while (ms > 0) {
        yield();
        while (ms > 0 && (uint32_t)(micros() - start) >= 1000UL) {
            ms--;
            start += 1000UL;
        }
    }
}

void delayMicroseconds(unsigned int us)
{
    if (us == 0) return;
    uint32_t start = SysTick->CNT;
    uint32_t ticks = (uint32_t)us * TICKS_PER_US;
    while ((uint32_t)(SysTick->CNT - start) < ticks) {
    }
}

__attribute__((weak)) void yield(void)
{
}
