/*
 * Stream.h - base class for character-based streams
 * SPDX-License-Identifier: MIT
 */
#ifndef Stream_h
#define Stream_h

#include <inttypes.h>
#include "Print.h"

enum LookaheadMode {
    SKIP_ALL,        /* 数字・'-' 以外をすべて読み飛ばす */
    SKIP_NONE,       /* 何も読み飛ばさない */
    SKIP_WHITESPACE  /* 空白・タブ・改行だけ読み飛ばす */
};

#define NO_IGNORE_CHAR '\x01'

class Stream : public Print
{
  protected:
    unsigned long _timeout = 1000;
    unsigned long _startMillis = 0;
    int timedRead();
    int timedPeek();
    int peekNextDigit(LookaheadMode lookahead, bool detectDecimal);

  public:
    virtual int available() = 0;
    virtual int read() = 0;
    virtual int peek() = 0;

    constexpr Stream() {}

    void setTimeout(unsigned long timeout) { _timeout = timeout; }
    unsigned long getTimeout(void) { return _timeout; }

    bool find(const char *target);
    bool find(const uint8_t *target) { return find((const char *)target); }
    bool find(const char *target, size_t length);
    bool find(const uint8_t *target, size_t length) { return find((const char *)target, length); }
    bool find(char target) { return find(&target, 1); }

    bool findUntil(const char *target, const char *terminator);
    bool findUntil(const uint8_t *target, const char *terminator)
    {
        return findUntil((const char *)target, terminator);
    }
    bool findUntil(const char *target, size_t targetLen, const char *terminator, size_t termLen);
    bool findUntil(const uint8_t *target, size_t targetLen, const char *terminator, size_t termLen)
    {
        return findUntil((const char *)target, targetLen, terminator, termLen);
    }

    long parseInt(LookaheadMode lookahead = SKIP_ALL, char ignore = NO_IGNORE_CHAR);
    float parseFloat(LookaheadMode lookahead = SKIP_ALL, char ignore = NO_IGNORE_CHAR);

    size_t readBytes(char *buffer, size_t length);
    size_t readBytes(uint8_t *buffer, size_t length) { return readBytes((char *)buffer, length); }
    size_t readBytesUntil(char terminator, char *buffer, size_t length);
    size_t readBytesUntil(char terminator, uint8_t *buffer, size_t length)
    {
        return readBytesUntil(terminator, (char *)buffer, length);
    }

    String readString();
    String readStringUntil(char terminator);
};

#endif
