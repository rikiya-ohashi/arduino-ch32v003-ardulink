/*
 * funconfig.h - ch32fun configuration for the CH32V003 Arduino core.
 *
 * ch32fun.h は必ず "funconfig.h" を include する。ここで Arduino コア向けの
 * 設定を固定する。クロック関連は boards.txt のメニューから -D で渡されるので
 * #ifndef で既定値だけを与える。
 */
#ifndef _FUNCONFIG_H
#define _FUNCONFIG_H

/* ---- Clock (boards.txt の Clock メニューで上書き) ---- */
#ifndef FUNCONF_USE_HSI
#define FUNCONF_USE_HSI 1
#endif
#ifndef FUNCONF_USE_HSE
#define FUNCONF_USE_HSE 0
#endif
#ifndef FUNCONF_USE_PLL
#define FUNCONF_USE_PLL 1
#endif
#ifndef FUNCONF_SYSTEM_CORE_CLOCK
#define FUNCONF_SYSTEM_CORE_CLOCK 48000000
#endif

/* ---- Arduino コアの前提条件 (変更しないこと) ---- */

/* SysTick を HCLK で駆動 (millis()/micros()/Delay_Us がこれを前提にしている) */
#define FUNCONF_SYSTICK_USE_HCLK 1

/* printf は SWIO デバッグ経由でも UART 直結でもなく、コアの _write() → Serial へ流す */
#define FUNCONF_USE_DEBUGPRINTF 0
#define FUNCONF_USE_UARTPRINTF  0

/* C++ のグローバルコンストラクタはコアの main.c が呼ぶ。
 * (ch32fun の CallConstructors() は FUNCONF_USE_DEBUGPRINTF 有効時しか定義されないため使わない) */
#define FUNCONF_SUPPORT_CONSTRUCTORS 0

/* 割り込みハンドラは標準 GCC の __attribute__((interrupt)) を使う (HPE 無効) */
#define FUNCONF_ENABLE_HPE 0

/* フルサイズのベクタテーブルを使う (attachInterrupt / Serial 等が個別ハンドラを使うため) */
#define FUNCONF_TINYVECTOR 0

#endif /* _FUNCONFIG_H */
