/*
 * WCharacter.h - character classification (ASCII only, no locale tables)
 * SPDX-License-Identifier: MIT
 */
#ifndef Character_h
#define Character_h

static inline bool isAscii(int c) { return (c & ~0x7F) == 0; }
static inline bool isDigit(int c) { return c >= '0' && c <= '9'; }
static inline bool isUpperCase(int c) { return c >= 'A' && c <= 'Z'; }
static inline bool isLowerCase(int c) { return c >= 'a' && c <= 'z'; }
static inline bool isAlpha(int c) { return isUpperCase(c) || isLowerCase(c); }
static inline bool isAlphaNumeric(int c) { return isAlpha(c) || isDigit(c); }
static inline bool isSpace(int c) { return c == ' ' || (c >= '\t' && c <= '\r'); }
static inline bool isWhitespace(int c) { return c == ' ' || c == '\t'; }
static inline bool isControl(int c) { return (c >= 0 && c < 0x20) || c == 0x7F; }
static inline bool isPrintable(int c) { return c >= 0x20 && c < 0x7F; }
static inline bool isGraph(int c) { return c > 0x20 && c < 0x7F; }
static inline bool isPunct(int c) { return isGraph(c) && !isAlphaNumeric(c); }
static inline bool isHexadecimalDigit(int c)
{
    return isDigit(c) || (c >= 'a' && c <= 'f') || (c >= 'A' && c <= 'F');
}
static inline int toAscii(int c) { return c & 0x7F; }
static inline int toLowerCase(int c) { return isUpperCase(c) ? c + ('a' - 'A') : c; }
static inline int toUpperCase(int c) { return isLowerCase(c) ? c - ('a' - 'A') : c; }

#endif
