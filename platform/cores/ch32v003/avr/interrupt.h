/*
 * avr/interrupt.h - minimal compatibility shim (cli/sei only)
 * SPDX-License-Identifier: MIT
 */
#ifndef _AVR_INTERRUPT_H_
#define _AVR_INTERRUPT_H_

#include "ch32fun.h"

#define cli() __disable_irq()
#define sei() __enable_irq()

#endif
