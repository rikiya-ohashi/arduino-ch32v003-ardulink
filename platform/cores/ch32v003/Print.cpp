/*
 * Print.cpp
 * SPDX-License-Identifier: MIT
 */
#include <math.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>

#include "Arduino.h"
#include "Print.h"
#include "wiring_private.h"

size_t Print::write(const uint8_t *buffer, size_t size)
{
    size_t n = 0;
    while (size--) {
        if (write(*buffer++)) n++;
        else break;
    }
    return n;
}

size_t Print::print(const __FlashStringHelper *ifsh)
{
    return print(reinterpret_cast<const char *>(ifsh));
}

size_t Print::print(const String &s)
{
    return write(s.c_str(), s.length());
}

size_t Print::print(const char str[])
{
    return write(str);
}

size_t Print::print(char c)
{
    return write((uint8_t)c);
}

size_t Print::print(unsigned char b, int base)
{
    return print((unsigned long)b, base);
}

size_t Print::print(int n, int base)
{
    return print((long)n, base);
}

size_t Print::print(unsigned int n, int base)
{
    return print((unsigned long)n, base);
}

size_t Print::print(long n, int base)
{
    if (base == 0) return write((uint8_t)n);
    if (base == 10 && n < 0) {
        size_t t = print('-');
        return t + printNumber((unsigned long)(-(n + 1)) + 1UL, 10);
    }
    return printNumber((unsigned long)n, (uint8_t)base);
}

size_t Print::print(unsigned long n, int base)
{
    if (base == 0) return write((uint8_t)n);
    return printNumber(n, (uint8_t)base);
}

size_t Print::print(long long n, int base)
{
    if (base == 0) return write((uint8_t)n);
    if (base == 10 && n < 0) {
        size_t t = print('-');
        return t + printULLNumber((unsigned long long)(-(n + 1)) + 1ULL, 10);
    }
    return printULLNumber((unsigned long long)n, (uint8_t)base);
}

size_t Print::print(unsigned long long n, int base)
{
    if (base == 0) return write((uint8_t)n);
    return printULLNumber(n, (uint8_t)base);
}

size_t Print::print(float n, int digits)
{
    return printFloat(n, (uint8_t)digits);
}

size_t Print::print(double n, int digits)
{
    return printFloat((float)n, (uint8_t)digits);
}

size_t Print::print(const Printable &x)
{
    return x.printTo(*this);
}

size_t Print::println(void)
{
    return write("\r\n");
}

#define PRINT_LN_IMPL(expr) \
    size_t n = expr;        \
    n += println();         \
    return n;

size_t Print::println(const __FlashStringHelper *ifsh) { PRINT_LN_IMPL(print(ifsh)) }
size_t Print::println(const String &s) { PRINT_LN_IMPL(print(s)) }
size_t Print::println(const char c[]) { PRINT_LN_IMPL(print(c)) }
size_t Print::println(char c) { PRINT_LN_IMPL(print(c)) }
size_t Print::println(unsigned char b, int base) { PRINT_LN_IMPL(print(b, base)) }
size_t Print::println(int num, int base) { PRINT_LN_IMPL(print(num, base)) }
size_t Print::println(unsigned int num, int base) { PRINT_LN_IMPL(print(num, base)) }
size_t Print::println(long num, int base) { PRINT_LN_IMPL(print(num, base)) }
size_t Print::println(unsigned long num, int base) { PRINT_LN_IMPL(print(num, base)) }
size_t Print::println(long long num, int base) { PRINT_LN_IMPL(print(num, base)) }
size_t Print::println(unsigned long long num, int base) { PRINT_LN_IMPL(print(num, base)) }
size_t Print::println(float num, int digits) { PRINT_LN_IMPL(print(num, digits)) }
size_t Print::println(double num, int digits) { PRINT_LN_IMPL(print(num, digits)) }
size_t Print::println(const Printable &x) { PRINT_LN_IMPL(print(x)) }

size_t Print::printf(const char *format, ...)
{
    char buf[64];
    va_list ap;

    va_start(ap, format);
    int len = vsnprintf(buf, sizeof(buf), format, ap);
    va_end(ap);
    if (len < 0) return 0;
    if ((size_t)len < sizeof(buf)) return write((const uint8_t *)buf, (size_t)len);

    char *big = (char *)malloc((size_t)len + 1);
    if (big == NULL) return write((const uint8_t *)buf, sizeof(buf) - 1);
    va_start(ap, format);
    vsnprintf(big, (size_t)len + 1, format, ap);
    va_end(ap);
    size_t n = write((const uint8_t *)big, (size_t)len);
    free(big);
    return n;
}

size_t Print::printNumber(unsigned long n, uint8_t base)
{
    char buf[8 * sizeof(long) + 1];
    char *str = &buf[sizeof(buf) - 1];

    *str = '\0';
    if (base < 2) base = 10;
    do {
        char c = (char)(n % base);
        n /= base;
        *--str = (char)(c < 10 ? c + '0' : c + 'A' - 10);
    } while (n);
    return write(str);
}

size_t Print::printULLNumber(unsigned long long n, uint8_t base)
{
    char buf[8 * sizeof(long long) + 1];
    char *str = &buf[sizeof(buf) - 1];

    *str = '\0';
    if (base < 2) base = 10;
    do {
        char c = (char)(n % base);
        n /= base;
        *--str = (char)(c < 10 ? c + '0' : c + 'A' - 10);
    } while (n);
    return write(str);
}

size_t Print::printFloat(float number, uint8_t digits)
{
    char buf[24];
    int len = ch32_ftoa(number, digits, buf);
    return write((const uint8_t *)buf, (size_t)len);
}
