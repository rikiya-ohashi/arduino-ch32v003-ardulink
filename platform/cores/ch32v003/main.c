/*
 * main.c - entry point (called from ch32fun's handle_reset via mret)
 * SPDX-License-Identifier: MIT
 */
#include "Arduino.h"

__attribute__((weak)) void initVariant(void)
{
}

/* HardwareSerial.cpp がリンクされたときは強いシンボルで置き換わる */
__attribute__((weak)) void serialEventRun(void)
{
}

/* C++ のグローバルコンストラクタ (ch32fun.ld が __init_array_start/end を定義) */
extern void (*__init_array_start[])(void) __attribute__((weak));
extern void (*__init_array_end[])(void) __attribute__((weak));

static void call_constructors(void)
{
    for (void (**ctor)(void) = __init_array_start; ctor < __init_array_end; ++ctor) {
        (*ctor)();
    }
}

int main(void)
{
    SystemInit();          /* クロック設定 (ch32fun) */
    call_constructors();   /* Serial などのグローバルオブジェクト */
    init();                /* SysTick / GPIO クロック */
    initVariant();

    setup();
    for (;;) {
        loop();
        serialEventRun();
    }
    return 0;
}
