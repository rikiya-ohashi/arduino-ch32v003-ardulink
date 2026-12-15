/*
 * util/delay.h - minimal compatibility shim
 * SPDX-License-Identifier: MIT
 */
#ifndef _UTIL_DELAY_H_
#define _UTIL_DELAY_H_

#include "Arduino.h"

#define _delay_ms(ms) delay((unsigned long)(ms))
#define _delay_us(us) delayMicroseconds((unsigned int)(us))

#endif
