/*
 * Print.h - base class for character output
 * SPDX-License-Identifier: MIT
 */
#ifndef Print_h
#define Print_h

#include <inttypes.h>
#include <stddef.h>
#include <string.h>

#include "WString.h"
#include "Printable.h"

#define DEC 10
#define HEX 16
#define OCT 8
#ifdef BIN
#undef BIN
#endif
#define BIN 2

class Print
{
  private:
    int write_error = 0;
    size_t printNumber(unsigned long n, uint8_t base);
    size_t printULLNumber(unsigned long long n, uint8_t base);
    size_t printFloat(float number, uint8_t digits);

  protected:
    void setWriteError(int err = 1) { write_error = err; }

  public:
    constexpr Print() {}

    int getWriteError() { return write_error; }
    void clearWriteError() { setWriteError(0); }

    virtual size_t write(uint8_t) = 0;
    size_t write(const char *str)
    {
        if (str == NULL) return 0;
        return write((const uint8_t *)str, strlen(str));
    }
    virtual size_t write(const uint8_t *buffer, size_t size);
    size_t write(const char *buffer, size_t size)
    {
        return write((const uint8_t *)buffer, size);
    }

    virtual int availableForWrite() { return 0; }
    virtual void flush() {}

    size_t print(const __FlashStringHelper *ifsh);
    size_t print(const String &s);
    size_t print(const char str[]);
    size_t print(char c);
    size_t print(unsigned char n, int base = DEC);
    size_t print(int n, int base = DEC);
    size_t print(unsigned int n, int base = DEC);
    size_t print(long n, int base = DEC);
    size_t print(unsigned long n, int base = DEC);
    size_t print(long long n, int base = DEC);
    size_t print(unsigned long long n, int base = DEC);
    size_t print(float n, int digits = 2);   /* 単精度で表示 (Flash 節約) */
    size_t print(double n, int digits = 2);  /* float に変換して表示 */
    size_t print(const Printable &x);

    size_t println(const __FlashStringHelper *ifsh);
    size_t println(const String &s);
    size_t println(const char c[]);
    size_t println(char c);
    size_t println(unsigned char n, int base = DEC);
    size_t println(int n, int base = DEC);
    size_t println(unsigned int n, int base = DEC);
    size_t println(long n, int base = DEC);
    size_t println(unsigned long n, int base = DEC);
    size_t println(long long n, int base = DEC);
    size_t println(unsigned long long n, int base = DEC);
    size_t println(float n, int digits = 2);
    size_t println(double n, int digits = 2);
    size_t println(const Printable &x);
    size_t println(void);

    /* newlib-nano の vsnprintf を使用。float を出すには
       platform.local.txt で compiler.c.elf.extra_flags=-u _printf_float を追加 */
    size_t printf(const char *format, ...) __attribute__((format(printf, 2, 3)));
};

#endif
