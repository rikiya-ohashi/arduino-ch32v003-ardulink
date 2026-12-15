/*
 * syscalls.c - newlib-nano 用の最小システムコール
 *
 *   _sbrk  : ヒープ (bss の末尾 `end` からスタック手前まで)
 *   _write : printf()/putchar() の出力を Serial へ (Serial.begin() 後のみ)
 *
 * ch32fun の printf / puts は weak 定義で _write / putchar を呼ぶ。
 * SPDX-License-Identifier: MIT
 */
#include <stddef.h>
#include <stdint.h>
#include <sys/stat.h>

/* スタック用に最低限残しておくバイト数 */
#ifndef CH32_STACK_RESERVE
#define CH32_STACK_RESERVE 256
#endif

extern char end; /* ch32fun.ld: PROVIDE(end = .) */

int (*ch32_stdout_write)(const char *buf, int len) = 0;

void *_sbrk(ptrdiff_t incr)
{
    static char *heap_end;
    char *sp;
    char *prev;

    __asm__ volatile("mv %0, sp" : "=r"(sp));
    if (heap_end == 0) heap_end = &end;

    if (heap_end + incr > sp - CH32_STACK_RESERVE) {
        return (void *)-1;
    }
    prev = heap_end;
    heap_end += incr;
    return prev;
}

int _write(int fd, const char *buf, int size)
{
    (void)fd;
    if (ch32_stdout_write) return ch32_stdout_write(buf, size);
    return size;
}

#undef putchar
int putchar(int c)
{
    char ch = (char)c;
    _write(1, &ch, 1);
    return (unsigned char)c;
}

int _read(int fd, char *buf, int size)
{
    (void)fd; (void)buf; (void)size;
    return 0;
}

int _close(int fd)
{
    (void)fd;
    return -1;
}

int _lseek(int fd, int ptr, int dir)
{
    (void)fd; (void)ptr; (void)dir;
    return 0;
}

int _fstat(int fd, struct stat *st)
{
    (void)fd;
    st->st_mode = S_IFCHR;
    return 0;
}

int _isatty(int fd)
{
    (void)fd;
    return 1;
}

int _getpid(void)
{
    return 1;
}

int _kill(int pid, int sig)
{
    (void)pid; (void)sig;
    return -1;
}

void _exit(int status)
{
    (void)status;
    for (;;) {
    }
}
