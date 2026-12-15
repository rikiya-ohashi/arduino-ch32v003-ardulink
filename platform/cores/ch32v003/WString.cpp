/*
 * WString.cpp - Arduino String class
 *
 * 2 KB の SRAM しかないので、ロケール表や strtod を引き込まないよう
 * 大文字小文字変換・数値変換は自前の ASCII 実装にしている。
 *
 * SPDX-License-Identifier: MIT
 */
#include "Arduino.h"
#include "WString.h"
#include "wiring_private.h"

static inline char ascii_lower(char c) { return (c >= 'A' && c <= 'Z') ? (char)(c + 32) : c; }
static inline char ascii_upper(char c) { return (c >= 'a' && c <= 'z') ? (char)(c - 32) : c; }
static inline bool ascii_space(char c) { return c == ' ' || (c >= '\t' && c <= '\r'); }

/* ---------------------------------------------------------------------------
 * Constructors / destructor
 * ------------------------------------------------------------------------- */
String::String(const char *cstr)
{
    init();
    if (cstr) copy(cstr, (unsigned int)strlen(cstr));
}

String::String(const char *cstr, unsigned int length)
{
    init();
    if (cstr) copy(cstr, length);
}

String::String(const String &value)
{
    init();
    *this = value;
}

String::String(const __FlashStringHelper *pstr)
{
    init();
    *this = pstr;
}

String::String(String &&rval) noexcept
{
    init();
    move(rval);
}

String::String(char c)
{
    init();
    char buf[2] = { c, 0 };
    *this = buf;
}

String::String(unsigned char value, unsigned char base)
{
    init();
    char buf[1 + 8 * sizeof(unsigned char)];
    ultoa(value, buf, base);
    *this = buf;
}

String::String(int value, unsigned char base)
{
    init();
    char buf[2 + 8 * sizeof(int)];
    ltoa(value, buf, base);
    *this = buf;
}

String::String(unsigned int value, unsigned char base)
{
    init();
    char buf[1 + 8 * sizeof(unsigned int)];
    ultoa(value, buf, base);
    *this = buf;
}

String::String(long value, unsigned char base)
{
    init();
    char buf[2 + 8 * sizeof(long)];
    ltoa(value, buf, base);
    *this = buf;
}

String::String(unsigned long value, unsigned char base)
{
    init();
    char buf[1 + 8 * sizeof(unsigned long)];
    ultoa(value, buf, base);
    *this = buf;
}

String::String(float value, unsigned char decimalPlaces)
{
    init();
    char buf[24];
    ch32_ftoa(value, decimalPlaces, buf);
    *this = buf;
}

String::String(double value, unsigned char decimalPlaces)
{
    init();
    char buf[24];
    ch32_ftoa((float)value, decimalPlaces, buf);
    *this = buf;
}

String::~String(void)
{
    if (buffer) free(buffer);
}

/* ---------------------------------------------------------------------------
 * Memory management
 * ------------------------------------------------------------------------- */
void String::invalidate(void)
{
    if (buffer) free(buffer);
    init();
}

bool String::reserve(unsigned int size)
{
    if (buffer && capacity >= size) return true;
    if (changeBuffer(size)) {
        if (len == 0) buffer[0] = 0;
        return true;
    }
    return false;
}

bool String::changeBuffer(unsigned int maxStrLen)
{
    char *newbuffer = (char *)realloc(buffer, maxStrLen + 1);
    if (newbuffer) {
        buffer = newbuffer;
        capacity = maxStrLen;
        return true;
    }
    return false;
}

String &String::copy(const char *cstr, unsigned int length)
{
    if (!reserve(length)) {
        invalidate();
        return *this;
    }
    len = length;
    memmove(buffer, cstr, length);
    buffer[len] = 0;
    return *this;
}

void String::move(String &rhs)
{
    if (this == &rhs) return;
    if (buffer) free(buffer);
    buffer = rhs.buffer;
    capacity = rhs.capacity;
    len = rhs.len;
    rhs.init();
}

String &String::operator=(const String &rhs)
{
    if (this == &rhs) return *this;
    if (rhs.buffer) copy(rhs.buffer, rhs.len);
    else invalidate();
    return *this;
}

String &String::operator=(String &&rval) noexcept
{
    move(rval);
    return *this;
}

