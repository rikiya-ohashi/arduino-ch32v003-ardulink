/*
 * abi.cpp - minimal C++ runtime support (no libstdc++ needed)
 * SPDX-License-Identifier: MIT
 */
#include <stdlib.h>
#include <stddef.h>

void *operator new(size_t size)
{
    return malloc(size);
}

void *operator new[](size_t size)
{
    return malloc(size);
}

void operator delete(void *ptr) noexcept
{
    free(ptr);
}

void operator delete[](void *ptr) noexcept
{
    free(ptr);
}

void operator delete(void *ptr, size_t) noexcept
{
    free(ptr);
}

void operator delete[](void *ptr, size_t) noexcept
{
    free(ptr);
}

extern "C" void __cxa_pure_virtual(void)
{
    for (;;) {
    }
}

/* マイコンでは main() から戻らないので、グローバルデストラクタの登録は不要 */
extern "C" int atexit(void (*func)(void))
{
    (void)func;
    return 0;
}
