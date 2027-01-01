/*
 * value.c - the numbers the calculator works with.
 *
 * A Value is either a number or a matrix. Numbers are complex (im = 0 for
 * real numbers) and also carry an exact fraction num/den when the result is
 * rational, so 1/3 + 1/6 is kept as 1/2 and not 0.4999999999.
 */
#include "cw.h"
#include <math.h>
#include <stdio.h>
#include <string.h>
#include <stdlib.h>

Settings cw_settings = { ANG_DEG, FMT_NORM, 0, 0, 0, 10, 0 };

const char *cw_error_text(CwError e)
{
    switch (e) {
    case ERR_NONE:       return "OK";
    case ERR_SYNTAX:     return "Syntax ERROR";
    case ERR_MATH:       return "Math ERROR";
    case ERR_STACK:      return "Stack ERROR";
    case ERR_DIMENSION:  return "Dimension ERROR";
    case ERR_ARGUMENT:   return "Argument ERROR";
    case ERR_CANT_SOLVE: return "Can't Solve";
    case ERR_TIME:       return "Time Out";
    case ERR_RANGE:      return "Range ERROR";
    case ERR_VARIABLE:   return "Variable ERROR";
    case ERR_CIRCULAR:   return "Circular ERROR";
    }
    return "ERROR";
}

/* ================================================================ creating */

Value val_real(double x)
{
    Value v;
    memset(&v, 0, sizeof v);
    v.kind = VAL_NUM;
    v.z.re = x;
    v.den = 1;
    /* whole numbers are exact fractions n/1 */
    if (isfinite(x) && fabs(x) < 1e15 && x == floor(x)) {
        v.exact = 1;
        v.num = (long long)x;
    }
    return v;
}

Value val_frac(long long num, long long den)
{
    Value v;
    long long g;
    memset(&v, 0, sizeof v);
    v.kind = VAL_NUM;
    if (den < 0) { num = -num; den = -den; }
    g = num_gcd(num < 0 ? -num : num, den);
    if (g > 1) { num /= g; den /= g; }
    v.exact = 1;
    v.num = num;
    v.den = den;
    v.z.re = (double)num / (double)den;
    return v;
}

Value val_cplx(double re, double im)
{
    Value v;
    if (im == 0.0) return val_real(re);
    memset(&v, 0, sizeof v);
    v.kind = VAL_NUM;
    v.z.re = re;
    v.z.im = im;
    v.den = 1;
    return v;
}

Value val_matrix(const Matrix *m)
{
    Value v;
    memset(&v, 0, sizeof v);
    v.kind = VAL_MAT;
    v.m = *m;
    v.den = 1;
    return v;
}

Value val_vector(const Matrix *m)
{
    Value v = val_matrix(m);
    v.kind = VAL_VEC;
    return v;
}

static int is_arr(const Value *v) { return v->kind == VAL_MAT || v->kind == VAL_VEC; }

int val_is_real(const Value *v)
{
    return v->kind == VAL_NUM && v->z.im == 0.0;
}

double val_to_double(const Value *v)
{
    return v->z.re;
}

/* ================================================================ complex maths */

Cplx c_add(Cplx a, Cplx b) { Cplx r = { a.re + b.re, a.im + b.im }; return r; }
Cplx c_sub(Cplx a, Cplx b) { Cplx r = { a.re - b.re, a.im - b.im }; return r; }

Cplx c_mul(Cplx a, Cplx b)
{
    Cplx r = { a.re * b.re - a.im * b.im, a.re * b.im + a.im * b.re };
    return r;
}

Cplx c_div(Cplx a, Cplx b, int *ok)
{
    Cplx r = { 0, 0 };
    double d = b.re * b.re + b.im * b.im;
    if (d == 0.0) { *ok = 0; return r; }
    r.re = (a.re * b.re + a.im * b.im) / d;
    r.im = (a.im * b.re - a.re * b.im) / d;
    return r;
}

double c_abs(Cplx a) { return hypot(a.re, a.im); }
double c_arg(Cplx a) { return atan2(a.im, a.re); }

Cplx c_exp(Cplx a)
{
    double m = exp(a.re);
    Cplx r = { m * cos(a.im), m * sin(a.im) };
    return r;
}

