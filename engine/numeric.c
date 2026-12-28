/*
 * numeric.c - the numerical algorithms behind ∫, d/dx, Σ and SOLVE,
 * plus whole-number helpers (gcd, lcm, n!, nPr, nCr, prime factors).
 */
#include "internal.h"
#include <math.h>
#include <string.h>
#include <stdio.h>

/* ================================================================ whole numbers */

/* Euclid's algorithm: gcd(a, b) = gcd(b, a mod b) */
long long num_gcd(long long a, long long b)
{
    while (b != 0) {
        long long t = a % b;
        a = b;
        b = t;
    }
    return a < 0 ? -a : a;
}

long long num_lcm(long long a, long long b, int *ok)
{
    long long g, r;
    if (a == 0 || b == 0) return 0;
    g = num_gcd(a, b);
    if (__builtin_mul_overflow(a / g, b, &r)) { *ok = 0; return 0; }
    return r;
}

double num_factorial(double n, int *ok)
{
    double r = 1;
    int i;
    if (n < 0 || n > 69 || n != floor(n)) { *ok = 0; return 0; }   /* 70! > 10^100 */
    for (i = 2; i <= (int)n; i++) r *= i;
    return r;
}

/* nPr = n! / (n-r)!  computed as n·(n-1)···(n-r+1) */
double num_npr(double n, double r, int *ok)
{
    double res = 1;
    long long i;
    if (n < 0 || r < 0 || r > n || n >= 1e10) { *ok = 0; return 0; }
    for (i = 0; i < (long long)r; i++) {
        res *= (n - i);
        if (res >= 1e100) { *ok = 0; return 0; }
    }
    return res;
}

/* nCr = nPr / r!  computed step by step so it stays a whole number */
double num_ncr(double n, double r, int *ok)
{
    double res = 1;
    long long i, k;
    if (n < 0 || r < 0 || r > n || n >= 1e10) { *ok = 0; return 0; }
    k = (long long)(r < n - r ? r : n - r);
    for (i = 1; i <= k; i++) {
        res = res * (n - k + i) / i;
        if (res >= 1e100) { *ok = 0; return 0; }
    }
    return round(res);
}

/* Trial division by 2, 3 and then numbers of the form 6k ± 1.
 * Fills primes[] and powers[]; 360 -> 2³ × 3² × 5 */
int num_prime_factors(long long n, long long primes[], int powers[], int max)
{
    int count = 0;
    long long p;
    for (p = 2; p <= 3 && count < max; p++) {
        if (n % p == 0) {
            primes[count] = p; powers[count] = 0;
            while (n % p == 0) { n /= p; powers[count]++; }
            count++;
        }
    }
    for (p = 5; p * p <= n && count < max; p += 6) {
        long long q;
        for (q = p; q <= p + 2; q += 2) {
            if (n % q == 0) {
                primes[count] = q; powers[count] = 0;
                while (n % q == 0) { n /= q; powers[count]++; }
                count++;
            }
        }
    }
    if (n > 1 && count < max) { primes[count] = n; powers[count] = 1; count++; }
    return count;
}

/* ================================================================ f(x) */

static long evaluations;

static double f_at(const char *body, double x, CwStatus *st)
{
    Value v;
    if (++evaluations > 400000) { st->err = ERR_TIME; return 0; }
    v = eval_with_var(body, VAR_X, x, st);
    if (st->err == ERR_NONE && (v.kind != VAL_NUM || v.z.im != 0.0)) st->err = ERR_MATH;
    return v.z.re;
}

/* ================================================================ ∫ integration
 *
 * Adaptive Gauss–Kronrod (7 + 15 points). The interval is split in two,
 * recursively, until the 7-point and 15-point answers agree. The end points
 * are never evaluated, so ∫(1/√x, 0, 1) works too.
 */
static const double XGK[8] = {
    0.991455371120812639206854697526329, 0.949107912342758524526189684047851,
    0.864864423359769072789712788640926, 0.741531185599394439863864773280788,
    0.586087235467691130294144845693013, 0.405845151377397166906606412076961,
    0.207784955007898467600689403773245, 0.0 };
static const double WGK[8] = {
    0.022935322010529224963732008058970, 0.063092092629978553290700663189204,
    0.104790010322250183839876322541518, 0.140653259715525918745189590510238,
    0.169004726639267902826583426598550, 0.190350578064785409913256402421014,
    0.204432940075298892414161999234649, 0.209482141084727828012999174891714 };
static const double WG[4] = {
    0.129484966168869693270611432679082, 0.279705391489276667901467771423780,
    0.381830050505118944950369775488975, 0.417959183673469387755102040816327 };

