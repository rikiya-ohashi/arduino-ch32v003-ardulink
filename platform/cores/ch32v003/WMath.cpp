/*
 * WMath.cpp - random(), randomSeed(), map(), makeWord()
 * SPDX-License-Identifier: MIT
 */
#include "Arduino.h"

static uint32_t s_rand_state = 0x2545F491UL;

static uint32_t xorshift32(void)
{
    uint32_t x = s_rand_state;
    x ^= x << 13;
    x ^= x >> 17;
    x ^= x << 5;
    s_rand_state = x;
    return x;
}

void randomSeed(unsigned long seed)
{
    if (seed != 0) s_rand_state = (uint32_t)seed;
}

long random(long howbig)
{
    if (howbig <= 0) return 0;
    return (long)(xorshift32() % (uint32_t)howbig);
}

long random(long howsmall, long howbig)
{
    if (howsmall >= howbig) return howsmall;
    return random(howbig - howsmall) + howsmall;
}

long map(long x, long in_min, long in_max, long out_min, long out_max)
{
    if (in_max == in_min) return out_min;
    return (x - in_min) * (out_max - out_min) / (in_max - in_min) + out_min;
}

uint16_t makeWord(uint16_t w)
{
    return w;
}

uint16_t makeWord(uint8_t h, uint8_t l)
{
    return (uint16_t)((h << 8) | l);
}