String &String::operator=(const char *cstr)
{
    if (cstr) copy(cstr, (unsigned int)strlen(cstr));
    else invalidate();
    return *this;
}

String &String::operator=(const __FlashStringHelper *pstr)
{
    return *this = reinterpret_cast<const char *>(pstr);
}

/* ---------------------------------------------------------------------------
 * concat
 * ------------------------------------------------------------------------- */
bool String::concat(const char *cstr, unsigned int length)
{
    if (!cstr) return false;
    if (length == 0) return true;

    unsigned int newlen = len + length;
    if (buffer && cstr >= buffer && cstr <= buffer + capacity) {
        /* 自分自身の一部を連結する場合は realloc 後のアドレスで参照し直す */
        size_t offset = (size_t)(cstr - buffer);
        if (!reserve(newlen)) return false;
        memmove(buffer + len, buffer + offset, length);
    } else {
        if (!reserve(newlen)) return false;
        memcpy(buffer + len, cstr, length);
    }
    len = newlen;
    buffer[len] = 0;
    return true;
}

bool String::concat(const String &s)
{
    return concat(s.buffer, s.len);
}

bool String::concat(const char *cstr)
{
    if (!cstr) return false;
    return concat(cstr, (unsigned int)strlen(cstr));
}

bool String::concat(char c)
{
    return concat(&c, 1);
}

bool String::concat(unsigned char num)
{
    char buf[1 + 3 * sizeof(unsigned char)];
    ultoa(num, buf, 10);
    return concat(buf);
}

bool String::concat(int num)
{
    char buf[2 + 3 * sizeof(int)];
    ltoa(num, buf, 10);
    return concat(buf);
}

bool String::concat(unsigned int num)
{
    char buf[1 + 3 * sizeof(unsigned int)];
    ultoa(num, buf, 10);
    return concat(buf);
}

bool String::concat(long num)
{
    char buf[2 + 3 * sizeof(long)];
    ltoa(num, buf, 10);
    return concat(buf);
}

bool String::concat(unsigned long num)
{
    char buf[1 + 3 * sizeof(unsigned long)];
    ultoa(num, buf, 10);
    return concat(buf);
}

bool String::concat(float num)
{
    char buf[24];
    ch32_ftoa(num, 2, buf);
    return concat(buf);
}

bool String::concat(double num)
{
    return concat((float)num);
}

bool String::concat(const __FlashStringHelper *str)
{
    return concat(reinterpret_cast<const char *>(str));
}

/* ---------------------------------------------------------------------------
 * operator+
 * ------------------------------------------------------------------------- */
#define STRING_PLUS_IMPL(rhs_type)                         \
    String operator+(const String &lhs, rhs_type rhs)      \
    {                                                      \
        String s(lhs);                                     \
        s.concat(rhs);                                     \
        return s;                                          \
    }

STRING_PLUS_IMPL(const String &)
STRING_PLUS_IMPL(const char *)
STRING_PLUS_IMPL(char)
STRING_PLUS_IMPL(unsigned char)
STRING_PLUS_IMPL(int)
STRING_PLUS_IMPL(unsigned int)
STRING_PLUS_IMPL(long)
STRING_PLUS_IMPL(unsigned long)
STRING_PLUS_IMPL(float)
STRING_PLUS_IMPL(double)
STRING_PLUS_IMPL(const __FlashStringHelper *)

String operator+(const char *lhs, const String &rhs)
{
    String s(lhs);
    s.concat(rhs);
    return s;
}

String operator+(char lhs, const String &rhs)
{
    String s(lhs);
    s.concat(rhs);
    return s;
}

/* ---------------------------------------------------------------------------
 * Comparison
 * ------------------------------------------------------------------------- */
int String::compareTo(const String &s) const
{
    if (!buffer || !s.buffer) {
        if (s.buffer && s.len > 0) return 0 - *(const unsigned char *)s.buffer;
        if (buffer && len > 0) return *(const unsigned char *)buffer;
        return 0;
    }
    return strcmp(buffer, s.buffer);
}

bool String::equals(const String &s2) const
{
    return (len == s2.len && compareTo(s2) == 0);
}

bool String::equals(const char *cstr) const
{
    if (len == 0) return (cstr == NULL || *cstr == 0);
    if (cstr == NULL) return buffer[0] == 0;
    return strcmp(buffer, cstr) == 0;
}

