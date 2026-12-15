/*
 * Printable.h
 * SPDX-License-Identifier: MIT
 */
#ifndef Printable_h
#define Printable_h

#include <stddef.h>

class Print;

/* Print::print() で出力できるようにするためのインターフェース */
class Printable
{
  public:
    virtual size_t printTo(Print &p) const = 0;
};

#endif
