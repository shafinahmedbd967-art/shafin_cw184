/*
 * basen.c - the Base-N app: binary, octal, decimal and hexadecimal.
 *
 * Numbers are 32-bit signed integers. Negative numbers are shown in two's
 * complement in BIN / OCT / HEX, so -1 is FFFFFFFF in hex.
 * Conversion uses repeated division: 13 = 1101 in binary because
 *   13 ÷ 2 = 6 r 1,  6 ÷ 2 = 3 r 0,  3 ÷ 2 = 1 r 1,  1 ÷ 2 = 0 r 1  (read upwards)
 */
#include "cw.h"
#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

int basen_check(double x, long long *out)
{
    if (x != floor(x) || x > 2147483647.0 || x < -2147483648.0) return 0;
    *out = (long long)x;
    return 1;
}

int basen_format(long long v, int base, char *out, size_t n)
{
    static const char DIGITS[] = "0123456789ABCDEF";
    char buf[40];
    int len = 0, i;
    uint32_t u;

    if (base == 10) { snprintf(out, n, "%lld", v); return 1; }
    u = (uint32_t)(int32_t)v;          /* two's complement bit pattern */
    do {
        buf[len++] = DIGITS[u % (uint32_t)base];   /* remainder = next digit */
        u /= (uint32_t)base;
    } while (u > 0 && len < 39);
    if ((size_t)len >= n) return 0;
    for (i = 0; i < len; i++) out[i] = buf[len - 1 - i];   /* read upwards */
    out[len] = '\0';
    return 1;
}