bool String::equalsIgnoreCase(const String &s2) const
{
    if (this == &s2) return true;
    if (len != s2.len) return false;
    if (len == 0) return true;
    const char *p1 = buffer;
    const char *p2 = s2.buffer;
    while (*p1) {
        if (ascii_lower(*p1++) != ascii_lower(*p2++)) return false;
    }
    return true;
}

bool String::startsWith(const String &prefix) const
{
    if (len < prefix.len) return false;
    return startsWith(prefix, 0);
}

bool String::startsWith(const String &prefix, unsigned int offset) const
{
    if (prefix.len > len || offset > len - prefix.len || !buffer || !prefix.buffer) return false;
    return strncmp(&buffer[offset], prefix.buffer, prefix.len) == 0;
}

bool String::endsWith(const String &suffix) const
{
    if (len < suffix.len || !buffer || !suffix.buffer) return false;
    return strcmp(&buffer[len - suffix.len], suffix.buffer) == 0;
}

/* ---------------------------------------------------------------------------
 * Character access
 * ------------------------------------------------------------------------- */
char String::charAt(unsigned int index) const
{
    return operator[](index);
}

void String::setCharAt(unsigned int index, char c)
{
    if (index < len) buffer[index] = c;
}

char &String::operator[](unsigned int index)
{
    static char dummy_writable_char;
    if (index >= len || !buffer) {
        dummy_writable_char = 0;
        return dummy_writable_char;
    }
    return buffer[index];
}

char String::operator[](unsigned int index) const
{
    if (index >= len || !buffer) return 0;
    return buffer[index];
}

void String::getBytes(unsigned char *buf, unsigned int bufsize, unsigned int index) const
{
    if (!bufsize || !buf) return;
    if (index >= len) {
        buf[0] = 0;
        return;
    }
    unsigned int n = bufsize - 1;
    if (n > len - index) n = len - index;
    memcpy(buf, buffer + index, n);
    buf[n] = 0;
}

/* ---------------------------------------------------------------------------
 * Search
 * ------------------------------------------------------------------------- */
int String::indexOf(char c) const
{
    return indexOf(c, 0);
}

int String::indexOf(char ch, unsigned int fromIndex) const
{
    if (fromIndex >= len) return -1;
    const char *temp = strchr(buffer + fromIndex, ch);
    if (temp == NULL) return -1;
    return (int)(temp - buffer);
}

int String::indexOf(const String &s2) const
{
    return indexOf(s2, 0);
}

int String::indexOf(const String &s2, unsigned int fromIndex) const
{
    if (fromIndex >= len) return -1;
    const char *found = strstr(buffer + fromIndex, s2.c_str());
    if (found == NULL) return -1;
    return (int)(found - buffer);
}

int String::lastIndexOf(char theChar) const
{
    return lastIndexOf(theChar, len - 1);
}

int String::lastIndexOf(char ch, unsigned int fromIndex) const
{
    if (fromIndex >= len) return -1;
    for (int i = (int)fromIndex; i >= 0; i--) {
        if (buffer[i] == ch) return i;
    }
    return -1;
}

int String::lastIndexOf(const String &s2) const
{
    return lastIndexOf(s2, len - 1);
}

int String::lastIndexOf(const String &s2, unsigned int fromIndex) const
{
    if (s2.len == 0 || len == 0 || s2.len > len) return -1;
    if (fromIndex >= len) fromIndex = len - 1;
    int found = -1;
    for (unsigned int i = 0; i <= fromIndex; i++) {
        if (i + s2.len > len) break;
        if (strncmp(buffer + i, s2.buffer, s2.len) == 0) found = (int)i;
    }
    return found;
}

String String::substring(unsigned int left, unsigned int right) const
{
    if (left > right) {
        unsigned int temp = right;
        right = left;
        left = temp;
    }
    String out;
    if (left >= len) return out;
    if (right > len) right = len;
    out.copy(buffer + left, right - left);
    return out;
}

/* ---------------------------------------------------------------------------
 * Modification
 * ------------------------------------------------------------------------- */
void String::replace(char find, char replace)
{
    if (!buffer) return;
    for (char *p = buffer; *p; p++) {
        if (*p == find) *p = replace;
    }
}

