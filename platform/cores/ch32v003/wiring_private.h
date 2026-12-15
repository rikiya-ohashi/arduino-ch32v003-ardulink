/*
 * wiring_private.h - internal helpers for the CH32V003 core
 * SPDX-License-Identifier: MIT
 */
#ifndef WiringPrivate_h
#define WiringPrivate_h

#include "Arduino.h"

#ifdef __cplusplus
extern "C" {
#endif

/* 割り込みハンドラ修飾子 (FUNCONF_ENABLE_HPE=0 → 標準 GCC の interrupt 属性) */
#define CH32_ISR __attribute__((interrupt))

/* ---------------------------------------------------------------------------
 * CH32V003 と CH32V006 (ch32fun では CH32V00x) の差分
 *   - V00x のヘッダ (ch32x00xhw.h) は TIM1 = ADTM_TypeDef, TIM2 = GPTM_TypeDef と
 *     別の型だが、このコアが使うレジスタ (CTLR1, SWEVGR, CHCTLRx, CCER, PSC, ATRLR,
 *     CHxCVR, TIM1 の BDTR) のオフセットは同じなので ADTM_TypeDef として扱う。
 *     V00x の TIM2 には MOE ビットが無い (同じ位置は DTCR)。BDTR は TIM1 にだけ書く。
 *   - APB1 リセットレジスタの名前が APB1PRSTR → PB1PRSTR。
 *   - ADC は V003 = 10bit, V00x = 12bit。
 *   - 既定 (リマップ 0) のピン割り当て、RCC のビット位置、割り込み番号は同じ。
 * ------------------------------------------------------------------------- */
#if defined(CH32V00x)
typedef ADTM_TypeDef ch32_tim_t;
#define CH32_TIM1 ((ch32_tim_t *)TIM1)
#define CH32_TIM2 ((ch32_tim_t *)TIM2)
#define CH32_ADC_BITS 12
static inline void ch32_rcc_apb1_reset(uint32_t mask)
{
    RCC->PB1PRSTR |= mask;
    RCC->PB1PRSTR &= ~mask;
}
#else
typedef TIM_TypeDef ch32_tim_t;
#define CH32_TIM1 TIM1
#define CH32_TIM2 TIM2
#define CH32_ADC_BITS 10
static inline void ch32_rcc_apb1_reset(uint32_t mask)
{
    RCC->APB1PRSTR |= mask;
    RCC->APB1PRSTR &= ~mask;
}
#endif

/* RCC enable bits (CH32V003 / CH32V00x Reference Manual: 両者で同じ位置) */
#define CH32_RCC_APB2_AFIO    (1UL << 0)
#define CH32_RCC_APB2_GPIOA   (1UL << 2)
#define CH32_RCC_APB2_GPIOC   (1UL << 4)
#define CH32_RCC_APB2_GPIOD   (1UL << 5)
#define CH32_RCC_APB2_ADC1    (1UL << 9)
#define CH32_RCC_APB2_TIM1    (1UL << 11)
#define CH32_RCC_APB2_SPI1    (1UL << 12)
#define CH32_RCC_APB2_USART1  (1UL << 14)
#define CH32_RCC_APB1_TIM2    (1UL << 0)
#define CH32_RCC_APB1_I2C1    (1UL << 21)

/* GPIO CFGLR の 4bit 設定値 (CNF[1:0]:MODE[1:0]) */
#define CH32_GPIO_IN_ANALOG    0x0u
#define CH32_GPIO_IN_FLOATING  0x4u
#define CH32_GPIO_IN_PUPD      0x8u
#define CH32_GPIO_OUT_PP       0x1u  /* push-pull, 10 MHz */
#define CH32_GPIO_OUT_OD       0x5u  /* open-drain, 10 MHz */
#define CH32_GPIO_AF_PP        0x9u  /* alternate push-pull, 10 MHz */
#define CH32_GPIO_AF_OD        0xDu  /* alternate open-drain, 10 MHz */
#define CH32_GPIO_AF_PP_FAST   0xBu  /* alternate push-pull, 30 MHz */

/* 存在するピンか: PA1, PA2, PC0-PC7, PD0-PD7 */
static inline int ch32_pin_valid(uint8_t pin)
{
    uint8_t port = (uint8_t)(pin >> 4);
    uint8_t idx = (uint8_t)(pin & 0x0F);
    if (idx > 7) return 0;
    if (port == 0) return (idx == 1 || idx == 2);
    return (port == 2 || port == 3);
}

/* GPIOx のクロックを有効化 (A=bit2, C=bit4, D=bit5) */
static inline void ch32_gpio_clock_enable(uint8_t pin)
{
    RCC->APB2PCENR |= (1UL << (2 + (pin >> 4)));
}

static inline void ch32_pin_config(uint8_t pin, uint32_t cfg)
{
    GPIO_TypeDef *g = GpioOf(pin);
    uint32_t shift = (uint32_t)(pin & 0x07) * 4u;
    g->CFGLR = (g->CFGLR & ~(0xFUL << shift)) | ((cfg & 0xFUL) << shift);
}

static inline uint32_t ch32_pin_get_config(uint8_t pin)
{
    GPIO_TypeDef *g = GpioOf(pin);
    return (g->CFGLR >> ((uint32_t)(pin & 0x07) * 4u)) & 0xFUL;
}

/* 割り込み許可状態を保存して禁止 / 復帰 */
static inline uint32_t ch32_irq_save(void)
{
    uint32_t was = __isenabled_irq();
    __disable_irq();
    return was;
}

static inline void ch32_irq_restore(uint32_t was)
{
    if (was) __enable_irq();
}

/* printf / putchar の出力先 (HardwareSerial::begin() が設定する) */
extern int (*ch32_stdout_write)(const char *buf, int len);

/* float → 10 進文字列 (単精度のみで計算)。buf は 24 byte 以上。戻り値は文字数 (stdlib_ext.c) */
int ch32_ftoa(float val, unsigned char prec, char *buf);

#ifdef __cplusplus
}
#endif

#endif /* WiringPrivate_h */