Cplx c_ln(Cplx a, int *ok)
{
    Cplx r = { 0, 0 };
    if (a.re == 0.0 && a.im == 0.0) { *ok = 0; return r; }
    r.re = log(c_abs(a));
    r.im = c_arg(a);
    return r;
}

Cplx c_sqrt(Cplx a)
{
    Cplx r;
    double m;
    if (a.im == 0.0) {
        if (a.re >= 0) { r.re = sqrt(a.re); r.im = 0; }
        else           { r.re = 0; r.im = sqrt(-a.re); }
        return r;
    }
    m = c_abs(a);
    r.re = sqrt((m + a.re) / 2.0);
    r.im = (a.im < 0 ? -1 : 1) * sqrt((m - a.re) / 2.0);
    return r;
}

Cplx c_pow(Cplx a, Cplx b, int *ok)
{
    Cplx r = { 0, 0 };
    /* integer powers by repeated squaring keep results like i^2 = -1 exact */
    if (b.im == 0.0 && b.re == floor(b.re) && fabs(b.re) <= 1024) {
        long n = (long)fabs(b.re);
        Cplx base = a, acc = { 1, 0 };
        while (n > 0) {
            if (n & 1) acc = c_mul(acc, base);
            base = c_mul(base, base);
            n >>= 1;
        }
        if (b.re < 0) {
            Cplx one = { 1, 0 };
            return c_div(one, acc, ok);
        }
        return acc;
    }
    if (a.re == 0.0 && a.im == 0.0) {
        if (b.re > 0) return r;
        *ok = 0;
        return r;
    }
    r = c_ln(a, ok);
    return c_exp(c_mul(b, r));
}

/* ================================================================ exact fractions */

/* a/b + c/d = (ad + cb) / bd  -- returns 0 if the numbers get too big */
static int frac_add(long long an, long long ad, long long bn, long long bd,
                    long long *rn, long long *rd)
{
    long long t1, t2, n, d;
    if (__builtin_mul_overflow(an, bd, &t1)) return 0;
    if (__builtin_mul_overflow(bn, ad, &t2)) return 0;
    if (__builtin_add_overflow(t1, t2, &n)) return 0;
    if (__builtin_mul_overflow(ad, bd, &d)) return 0;
    *rn = n; *rd = d;
    return 1;
}

static int frac_mul(long long an, long long ad, long long bn, long long bd,
                    long long *rn, long long *rd)
{
    /* cancel first so the numbers stay small */
    long long g1 = num_gcd(an < 0 ? -an : an, bd);
    long long g2 = num_gcd(bn < 0 ? -bn : bn, ad);
    if (g1 == 0) g1 = 1;
    if (g2 == 0) g2 = 1;
    an /= g1; bd /= g1;
    bn /= g2; ad /= g2;
    if (__builtin_mul_overflow(an, bn, rn)) return 0;
    if (__builtin_mul_overflow(ad, bd, rd)) return 0;
    return 1;
}

/* When an exact fraction can't be kept, store the decimal and make sure
 * whole-number results are still marked exact. */
static Value from_cplx(Cplx z)
{
    if (fabs(z.im) < 1e-14 * (fabs(z.re) + 1e-300) || z.im == 0.0)
        return val_real(z.re);
    return val_cplx(z.re, z.im);
}

static int matrix_error(CwStatus *st)
{
    st->err = ERR_DIMENSION;
    return 0;
}

Value val_add(Value a, Value b, CwStatus *st)
{
    long long n, d;
    if (is_arr(&a) || is_arr(&b)) {
        Matrix r;
        Value out;
        if (a.kind != b.kind || !mat_add(&a.m, &b.m, &r, +1)) { matrix_error(st); return a; }
        out = val_matrix(&r);
        out.kind = a.kind;
        return out;
    }
    if (a.exact && b.exact && frac_add(a.num, a.den, b.num, b.den, &n, &d))
        return val_frac(n, d);
    return from_cplx(c_add(a.z, b.z));
}

Value val_neg(Value a)
{
    if (is_arr(&a)) {
        Matrix r;
        ValKind k = a.kind;
        mat_scale(&a.m, -1.0, &r);
        a = val_matrix(&r);
        a.kind = k;
        return a;
    }
    a.z.re = -a.z.re;
    a.z.im = -a.z.im;
    if (a.z.re == 0.0) a.z.re = 0.0;    /* no "-0" */
    a.num = -a.num;
    return a;
}