void String::replace(const String &find, const String &replace)
{
    if (len == 0 || find.len == 0) return;
    int diff = (int)replace.len - (int)find.len;
    char *readFrom = buffer;
    char *foundAt;

    if (diff == 0) {
        while ((foundAt = strstr(readFrom, find.buffer)) != NULL) {
            memcpy(foundAt, replace.c_str(), replace.len);
            readFrom = foundAt + replace.len;
        }
    } else if (diff < 0) {
        unsigned int size = len;
        char *writeTo = buffer;
        while ((foundAt = strstr(readFrom, find.buffer)) != NULL) {
            unsigned int n = (unsigned int)(foundAt - readFrom);
            memmove(writeTo, readFrom, n);
            writeTo += n;
            memcpy(writeTo, replace.c_str(), replace.len);
            writeTo += replace.len;
            readFrom = foundAt + find.len;
            size += diff;
        }
        memmove(writeTo, readFrom, strlen(readFrom) + 1);
        len = size;
    } else {
        unsigned int size = len;
        while ((foundAt = strstr(readFrom, find.buffer)) != NULL) {
            readFrom = foundAt + find.len;
            size += diff;
        }
        if (size == len) return;
        if (size > capacity && !changeBuffer(size)) return;
        int index = (int)len - 1;
        while (index >= 0 && (index = lastIndexOf(find, (unsigned int)index)) >= 0) {
            readFrom = buffer + index + find.len;
            memmove(readFrom + diff, readFrom, len - (unsigned int)(readFrom - buffer));
            len += diff;
            buffer[len] = 0;
            memcpy(buffer + index, replace.c_str(), replace.len);
            index--;
        }
    }
}

void String::remove(unsigned int index)
{
    remove(index, (unsigned int)-1);
}

void String::remove(unsigned int index, unsigned int count)
{
    if (index >= len || count == 0) return;
    if (count > len - index) count = len - index;
    char *writeTo = buffer + index;
    len -= count;
    memmove(writeTo, buffer + index + count, len - index);
    buffer[len] = 0;
}

void String::toLowerCase(void)
{
    if (!buffer) return;
    for (char *p = buffer; *p; p++) *p = ascii_lower(*p);
}

void String::toUpperCase(void)
{
    if (!buffer) return;
    for (char *p = buffer; *p; p++) *p = ascii_upper(*p);
}

void String::trim(void)
{
    if (!buffer || len == 0) return;
    char *begin = buffer;
    while (ascii_space(*begin)) begin++;
    char *end = buffer + len - 1;
    while (end >= begin && ascii_space(*end)) end--;
    len = (unsigned int)(end + 1 - begin);
    if (begin > buffer) memmove(buffer, begin, len);
    buffer[len] = 0;
}

/* ---------------------------------------------------------------------------
 * Conversion
 * ------------------------------------------------------------------------- */
long String::toInt(void) const
{
    if (!buffer) return 0;
    const char *p = buffer;
    while (ascii_space(*p)) p++;
    bool neg = false;
    if (*p == '-' || *p == '+') {
        neg = (*p == '-');
        p++;
    }
    long v = 0;
    while (*p >= '0' && *p <= '9') {
        v = v * 10 + (*p - '0');
        p++;
    }
    return neg ? -v : v;
}

/* 単精度で解析する (倍精度のソフトウェア浮動小数点を Flash に入れないため) */
float String::toFloat(void) const
{
    if (!buffer) return 0.0f;
    const char *p = buffer;
    while (ascii_space(*p)) p++;
    bool neg = false;
    if (*p == '-' || *p == '+') {
        neg = (*p == '-');
        p++;
    }
    float v = 0.0f;
    while (*p >= '0' && *p <= '9') {
        v = v * 10.0f + (float)(*p - '0');
        p++;
    }
    if (*p == '.') {
        p++;
        float scale = 0.1f;
        while (*p >= '0' && *p <= '9') {
            v += (float)(*p - '0') * scale;
            scale *= 0.1f;
            p++;
        }
    }
    if (*p == 'e' || *p == 'E') {
        p++;
        bool eneg = false;
        if (*p == '-' || *p == '+') {
            eneg = (*p == '-');
            p++;
        }
        int e = 0;
        while (*p >= '0' && *p <= '9' && e < 100) {
            e = e * 10 + (*p - '0');
            p++;
        }
        while (e-- > 0) v = eneg ? v * 0.1f : v * 10.0f;
    }
    return neg ? -v : v;
}

double String::toDouble(void) const
{
    return (double)toFloat();
}