static double gk15(const char *body, double a, double b, double *err, CwStatus *st)
{
    double c = (a + b) / 2, h = (b - a) / 2;
    double fc = f_at(body, c, st);
    double kron = fc * WGK[7], gauss = fc * WG[3];
    int j;
    for (j = 0; j < 7 && st->err == ERR_NONE; j++) {
        double dx = h * XGK[j];
        double f1 = f_at(body, c - dx, st), f2 = f_at(body, c + dx, st);
        kron += WGK[j] * (f1 + f2);
        if (j % 2 == 1) gauss += WG[j / 2] * (f1 + f2);
    }
    *err = fabs((kron - gauss) * h);
    return kron * h;
}

static double adapt(const char *body, double a, double b, double tol, int depth, CwStatus *st)
{
    double err, whole = gk15(body, a, b, &err, st);
    double m;
    if (st->err != ERR_NONE) return 0;
    if (err <= tol || depth >= 30 || fabs(b - a) < 1e-12) return whole;
    m = (a + b) / 2;
    return adapt(body, a, m, tol / 2, depth + 1, st) + adapt(body, m, b, tol / 2, depth + 1, st);
}

/* Tanh-sinh (double exponential) quadrature. The points crowd towards the
 * ends of the interval, which handles functions like 1/√x that blow up at
 * an end point. Returns 0 if it does not settle; then Gauss–Kronrod is used. */
static int tanh_sinh(const char *body, double a, double b, double *result, CwStatus *st)
{
    const double HALF_PI = M_PI / 2;
    double c = (a + b) / 2, r = (b - a) / 2, h = 1.0, sum, prev = 0, est = 0;
    int level, k;

    sum = HALF_PI * f_at(body, c, st);           /* the middle point, t = 0 */
    for (level = 0; level <= 9 && st->err == ERR_NONE; level++) {
        /* level 0 adds t = ±1, ±2, ...; later levels add the points halfway */
        int step = level == 0 ? 1 : 2, first = 1;
        for (k = first; st->err == ERR_NONE; k += step) {
            double t = k * h, u = HALF_PI * sinh(t), ch = cosh(u);
            double w = HALF_PI * cosh(t) / (ch * ch);
            double gap = r * 2.0 / (exp(2 * u) + 1.0);   /* distance to the end point */
            double fl, fr;
            if (t > 4.0 || w < 1e-300 || gap == 0.0) break;
            fl = f_at(body, a + gap, st);
            fr = f_at(body, b - gap, st);
            if (!isfinite(fl) || !isfinite(fr)) return 0;
            sum += w * (fl + fr);
        }
        est = h * r * sum;
        if (level > 3 && fabs(est - prev) <= 1e-12 * fmax(1.0, fabs(est))) { *result = est; return 1; }
        prev = est;
        h /= 2;
    }
    return 0;
}

double num_integrate(const char *body, double a, double b, CwStatus *st)
{
    double r;
    CwStatus ts = { ERR_NONE, -1 };
    evaluations = 0;
    if (a == b) return 0;
    if (a > b) return -num_integrate(body, b, a, st);
    if (tanh_sinh(body, a, b, &r, &ts) && ts.err == ERR_NONE) {
        if (fabs(r - round(r)) < 1e-10 * fmax(1.0, fabs(r))) r = round(r);
        return r;
    }
    if (ts.err == ERR_SYNTAX || ts.err == ERR_ARGUMENT) { *st = ts; return 0; }
    evaluations = 0;
    r = adapt(body, a, b, 1e-11 * fmax(1.0, fabs(b - a)), 0, st);
    if (fabs(r - round(r)) < 1e-10 * fmax(1.0, fabs(r))) r = round(r);
    return r;
}

/* ================================================================ d/dx
 *
 * Five-point central difference:
 *   f'(a) ≈ ( -f(a+2h) + 8f(a+h) - 8f(a-h) + f(a-2h) ) / 12h
 */
double num_derivative(const char *body, double at, CwStatus *st)
{
    double h = 1e-3 * fmax(1.0, fabs(at)), r;
    double f1, f2, f3, f4;
    evaluations = 0;
    f1 = f_at(body, at + 2 * h, st);
    f2 = f_at(body, at + h, st);
    f3 = f_at(body, at - h, st);
    f4 = f_at(body, at - 2 * h, st);
    if (st->err != ERR_NONE) return 0;
    r = (-f1 + 8 * f2 - 8 * f3 + f4) / (12 * h);
    /* this accuracy is about 10 digits: clean the noise after that */
    {
        char buf[40];
        snprintf(buf, sizeof buf, "%.9e", r);
        sscanf(buf, "%lf", &r);
    }
    return r;
}

/* ================================================================ Σ sum */
Value num_sum(const char *body, double a, double b, CwStatus *st)
{
    Value total = val_real(0);
    double k;
    if (b < a) { st->err = ERR_MATH; return total; }
    if (b - a > 1000000) { st->err = ERR_TIME; return total; }
    for (k = a; k <= b && st->err == ERR_NONE; k++) {
        /* added with exact fractions: Σ(1/x, 1, 3) = 11/6 */
        Value term = eval_with_var(body, VAR_X, k, st);
        if (st->err == ERR_NONE) total = val_add(total, term, st);
    }
    return total;
}