Value val_sub(Value a, Value b, CwStatus *st)
{
    return val_add(a, val_neg(b), st);
}

Value val_mul(Value a, Value b, CwStatus *st)
{
    long long n, d;
    if (a.kind == VAL_VEC || b.kind == VAL_VEC) {
        Matrix r;
        if (a.kind == VAL_VEC && b.kind == VAL_VEC) {       /* VctA × VctB: cross product */
            if (!vec_cross(&a.m, &b.m, &r)) { matrix_error(st); return a; }
        } else if (a.kind == VAL_MAT || b.kind == VAL_MAT) {
            matrix_error(st); return a;
        } else if (a.kind == VAL_VEC) {
            if (!val_is_real(&b)) { st->err = ERR_MATH; return a; }
            mat_scale(&a.m, b.z.re, &r);
        } else {
            if (!val_is_real(&a)) { st->err = ERR_MATH; return b; }
            mat_scale(&b.m, a.z.re, &r);
        }
        return val_vector(&r);
    }
    if (a.kind == VAL_MAT || b.kind == VAL_MAT) {
        Matrix r;
        if (a.kind == VAL_MAT && b.kind == VAL_MAT) {
            if (!mat_mul(&a.m, &b.m, &r)) { matrix_error(st); return a; }
        } else if (a.kind == VAL_MAT) {
            if (!val_is_real(&b)) { st->err = ERR_MATH; return a; }
            mat_scale(&a.m, b.z.re, &r);
        } else {
            if (!val_is_real(&a)) { st->err = ERR_MATH; return b; }
            mat_scale(&b.m, a.z.re, &r);
        }
        return val_matrix(&r);
    }
    if (a.exact && b.exact && frac_mul(a.num, a.den, b.num, b.den, &n, &d))
        return val_frac(n, d);
    return from_cplx(c_mul(a.z, b.z));
}

Value val_div(Value a, Value b, CwStatus *st)
{
    int ok = 1;
    long long n, d;
    Cplx r;
    if (is_arr(&b)) { st->err = ERR_MATH; return a; }
    if (is_arr(&a)) {
        Matrix m;
        Value out;
        if (!val_is_real(&b) || b.z.re == 0.0) { st->err = ERR_MATH; return a; }
        mat_scale(&a.m, 1.0 / b.z.re, &m);
        out = val_matrix(&m);
        out.kind = a.kind;
        return out;
    }
    if (b.z.re == 0.0 && b.z.im == 0.0) { st->err = ERR_MATH; return a; }
    if (a.exact && b.exact && frac_mul(a.num, a.den, b.den, b.num, &n, &d))
        return val_frac(n, d);
    r = c_div(a.z, b.z, &ok);
    if (!ok) { st->err = ERR_MATH; return a; }
    return from_cplx(r);
}

Value val_pow(Value a, Value b, CwStatus *st)
{
    int ok = 1;
    Cplx r;

    if (is_arr(&b) || a.kind == VAL_VEC) { st->err = ERR_MATH; return a; }
    if (a.kind == VAL_MAT) {
        /* matrix powers: only whole numbers, square matrices */
        Matrix acc, base = a.m;
        long k;
        if (!val_is_real(&b) || b.z.re != floor(b.z.re) || a.m.rows != a.m.cols) {
            st->err = ERR_DIMENSION; return a;
        }
        k = (long)b.z.re;
        if (k < 0) {
            if (!mat_inverse(&a.m, &base)) { st->err = ERR_MATH; return a; }
            k = -k;
        }
        if (k > 255) { st->err = ERR_MATH; return a; }
        mat_identity(a.m.rows, &acc);
        while (k-- > 0) {
            Matrix t;
            mat_mul(&acc, &base, &t);
            acc = t;
        }
        return val_matrix(&acc);
    }

    /* exact fraction to a whole-number power: (2/3)^3 = 8/27 */
    if (a.exact && b.exact && b.den == 1 && llabs(b.num) <= 62) {
        long long n = 1, d = 1, k = llabs(b.num), i;
        int fits = 1;
        for (i = 0; i < k && fits; i++) {
            if (__builtin_mul_overflow(n, a.num, &n)) fits = 0;
            if (__builtin_mul_overflow(d, a.den, &d)) fits = 0;
        }
        if (fits) {
            if (b.num < 0) {
                if (n == 0) { st->err = ERR_MATH; return a; }
                return val_frac(d, n);
            }
            return val_frac(n, d);
        }
    }

    /* real number to a fractional power: odd roots of negatives stay real,
     * so (-8)^(1/3) = -2 like on the real calculator */
    if (val_is_real(&a) && val_is_real(&b)) {
        double x = a.z.re, y = b.z.re;
        if (x < 0 && y != floor(y)) {
            if (b.exact && (b.den % 2) == 1) {
                double m = pow(-x, y);
                return val_real((b.num % 2) ? -m : m);
            }
            /* otherwise the answer is complex: handled below */
        } else {
            double p;
            if (x == 0.0 && y < 0) { st->err = ERR_MATH; return a; }
            p = pow(x, y);
            if (!isfinite(p)) { st->err = ERR_MATH; return a; }
            /* clean tiny rounding, e.g. 8^(1/3) = 2 */
            if (fabs(p - round(p)) < 1e-12 * fmax(1.0, fabs(p))) p = round(p);
            return val_real(p);
        }
    }
    r = c_pow(a.z, b.z, &ok);
    if (!ok || !isfinite(r.re) || !isfinite(r.im)) { st->err = ERR_MATH; return a; }
    return from_cplx(r);
}

