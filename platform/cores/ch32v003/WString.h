/*
 * WString.h - Arduino String class (heap based)
 * SPDX-License-Identifier: MIT
 */
#ifndef String_class_h
#define String_class_h
#ifdef __cplusplus

#include <stdint.h>
#include <stdlib.h>
#include <string.h>

#include "avr/pgmspace.h"

/* フラッシュは CPU から直接読めるので F() は単なる型付けだけ */
class __FlashStringHelper;
#define F(string_literal) (reinterpret_cast<const __FlashStringHelper *>(string_literal))
#define FPSTR(pstr_pointer) (reinterpret_cast<const __FlashStringHelper *>(pstr_pointer))

class String
{
  public:
    String(const char *cstr = "");
    String(const char *cstr, unsigned int length);
    String(const uint8_t *cstr, unsigned int length) : String((const char *)cstr, length) {}
    String(const String &str);
    String(const __FlashStringHelper *str);
    String(String &&rval) noexcept;
    explicit String(char c);
    explicit String(unsigned char value, unsigned char base = 10);
    explicit String(int value, unsigned char base = 10);
    explicit String(unsigned int value, unsigned char base = 10);
    explicit String(long value, unsigned char base = 10);
    explicit String(unsigned long value, unsigned char base = 10);
    explicit String(float value, unsigned char decimalPlaces = 2);
    explicit String(double value, unsigned char decimalPlaces = 2);
    ~String(void);

    bool reserve(unsigned int size);
    inline unsigned int length(void) const { return len; }
    inline bool isEmpty(void) const { return len == 0; }

    String &operator=(const String &rhs);
    String &operator=(const char *cstr);
    String &operator=(const __FlashStringHelper *str);
    String &operator=(String &&rval) noexcept;

    bool concat(const String &str);
    bool concat(const char *cstr);
    bool concat(const char *cstr, unsigned int length);
    bool concat(const uint8_t *cstr, unsigned int length) { return concat((const char *)cstr, length); }
    bool concat(char c);
    bool concat(unsigned char num);
    bool concat(int num);
    bool concat(unsigned int num);
    bool concat(long num);
    bool concat(unsigned long num);
    bool concat(float num);
    bool concat(double num);
    bool concat(const __FlashStringHelper *str);

    String &operator+=(const String &rhs) { concat(rhs); return *this; }
    String &operator+=(const char *cstr) { concat(cstr); return *this; }
    String &operator+=(char c) { concat(c); return *this; }
    String &operator+=(unsigned char num) { concat(num); return *this; }
    String &operator+=(int num) { concat(num); return *this; }
    String &operator+=(unsigned int num) { concat(num); return *this; }
    String &operator+=(long num) { concat(num); return *this; }
    String &operator+=(unsigned long num) { concat(num); return *this; }
    String &operator+=(float num) { concat(num); return *this; }
    String &operator+=(double num) { concat(num); return *this; }
    String &operator+=(const __FlashStringHelper *str) { concat(str); return *this; }

    explicit operator bool() const { return buffer != nullptr; }

    int compareTo(const String &s) const;
    bool equals(const String &s) const;
    bool equals(const char *cstr) const;
    bool operator==(const String &rhs) const { return equals(rhs); }
    bool operator==(const char *cstr) const { return equals(cstr); }
    bool operator!=(const String &rhs) const { return !equals(rhs); }
    bool operator!=(const char *cstr) const { return !equals(cstr); }
    bool operator<(const String &rhs) const { return compareTo(rhs) < 0; }
    bool operator>(const String &rhs) const { return compareTo(rhs) > 0; }
    bool operator<=(const String &rhs) const { return compareTo(rhs) <= 0; }
    bool operator>=(const String &rhs) const { return compareTo(rhs) >= 0; }
    bool equalsIgnoreCase(const String &s) const;
    bool startsWith(const String &prefix) const;
    bool startsWith(const String &prefix, unsigned int offset) const;
    bool endsWith(const String &suffix) const;

    char charAt(unsigned int index) const;
    void setCharAt(unsigned int index, char c);
    char operator[](unsigned int index) const;
    char &operator[](unsigned int index);
    void getBytes(unsigned char *buf, unsigned int bufsize, unsigned int index = 0) const;
    void toCharArray(char *buf, unsigned int bufsize, unsigned int index = 0) const
    {
        getBytes((unsigned char *)buf, bufsize, index);
    }
    const char *c_str() const { return buffer ? buffer : ""; }
    char *begin() { return buffer; }
    char *end() { return buffer ? buffer + len : buffer; }
    const char *begin() const { return c_str(); }
    const char *end() const { return c_str() + len; }

    int indexOf(char ch) const;
    int indexOf(char ch, unsigned int fromIndex) const;
    int indexOf(const String &str) const;
    int indexOf(const String &str, unsigned int fromIndex) const;
    int lastIndexOf(char ch) const;
    int lastIndexOf(char ch, unsigned int fromIndex) const;
    int lastIndexOf(const String &str) const;
    int lastIndexOf(const String &str, unsigned int fromIndex) const;
    String substring(unsigned int beginIndex) const { return substring(beginIndex, len); }
    String substring(unsigned int beginIndex, unsigned int endIndex) const;

    void replace(char find, char replace);
    void replace(const String &find, const String &replace);
    void remove(unsigned int index);
    void remove(unsigned int index, unsigned int count);
    void toLowerCase(void);
    void toUpperCase(void);
    void trim(void);

    long toInt(void) const;
    float toFloat(void) const;
    double toDouble(void) const;

  protected:
    char *buffer;
    unsigned int capacity;
    unsigned int len;

    void init(void)
    {
        buffer = nullptr;
        capacity = 0;
        len = 0;
    }
    void invalidate(void);
    bool changeBuffer(unsigned int maxStrLen);
    String &copy(const char *cstr, unsigned int length);
    void move(String &rhs);
};

String operator+(const String &lhs, const String &rhs);
String operator+(const String &lhs, const char *rhs);
String operator+(const char *lhs, const String &rhs);
String operator+(const String &lhs, char rhs);
String operator+(char lhs, const String &rhs);
String operator+(const String &lhs, unsigned char rhs);
String operator+(const String &lhs, int rhs);
String operator+(const String &lhs, unsigned int rhs);
String operator+(const String &lhs, long rhs);
String operator+(const String &lhs, unsigned long rhs);
String operator+(const String &lhs, float rhs);
String operator+(const String &lhs, double rhs);
String operator+(const String &lhs, const __FlashStringHelper *rhs);

/* 一時オブジェクトへの連結はコピーせずに使い回す (a + b + c の効率化) */
template <typename T>
inline String operator+(String &&lhs, const T &rhs)
{
    lhs += rhs;
    return static_cast<String &&>(lhs);
}

inline bool operator==(const char *lhs, const String &rhs) { return rhs.equals(lhs); }
inline bool operator!=(const char *lhs, const String &rhs) { return !rhs.equals(lhs); }

#endif /* __cplusplus */
#endif /* String_class_h */
