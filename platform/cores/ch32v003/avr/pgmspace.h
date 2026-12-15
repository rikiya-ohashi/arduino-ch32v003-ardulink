/*
 * avr/pgmspace.h - compatibility shim
 *
 * CH32V003 のフラッシュはメモリ空間に直接マップされているので、
 * PROGMEM は空、pgm_read_* は通常の読み出しになる。
 * QingKe V2A は非整列アクセスで例外になるため、word/dword はバイト単位で読む。
 *
 * SPDX-License-Identifier: MIT
 */
#ifndef __PGMSPACE_H_
#define __PGMSPACE_H_ 1

#include <stdint.h>
#include <string.h>
#include <stdio.h>

#ifndef PROGMEM
#define PROGMEM
#endif
#define PGM_P      const char *
#define PGM_VOID_P const void *
#define PSTR(s)    (s)

typedef void prog_void;
typedef char prog_char;
typedef unsigned char prog_uchar;
typedef int8_t prog_int8_t;
typedef uint8_t prog_uint8_t;
typedef int16_t prog_int16_t;
typedef uint16_t prog_uint16_t;
typedef int32_t prog_int32_t;
typedef uint32_t prog_uint32_t;

static inline uint8_t pgm_read_byte_inline(const void *addr)
{
    return *(const volatile uint8_t *)addr;
}
static inline uint16_t pgm_read_word_inline(const void *addr)
{
    uint16_t v;
    memcpy(&v, addr, sizeof(v));
    return v;
}
static inline uint32_t pgm_read_dword_inline(const void *addr)
{
    uint32_t v;
    memcpy(&v, addr, sizeof(v));
    return v;
}
static inline float pgm_read_float_inline(const void *addr)
{
    float v;
    memcpy(&v, addr, sizeof(v));
    return v;
}
static inline void *pgm_read_ptr_inline(const void *addr)
{
    void *v;
    memcpy(&v, addr, sizeof(v));
    return v;
}

#define pgm_read_byte(addr)       pgm_read_byte_inline((const void *)(addr))
#define pgm_read_word(addr)       pgm_read_word_inline((const void *)(addr))
#define pgm_read_dword(addr)      pgm_read_dword_inline((const void *)(addr))
#define pgm_read_float(addr)      pgm_read_float_inline((const void *)(addr))
#define pgm_read_ptr(addr)        pgm_read_ptr_inline((const void *)(addr))
#define pgm_read_byte_near(addr)  pgm_read_byte(addr)
#define pgm_read_word_near(addr)  pgm_read_word(addr)
#define pgm_read_dword_near(addr) pgm_read_dword(addr)
#define pgm_read_float_near(addr) pgm_read_float(addr)
#define pgm_read_ptr_near(addr)   pgm_read_ptr(addr)
#define pgm_read_byte_far(addr)   pgm_read_byte(addr)
#define pgm_read_word_far(addr)   pgm_read_word(addr)
#define pgm_read_dword_far(addr)  pgm_read_dword(addr)
#define pgm_read_float_far(addr)  pgm_read_float(addr)
#define pgm_read_ptr_far(addr)    pgm_read_ptr(addr)

#define memcpy_P(dest, src, n)    memcpy((dest), (src), (n))
#define memcmp_P(a, b, n)         memcmp((a), (b), (n))
#define strcpy_P(dest, src)       strcpy((dest), (src))
#define strncpy_P(dest, src, n)   strncpy((dest), (src), (n))
#define strcat_P(dest, src)       strcat((dest), (src))
#define strncat_P(dest, src, n)   strncat((dest), (src), (n))
#define strcmp_P(a, b)            strcmp((a), (b))
#define strncmp_P(a, b, n)        strncmp((a), (b), (n))
#define strcasecmp_P(a, b)        strcasecmp((a), (b))
#define strstr_P(a, b)            strstr((a), (b))
#define strlen_P(s)               strlen((const char *)(s))
#define strnlen_P(s, n)           strnlen((const char *)(s), (n))
#define strchr_P(s, c)            strchr((s), (c))
#define sprintf_P                 sprintf
#define snprintf_P                snprintf
#define vsnprintf_P               vsnprintf
#define printf_P                  printf

#endif