/* ================================================================ formatting */

static const char *SUPER[] = { "⁰", "¹", "²", "³", "⁴", "⁵", "⁶", "⁷", "⁸", "⁹" };

/* "×10⁻⁵" style exponent */
static void append_exponent(char *out, size_t n, int e)
{
    char digits[16];
    int i;
    strncat(out, "×10", n - strlen(out) - 1);
    if (e < 0) { strncat(out, "⁻", n - strlen(out) - 1); e = -e; }
    snprintf(digits, sizeof digits, "%d", e);
    for (i = 0; digits[i]; i++)
        strncat(out, SUPER[digits[i] - '0'], n - strlen(out) - 1);
}

/* remove trailing zeros after the decimal point: 2.500 -> 2.5, 3.0 -> 3 */
static void trim_zeros(char *s)
{
    char *dot = strchr(s, '.');
    char *end;
    if (!dot) return;
    end = s + strlen(s) - 1;
    while (end > dot && *end == '0') *end-- = '\0';
    if (end == dot) *end = '\0';
}

/* mantissa and exponent for scientific notation with `sig` significant digits */
static void sci_parts(double x, int sig, double *mant, int *ex)
{
    char buf[64];
    char *e;
    snprintf(buf, sizeof buf, "%.*e", sig - 1, x);
    e = strchr(buf, 'e');
    *ex = atoi(e + 1);
    *e = '\0';
    *mant = atof(buf);
}

static void fmt_sci(double x, int sig, int keep_zeros, char *out, size_t n)
{
    double m;
    int e;
    sci_parts(x, sig, &m, &e);
    snprintf(out, n, "%.*f", sig - 1, m);
    if (!keep_zeros) trim_zeros(out);
    append_exponent(out, n, e);
}

void fmt_real(double x, char *out, size_t n)
{
    double ax;
    if (x == 0.0 || fabs(x) < 1e-99) { snprintf(out, n, "0"); return; }
    if (!isfinite(x)) { snprintf(out, n, "Math ERROR"); return; }
    ax = fabs(x);

    if (cw_settings.numfmt == FMT_SCI) {
        int sig = cw_settings.digits <= 0 ? 10 : cw_settings.digits;
        fmt_sci(x, sig, 1, out, n);
        return;
    }
    if (cw_settings.numfmt == FMT_FIX) {
        if (ax >= 1e10) { fmt_sci(x, 10, 0, out, n); return; }
        snprintf(out, n, "%.*f", cw_settings.digits, x);
        return;
    }
    /* Norm 1: scientific notation for |x| < 0.01 or |x| >= 10^10
     * Norm 2: scientific notation for |x| < 10^-9 or |x| >= 10^10 */
    if (ax >= 1e10 || ax < (cw_settings.numfmt == FMT_NORM2 ? 1e-9 : 1e-2)) { fmt_sci(x, 10, 0, out, n); return; }
    {
        /* 10 significant digits in total */
        int int_digits = (int)floor(log10(ax)) + 1;   /* 0.0159 -> -1 */
        int decimals = 10 - int_digits;
        if (decimals < 0) decimals = 0;
        snprintf(out, n, "%.*f", decimals, x);
        trim_zeros(out);
        if (strcmp(out, "-0") == 0) snprintf(out, n, "0");
    }
}

