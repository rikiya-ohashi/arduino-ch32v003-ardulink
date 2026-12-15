/*
 * Stream.cpp
 * SPDX-License-Identifier: MIT
 */
#include "Arduino.h"
#include "Stream.h"

int Stream::timedRead()
{
    _startMillis = millis();
    do {
        int c = read();
        if (c >= 0) return c;
        yield();
    } while (millis() - _startMillis < _timeout);
    return -1;
}

int Stream::timedPeek()
{
    _startMillis = millis();
    do {
        int c = peek();
        if (c >= 0) return c;
        yield();
    } while (millis() - _startMillis < _timeout);
    return -1;
}

int Stream::peekNextDigit(LookaheadMode lookahead, bool detectDecimal)
{
    for (;;) {
        int c = timedPeek();
        if (c < 0 || c == '-' || (c >= '0' && c <= '9') || (detectDecimal && c == '.')) {
            return c;
        }
        switch (lookahead) {
        case SKIP_NONE:
            return -1;
        case SKIP_WHITESPACE:
            if (c != ' ' && c != '\t' && c != '\r' && c != '\n') return -1;
            break;
        case SKIP_ALL:
        default:
            break;
        }
        read(); /* 読み飛ばす */
    }
}

/* 一致済み長さ matched の状態で文字 c を受け取ったときの新しい一致長 (KMP の素朴版) */
static size_t advance_match(const char *t, size_t matched, char c)
{
    if (t[matched] == c) return matched + 1;
    for (size_t k = matched; k > 0; k--) {
        if (t[k - 1] == c && memcmp(t, t + matched - k + 1, k - 1) == 0) return k;
    }
    return 0;
}

bool Stream::find(const char *target)
{
    return findUntil(target, strlen(target), NULL, 0);
}

bool Stream::find(const char *target, size_t length)
{
    return findUntil(target, length, NULL, 0);
}

bool Stream::findUntil(const char *target, const char *terminator)
{
    return findUntil(target, strlen(target), terminator, terminator ? strlen(terminator) : 0);
}

bool Stream::findUntil(const char *target, size_t targetLen, const char *terminator, size_t termLen)
{
    if (target == NULL || targetLen == 0) return true;

    size_t t_idx = 0;
    size_t term_idx = 0;
    for (;;) {
        int c = timedRead();
        if (c < 0) return false;

        t_idx = advance_match(target, t_idx, (char)c);
        if (t_idx >= targetLen) return true;

        if (terminator != NULL && termLen > 0) {
            term_idx = advance_match(terminator, term_idx, (char)c);
            if (term_idx >= termLen) return false;
        }
    }
}

long Stream::parseInt(LookaheadMode lookahead, char ignore)
{
    bool negative = false;
    long value = 0;

    int c = peekNextDigit(lookahead, false);
    if (c < 0) return 0;

    do {
        if (c == ignore) {
            /* skip */
        } else if (c == '-') {
            negative = true;
        } else if (c >= '0' && c <= '9') {
            value = value * 10 + (c - '0');
        }
        read();
        c = timedPeek();
    } while ((c >= '0' && c <= '9') || c == ignore);

    return negative ? -value : value;
}

float Stream::parseFloat(LookaheadMode lookahead, char ignore)
{
    bool negative = false;
    bool fraction = false;
    float value = 0.0f;
    float scale = 1.0f;

    int c = peekNextDigit(lookahead, true);
    if (c < 0) return 0.0f;

    do {
        if (c == ignore) {
            /* skip */
        } else if (c == '-') {
            negative = true;
        } else if (c == '.') {
            fraction = true;
        } else if (c >= '0' && c <= '9') {
            if (fraction) {
                scale *= 0.1f;
                value += (float)(c - '0') * scale;
            } else {
                value = value * 10.0f + (float)(c - '0');
            }
        }
        read();
        c = timedPeek();
    } while ((c >= '0' && c <= '9') || (c == '.' && !fraction) || c == ignore);

    return negative ? -value : value;
}

size_t Stream::readBytes(char *buffer, size_t length)
{
    size_t count = 0;
    while (count < length) {
        int c = timedRead();
        if (c < 0) break;
        *buffer++ = (char)c;
        count++;
    }
    return count;
}

size_t Stream::readBytesUntil(char terminator, char *buffer, size_t length)
{
    size_t index = 0;
    while (index < length) {
        int c = timedRead();
        if (c < 0 || c == terminator) break;
        *buffer++ = (char)c;
        index++;
    }
    return index;
}

String Stream::readString()
{
    String ret;
    int c = timedRead();
    while (c >= 0) {
        ret += (char)c;
        c = timedRead();
    }
    return ret;
}

String Stream::readStringUntil(char terminator)
{
    String ret;
    int c = timedRead();
    while (c >= 0 && c != terminator) {
        ret += (char)c;
        c = timedRead();
    }
    return ret;
}
