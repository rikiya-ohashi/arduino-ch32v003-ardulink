/*
 * wiring_analog.c - analogRead() (ADC1) / analogWrite() (TIM1/TIM2 PWM)
 *
 * ADC 分解能 : CH32V003 = 10bit, CH32V006 = 12bit。analogRead() の既定は
 *              Arduino 互換の 10bit で、analogReadResolution(12) で 12bit 値を返す。
 * ADC チャネル:  A0=PA2 A1=PA1 A2=PC4 A3=PD2 A4=PD3 A5=PD5 A6=PD6 A7=PD4
 * PWM ピン   :  TIM1: PD2(CH1) PA1(CH2) PC3(CH3) PC4(CH4)
 *               TIM2: PD4(CH1) PD3(CH2) PC0(CH3) PD7(CH4, 既定では NRST)
 *
 * SPDX-License-Identifier: MIT
 */
#include "Arduino.h"
#include "wiring_private.h"

/* ---------------------------------------------------------------------------
 * ADC
 * ------------------------------------------------------------------------- */
static const uint8_t s_adc_pins[8] = { PA2, PA1, PC4, PD2, PD3, PD5, PD6, PD4 };
static uint8_t s_adc_ready;
static uint8_t s_read_res = 10;

static int adc_channel_for(uint8_t pin)
{
    for (int i = 0; i < 8; i++) {
        if (s_adc_pins[i] == pin) return i;
    }
    /* 0..7 でピンでない値はチャネル番号として扱う (analogRead(0) 等) */
    if (pin < 8) return pin;
    return -1;
}

void analogReference(uint8_t mode)
{
    (void)mode; /* 基準電圧は VDD 固定 */
}

void analogReadResolution(int bits)
{
    if (bits < 1) bits = 1;
    if (bits > 16) bits = 16;
    s_read_res = (uint8_t)bits;
}

int analogRead(uint8_t pin)
{
    int ch = adc_channel_for(pin);
    if (ch < 0) return 0;

    uint8_t p = s_adc_pins[ch];
    ch32_gpio_clock_enable(p);
    ch32_pin_config(p, CH32_GPIO_IN_ANALOG);

    if (!s_adc_ready) {
        funAnalogInit();   /* ch32fun: ADC クロック, サンプル時間, キャリブレーション */
        s_adc_ready = 1;
    }

    uint32_t v = (uint32_t)funAnalogRead(ch) & ((1UL << CH32_ADC_BITS) - 1UL);
    if (s_read_res > CH32_ADC_BITS) v <<= (s_read_res - CH32_ADC_BITS);
    else if (s_read_res < CH32_ADC_BITS) v >>= (CH32_ADC_BITS - s_read_res);
    return (int)v;
}

/* ---------------------------------------------------------------------------
 * PWM
 * ------------------------------------------------------------------------- */
#define PWM_TOP 1000u   /* 1 周期のカウント数 (ATRLR = PWM_TOP - 1) */

typedef struct {
    uint8_t pin;
    uint8_t tim; /* 1 or 2 */
    uint8_t ch;  /* 1..4 */
} pwm_map_t;

static const pwm_map_t s_pwm_map[] = {
    { PD2, 1, 1 }, { PA1, 1, 2 }, { PC3, 1, 3 }, { PC4, 1, 4 },
    { PD4, 2, 1 }, { PD3, 2, 2 }, { PC0, 2, 3 }, { PD7, 2, 4 },
};

static uint8_t s_write_res = 8;
static uint32_t s_pwm_freq = 1000;
static uint8_t s_tim_ready; /* bit0: TIM1, bit1: TIM2 */

static ch32_tim_t *tim_of(uint8_t t)
{
    return (t == 1) ? CH32_TIM1 : CH32_TIM2;
}

static uint16_t pwm_prescaler(void)
{
    uint32_t div = (uint32_t)F_CPU / (s_pwm_freq * PWM_TOP);
    if (div == 0) div = 1;
    if (div > 65536UL) div = 65536UL;
    return (uint16_t)(div - 1);
}