static void fmt_eng(double x, char *out, size_t n)
{
    double m;
    int e, shift;
    if (x == 0.0) { snprintf(out, n, "0"); return; }
    sci_parts(x, 10, &m, &e);
    shift = ((e % 3) + 3) % 3;
    e -= shift;
    m *= pow(10, shift);
    snprintf(out, n, "%.*f", 9 - shift, m);
    trim_zeros(out);
    if (cw_settings.eng_symbol && e >= -15 && e <= 18) {
        /* engineering symbols: f p n μ m (none) k M G T P E */
        static const char *SYM[] = { "f", "p", "n", "μ", "m", "", "k", "M", "G", "T", "P", "E" };
        strncat(out, SYM[(e + 15) / 3], n - strlen(out) - 1);
        return;
    }
    append_exponent(out, n, e);
}

/* Turn a decimal into a fraction with continued fractions.
 * 0.375 -> 3/8. Returns 0 if no short fraction matches. */
int to_fraction(double x, long long *num, long long *den)
{
    double v = fabs(x), rest = v;
    long long p0 = 0, q0 = 1, p1 = 1, q1 = 0;
    int i;
    if (!isfinite(x) || v >= 1e10) return 0;
    for (i = 0; i < 40; i++) {
        double a = floor(rest);
        long long p2, q2;
        if (a > 1e12) break;
        p2 = (long long)a * p1 + p0;
        q2 = (long long)a * q1 + q0;
        if (q2 > 1000000000LL) break;
        p0 = p1; q0 = q1; p1 = p2; q1 = q2;
        if (fabs((double)p1 / (double)q1 - v) <= 1e-12 * v) {
            char t[48];
            /* like the real calculator: the fraction must fit in 10 digits */
            snprintf(t, sizeof t, "%lld%lld", p1, q1);
            if (strlen(t) > 10) return 0;
            *num = x < 0 ? -p1 : p1;
            *den = q1;
            return 1;
        }
        if (rest - a < 1e-15) break;
        rest = 1.0 / (rest - a);
    }
    return 0;
}

static void fmt_fraction(long long num, long long den, int mixed, char *out, size_t n)
{
    char digits[48];
    /* like the real calculator: numbers that don't fit in 10 digits are
     * shown as decimals (1.219326311×10¹⁷), and so are fractions whose
     * numerator and denominator together need more than 10 digits */
    snprintf(digits, sizeof digits, "%lld%lld", llabs(num), den == 1 ? 0LL : den);
    if ((den == 1 && llabs(num) >= 10000000000LL) || (den != 1 && strlen(digits) > 10)) {
        fmt_real((double)num / (double)den, out, n);
        return;
    }
    if (den == 1) { snprintf(out, n, "%lld", num); return; }
    if (mixed && llabs(num) > den) {
        long long whole = num / den, rest = llabs(num % den);
        snprintf(out, n, "%lld %lld/%lld", whole, rest, den);
        return;
    }
    snprintf(out, n, "%lld/%lld", num, den);
}

/* A decimal result that is really a simple fraction, e.g. sin 30° = 0.5 */
static int recover_fraction(double x, long long *num, long long *den)
{
    if (!to_fraction(x, num, den)) return 0;
    return *den <= 10000;
}

static void fmt_part(double x, int standard, char *out, size_t n)
{
    long long p, q;
    if (standard && (cw_settings.numfmt == FMT_NORM || cw_settings.numfmt == FMT_NORM2) && recover_fraction(x, &p, &q) && q != 1) {
        fmt_fraction(p, q, 0, out, n);
        return;
    }
    fmt_real(x, out, n);
}