/* ================================================================ SOLVE
 *
 * Newton's method from the starting value: x ← x − f(x)/f'(x).
 * If that does not converge, we look for a sign change near the starting
 * value and finish with bisection (slow but it always works).
 */
static double g_at(const char *body, int var, double x, CwStatus *st)
{
    Value v;
    if (++evaluations > 200000) { st->err = ERR_TIME; return 0; }
    v = eval_with_var(body, var, x, st);
    if (st->err == ERR_NONE && (v.kind != VAL_NUM || v.z.im != 0.0)) st->err = ERR_MATH;
    return v.z.re;
}

/* split "lhs = rhs" into "(lhs)-(rhs)" */
static int make_body(const char *src, char *body, size_t n)
{
    const char *eq = NULL, *s;
    int depth = 0;
    for (s = src; *s; s++) {
        if (*s == '(') depth++;
        else if (*s == ')') depth--;
        else if (*s == '=' && depth == 0) {
            if (eq) return 0;           /* two "=" signs */
            eq = s;
        }
    }
    if (!eq) { snprintf(body, n, "%s", src); return 1; }
    snprintf(body, n, "(%.*s)-(%s)", (int)(eq - src), src, eq + 1);
    return 1;
}

static int try_newton(const char *body, int var, double x, double *root, CwStatus *st)
{
    int it;
    for (it = 0; it < 100; it++) {
        CwStatus s1 = { ERR_NONE, -1 };
        double fx = g_at(body, var, x, &s1), h, d, step;
        if (s1.err == ERR_TIME) { st->err = ERR_TIME; return 0; }
        if (s1.err != ERR_NONE) return 0;
        if (fx == 0.0) { *root = x; return 1; }
        h = 1e-6 * fmax(1.0, fabs(x));
        d = (g_at(body, var, x + h, &s1) - g_at(body, var, x - h, &s1)) / (2 * h);
        if (s1.err != ERR_NONE || d == 0.0 || !isfinite(d)) return 0;
        step = fx / d;
        x -= step;
        if (!isfinite(x) || fabs(x) > 1e100) return 0;
        if (fabs(step) <= 1e-13 * fmax(1.0, fabs(x))) {
            CwStatus s2 = { ERR_NONE, -1 };
            double fr = g_at(body, var, x, &s2);
            if (s2.err == ERR_NONE && fabs(fr) < 1e-8 * fmax(1.0, fabs(x))) { *root = x; return 1; }
            return 0;
        }
    }
    return 0;
}

static int try_bisection(const char *body, int var, double guess, double *root, CwStatus *st)
{
    double width;
    /* look left and right of the guess, further and further away */
    for (width = 0.1 * fmax(1.0, fabs(guess)); width < 1e8; width *= 2) {
        double steps = 20, k;
        for (k = 0; k < steps; k++) {
            double lo = guess - width + 2 * width * k / steps;
            double hi = lo + 2 * width / steps;
            CwStatus s1 = { ERR_NONE, -1 };
            double flo = g_at(body, var, lo, &s1), fhi = g_at(body, var, hi, &s1);
            int i;
            if (st->err == ERR_TIME || evaluations > 150000) { st->err = ERR_TIME; return 0; }
            if (s1.err != ERR_NONE || flo * fhi > 0) continue;
            for (i = 0; i < 200; i++) {
                double mid = (lo + hi) / 2, fm = g_at(body, var, mid, &s1);
                if (s1.err != ERR_NONE) break;
                if (fm == 0 || (hi - lo) / 2 < 1e-14 * fmax(1.0, fabs(mid))) { *root = mid; return 1; }
                if (flo * fm < 0) { hi = mid; } else { lo = mid; flo = fm; }
            }
        }
    }
    return 0;
}

double num_solve(const char *src, int var, double guess, double *residual, CwStatus *st)
{
    char body[CW_MAX_EXPR + 8];
    double root = 0;
    CwStatus s1 = { ERR_NONE, -1 };

    st->err = ERR_NONE;
    evaluations = 0;
    if (!make_body(src, body, sizeof body)) { st->err = ERR_SYNTAX; return 0; }
    /* check the expression is valid before searching */
    g_at(body, var, guess, &s1);
    if (s1.err == ERR_SYNTAX || s1.err == ERR_ARGUMENT || s1.err == ERR_STACK) { *st = s1; return 0; }

    if (!try_newton(body, var, guess, &root, st) && !try_bisection(body, var, guess, &root, st)) {
        if (st->err == ERR_NONE) st->err = ERR_CANT_SOLVE;
        return 0;
    }
    /* tidy: 1.9999999999999 -> 2 */
    if (fabs(root - round(root)) < 1e-10 * fmax(1.0, fabs(root))) root = round(root);
    s1.err = ERR_NONE;
    *residual = g_at(body, var, root, &s1);
    if (fabs(*residual) < 1e-15) *residual = 0;
    return root;
}
