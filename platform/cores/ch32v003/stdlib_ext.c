/*
 * stdlib_ext.c - ltoa(), ultoa(), dtostrf() (avr-libc compatible helpers), ch32_ftoa()
 * SPDX-License-Identifier: MIT
 */
#include <stdint.h>
#include <string.h>

char *ultoa(unsigned long value, char *str, int radix)
{
    char tmp[33];
    char *p = tmp;
    char *o = str;

    if (radix < 2 || radix > 36) {
        *str = '\0';
        return str;
    }
    do {
        unsigned long d = value % (unsigned long)radix;
        *p++ = (char)(d < 10 ? '0' + d : 'a' + d - 10);
        value /= (unsigned long)radix;
    } while (value);

    while (p > tmp) *o++ = *--p;
    *o = '\0';
    return str;
}

char *ltoa(long value, char *str, int radix)
{
    if (radix == 10 && value < 0) {
        str[0] = '-';
        /* LONG_MIN でもオーバーフローしないように */
        ultoa((unsigned long)(-(value + 1)) + 1UL, str + 1, radix);
        return str;
    }
    return ultoa((unsigned long)value, str, radix);
}

/*
 * float -> 10 進文字列 (Print::print(float) / dtostrf() / String(float) 共通)。
 *   IEEE754 のビット列を整数演算だけで 10 進に変換する (浮動小数点演算を使わない)。
 *   CH32V003 には FPU も乗算命令もなく、float の加減算ルーチンだけで約 2.5 KB、
 *   double なら約 8 KB を Flash に追加してしまうため。
 *   丸めは「正確な値の四捨五入」(AVR の print(float) と同じく 0.5 は切り上げ)。
 *   buf は 24 byte 以上。戻り値は書き込んだ文字数。
 */
int ch32_ftoa(float val, unsigned char prec, char *buf)
{
    static const uint32_t pow10[10] = {
        1UL, 10UL, 100UL, 1000UL, 10000UL, 100000UL,
        1000000UL, 10000000UL, 100000000UL, 1000000000UL,
    };
    union {
        float f;
        uint32_t u;
    } cv;
    cv.f = val;
    uint32_t bits = cv.u;
    int exp = (int)((bits >> 23) & 0xFFu);
    uint32_t mant = bits & 0x7FFFFFu;
    char *p = buf;

    if (prec > 9) prec = 9;
    if (exp == 0xFF) {
        strcpy(buf, mant ? "nan" : ((bits >> 31) ? "-inf" : "inf"));
        return (int)strlen(buf);
    }
    if (exp - 127 >= 32) { /* |val| >= 2^32 */
        strcpy(buf, "ovf");
        return 3;
    }
    if ((bits >> 31) && (bits & 0x7FFFFFFFu)) *p++ = '-';

    uint32_t m;
    int e2; /* |val| = m * 2^e2 */
    if (exp == 0) {
        m = mant;
        e2 = -126 - 23;
    } else {
        m = mant | 0x800000u;
        e2 = exp - 127 - 23;
    }

    const uint32_t scale = pow10[prec];
    uint32_t ip;       /* 整数部 */
    uint32_t fs = 0;   /* 小数部 * 10^prec (四捨五入済み) */
    if (e2 >= 0) {
        ip = m << e2;  /* exp - 127 < 32 なので 32bit に収まる */
    } else {
        int k = -e2;   /* 1..149 */
        uint32_t frac;
        if (k < 32) {
            ip = m >> k;
            frac = m & ((1UL << k) - 1UL);
        } else {
            ip = 0;
            frac = m;
        }
        /* fs = round(frac * 10^prec / 2^k)。frac < 2^24, 10^prec < 2^30 → 積 < 2^54 */
        if (k < 56) {
            uint64_t prod = (uint64_t)frac * scale + ((uint64_t)1 << (k - 1));
            fs = (uint32_t)(prod >> k);
        }
        if (fs >= scale) { /* 繰り上がり (例: 9.999 → 10.00) */
            fs -= scale;
            ip++;
        }
    }

    ultoa(ip, p, 10);
    p += strlen(p);
    if (prec > 0) {
        *p++ = '.';
        for (int i = (int)prec - 1; i >= 0; i--) {
            p[i] = (char)('0' + fs % 10UL);
            fs /= 10UL;
        }
        p += prec;
    }
    *p = '\0';
    return (int)(p - buf);
}

/* avr-libc 互換。width > 0: 右詰め, width < 0: 左詰め。prec は最大 9 */
char *dtostrf(double val, signed char width, unsigned char prec, char *sout)
{
    char buf[24];
    int len = ch32_ftoa((float)val, prec, buf);

    int w = (width < 0) ? -width : width;
    if (len >= w) {
        memcpy(sout, buf, (size_t)len + 1);
        return sout;
    }
    int pad = w - len;
    if (width > 0) {
        memset(sout, ' ', (size_t)pad);
        memcpy(sout + pad, buf, (size_t)len + 1);
    } else {
        memcpy(sout, buf, (size_t)len);
        memset(sout + len, ' ', (size_t)pad);
        sout[w] = '\0';
    }
    return sout;
}