static void fmt_complex(Cplx z, int polar, char *out, size_t n)
{
    char a[CW_TEXT], b[CW_TEXT];
    if (polar) {
        double r = c_abs(z), t = c_arg(z);
        if (cw_settings.angle == ANG_DEG) t = t * 180.0 / M_PI;
        else if (cw_settings.angle == ANG_GRA) t = t * 200.0 / M_PI;
        fmt_part(r, 0, a, sizeof a);
        fmt_part(t, 1, b, sizeof b);
        snprintf(out, n, "%s∠%s", a, b);
        return;
    }
    if (z.im == 0.0) { fmt_part(z.re, 1, out, n); return; }
    fmt_part(fabs(z.im), 1, b, sizeof b);
    if (strcmp(b, "1") == 0) b[0] = '\0';
    if (z.re == 0.0) {
        snprintf(out, n, "%s%si", z.im < 0 ? "-" : "", b);
        return;
    }
    fmt_part(z.re, 1, a, sizeof a);
    snprintf(out, n, "%s%s%si", a, z.im < 0 ? "-" : "+", b);
}

static int fmt_matrix(const Matrix *m, char *out, size_t n)
{
    int r, c;
    char cell[CW_TEXT];
    out[0] = '\0';
    strncat(out, "[", n - 1);
    for (r = 0; r < m->rows; r++) {
        strncat(out, r ? ",[" : "[", n - strlen(out) - 1);
        for (c = 0; c < m->cols; c++) {
            fmt_part(m->a[r][c], 1, cell, sizeof cell);
            if (c) strncat(out, ",", n - strlen(out) - 1);
            strncat(out, cell, n - strlen(out) - 1);
        }
        strncat(out, "]", n - strlen(out) - 1);
    }
    strncat(out, "]", n - strlen(out) - 1);
    return 1;
}

int fmt_value(const Value *v, OutFormat f, char *out, size_t n, CwStatus *st)
{
    long long p, q;
    double x = v->z.re;

    if (is_arr(v)) return fmt_matrix(&v->m, out, n);

    if (v->z.im != 0.0 || f == OUT_RECT || f == OUT_POLAR) {
        int polar = (f == OUT_POLAR) || (f != OUT_RECT && cw_settings.polar);
        fmt_complex(v->z, polar, out, n);
        return 1;
    }

    switch (f) {
    case OUT_STANDARD:
        if (v->exact) {
            fmt_fraction(v->num, v->den, cw_settings.mixed, out, n);
        } else if ((cw_settings.numfmt == FMT_NORM || cw_settings.numfmt == FMT_NORM2) && recover_fraction(x, &p, &q)) {
            fmt_fraction(p, q, cw_settings.mixed, out, n);
        } else {
            fmt_real(x, out, n);
        }
        return 1;

    case OUT_DECIMAL:
        fmt_real(x, out, n);
        return 1;

    case OUT_IMPROPER:
    case OUT_MIXED:
        if (v->exact) { p = v->num; q = v->den; }
        else if (!to_fraction(x, &p, &q)) { fmt_real(x, out, n); return 1; }
        fmt_fraction(p, q, f == OUT_MIXED, out, n);
        return 1;

    case OUT_ENG:
        fmt_eng(x, out, n);
        return 1;

    case OUT_PRIME: {
        long long primes[32];
        int powers[32], k, i;
        char part[32];
        if (x != floor(x) || x < 2 || x > 9999999999.0) { st->err = ERR_MATH; return 0; }
        k = num_prime_factors((long long)x, primes, powers, 32);
        out[0] = '\0';
        for (i = 0; i < k; i++) {
            snprintf(part, sizeof part, "%s%lld", i ? "×" : "", primes[i]);
            strncat(out, part, n - strlen(out) - 1);
            if (powers[i] > 1) {
                char e[16];
                int j;
                snprintf(e, sizeof e, "%d", powers[i]);
                for (j = 0; e[j]; j++) strncat(out, SUPER[e[j] - '0'], n - strlen(out) - 1);
            }
        }
        return 1;
    }

    case OUT_DMS: {
        double ax = fabs(x), deg = floor(ax), rest = (ax - deg) * 60.0;
        double min = floor(rest), sec = (rest - min) * 60.0;
        char s[32];
        if (ax >= 1e10) { st->err = ERR_MATH; return 0; }
        sec = round(sec * 100.0) / 100.0;
        if (sec >= 60.0) { sec -= 60.0; min += 1; }
        if (min >= 60.0) { min -= 60.0; deg += 1; }
        snprintf(s, sizeof s, "%.2f", sec);
        trim_zeros(s);
        snprintf(out, n, "%s%.0f°%.0f'%s\"", x < 0 ? "-" : "", deg, min, s);
        return 1;
    }

    default:
        fmt_real(x, out, n);
        return 1;
    }
}