static void pwm_timer_setup(uint8_t t)
{
    ch32_tim_t *tim = tim_of(t);

    if (t == 1) {
        RCC->APB2PCENR |= CH32_RCC_APB2_TIM1;
        RCC->APB2PRSTR |= CH32_RCC_APB2_TIM1;
        RCC->APB2PRSTR &= ~CH32_RCC_APB2_TIM1;
    } else {
        RCC->APB1PCENR |= CH32_RCC_APB1_TIM2;
        ch32_rcc_apb1_reset(CH32_RCC_APB1_TIM2);
    }

    tim->PSC = pwm_prescaler();
    tim->ATRLR = PWM_TOP - 1;
    tim->SWEVGR = 0x0001;            /* UG: PSC/ATRLR を即時反映 */
    if (t == 1) tim->BDTR |= 0x8000; /* MOE: TIM1 は主出力の許可が必要 */
    tim->CTLR1 = 0x0080 | 0x0001;    /* ARPE | CEN */

    s_tim_ready |= (uint8_t)(1u << (t - 1));
}

void analogWriteResolution(int bits)
{
    if (bits < 1) bits = 1;
    if (bits > 16) bits = 16;
    s_write_res = (uint8_t)bits;
}

void analogWriteFrequency(uint32_t freq)
{
    if (freq == 0) return;
    s_pwm_freq = freq;
    for (uint8_t t = 1; t <= 2; t++) {
        if (s_tim_ready & (1u << (t - 1))) {
            ch32_tim_t *tim = tim_of(t);
            tim->PSC = pwm_prescaler();
            tim->SWEVGR = 0x0001;
        }
    }
}

void analogWrite(uint8_t pin, int val)
{
    const pwm_map_t *m = NULL;
    for (unsigned i = 0; i < sizeof(s_pwm_map) / sizeof(s_pwm_map[0]); i++) {
        if (s_pwm_map[i].pin == pin) {
            m = &s_pwm_map[i];
            break;
        }
    }

    uint32_t maxval = (1UL << s_write_res) - 1UL;
    if (val < 0) val = 0;
    if ((uint32_t)val > maxval) val = (int)maxval;

    if (m == NULL) {
        /* PWM 非対応ピン: AVR と同様に半分で HIGH/LOW */
        pinMode(pin, OUTPUT);
        digitalWrite(pin, ((uint32_t)val > maxval / 2) ? HIGH : LOW);
        return;
    }

    if (!(s_tim_ready & (1u << (m->tim - 1)))) pwm_timer_setup(m->tim);
    ch32_tim_t *tim = tim_of(m->tim);

    /* val=max → CVR=PWM_TOP(>ATRLR) で常時 HIGH, val=0 → 常時 LOW */
    uint32_t cvr = ((uint32_t)val * PWM_TOP + maxval / 2) / maxval;

    switch (m->ch) {
    case 1:
        tim->CH1CVR = cvr;
        tim->CHCTLR1 = (tim->CHCTLR1 & ~0x00FFu) | 0x0068u; /* OC1M=PWM1, OC1PE */
        break;
    case 2:
        tim->CH2CVR = cvr;
        tim->CHCTLR1 = (tim->CHCTLR1 & ~0xFF00u) | 0x6800u; /* OC2M=PWM1, OC2PE */
        break;
    case 3:
        tim->CH3CVR = cvr;
        tim->CHCTLR2 = (tim->CHCTLR2 & ~0x00FFu) | 0x0068u;
        break;
    default:
        tim->CH4CVR = cvr;
        tim->CHCTLR2 = (tim->CHCTLR2 & ~0xFF00u) | 0x6800u;
        break;
    }
    uint32_t sh = (uint32_t)(m->ch - 1) * 4u;
    tim->CCER = (tim->CCER & ~(0x3u << sh)) | (0x1u << sh); /* CCxE=1, CCxP=0 */

    ch32_gpio_clock_enable(pin);
    ch32_pin_config(pin, CH32_GPIO_AF_PP);
}
