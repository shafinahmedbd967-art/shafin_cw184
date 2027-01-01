/*
 * equation.c - the Equation app.
 *
 *  - Simultaneous linear equations with 2 to 10 unknowns (the real one: 4):
 *    Gaussian elimination with partial pivoting.
 *  - Polynomial equations of degree 2 to 6 (the real one: 4):
 *    the quadratic formula, and the Durand–Kerner method for degree 3 and up
 *    (finds all roots at once, including complex ones).
 */
#include "cw.h"
#include <math.h>
#include <string.h>

static double clean(double v)
{
    if (fabs(v) < 1e-12) return 0.0;
    if (fabs(v - round(v)) < 1e-10 * fmax(1.0, fabs(v))) return round(v);
    return v;
}

/* ================================================================ linear systems
 *
 * aug is the augmented matrix [A | b], n rows and n+1 columns:
 *    2x + 3y = 8        ->   | 2  3 | 8 |
 *    x  - y  = -1             | 1 -1 |-1 |
 */
EqResult eq_linear(int n, double aug[][CW_MAT_MAX + 1], double x[])
{
    double m[CW_MAT_MAX][CW_MAT_MAX + 1];
    int row, col, i, j, rank = 0, pivot_col[CW_MAT_MAX];
    double scale = 0;

    memcpy(m, aug, sizeof m);
    for (i = 0; i < n; i++)
        for (j = 0; j <= n; j++) scale = fmax(scale, fabs(m[i][j]));
    if (scale == 0) return EQ_INFINITE;

    /* forward elimination: make zeros below each pivot */
    for (col = 0, row = 0; col < n && row < n; col++) {
        int best = row;
        for (i = row + 1; i < n; i++)                 /* partial pivoting:   */
            if (fabs(m[i][col]) > fabs(m[best][col]))  /* biggest value first */
                best = i;
        if (fabs(m[best][col]) <= 1e-12 * scale) continue;   /* no pivot here */
        if (best != row)
            for (j = 0; j <= n; j++) { double t = m[row][j]; m[row][j] = m[best][j]; m[best][j] = t; }
        for (i = row + 1; i < n; i++) {
            double k = m[i][col] / m[row][col];
            for (j = col; j <= n; j++) m[i][j] -= k * m[row][j];
        }
        pivot_col[row] = col;
        row++;
    }
    rank = row;

    if (rank < n) {
        /* a row 0 = c with c ≠ 0 means there is no solution */
        for (i = rank; i < n; i++)
            if (fabs(m[i][n]) > 1e-9 * scale) return EQ_NONE;
        return EQ_INFINITE;
    }

    /* back substitution, from the last unknown up */
    for (i = n - 1; i >= 0; i--) {
        double s = m[i][n];
        for (j = i + 1; j < n; j++) s -= m[i][j] * x[j];
        x[i] = clean(s / m[i][pivot_col[i]]);
    }
    return EQ_UNIQUE;
}

/* ================================================================ polynomials */

static Cplx poly_at(int degree, const double c[], Cplx z)
{
    /* Horner's rule: ((a·z + b)·z + c)·z + d */
    Cplx r = { c[0], 0 };
    int i;
    for (i = 1; i <= degree; i++) {
        Cplx t = { c[i], 0 };
        r = c_add(c_mul(r, z), t);
    }
    return r;
}

/* real roots first, largest first; then complex pairs */
static void sort_roots(Cplx r[], int n)
{
    int i, j;
    for (i = 1; i < n; i++) {
        Cplx key = r[i];
        for (j = i - 1; j >= 0; j--) {
            int kr = key.im == 0, jr = r[j].im == 0;
            int before = (kr && !jr) || (kr == jr && (key.re > r[j].re ||
                         (key.re == r[j].re && key.im > r[j].im)));
            if (!before) break;
            r[j + 1] = r[j];
        }
        r[j + 1] = key;
    }
}

static int quadratic(double a, double b, double c, Cplx roots[])
{
    double d = b * b - 4 * a * c;
    if (fabs(d) < 1e-14 * fmax(b * b, fabs(4 * a * c))) d = 0;
    if (d >= 0) {
        /* stable form: avoids losing digits when b² is much bigger than 4ac */
        double q = -0.5 * (b + (b >= 0 ? 1 : -1) * sqrt(d));
        double x1 = q / a, x2 = (q != 0) ? c / q : 0.0;
        if (x2 > x1) { double t = x1; x1 = x2; x2 = t; }
        if (a < 0) { double t = x1; x1 = x2; x2 = t; }
        roots[0].re = clean(x1); roots[0].im = 0;
        roots[1].re = clean(x2); roots[1].im = 0;
        return 2;
    }
    roots[0].re = clean(-b / (2 * a)); roots[0].im = clean(sqrt(-d) / (2 * fabs(a)));
    roots[1].re = roots[0].re;         roots[1].im = -roots[0].im;
    return 2;
}

/* Durand–Kerner: start with n different complex guesses and improve them all
 * together with  z_k ← z_k − p(z_k) / Π (z_k − z_j). */
static int durand_kerner(int degree, const double c[], Cplx roots[])
{
    double monic[CW_POLY_MAX + 1];
    Cplx z[CW_POLY_MAX], seed = { 0.4, 0.9 };
    int i, j, it;

    for (i = 0; i <= degree; i++) monic[i] = c[i] / c[0];
    z[0].re = 1; z[0].im = 0;
    for (i = 0; i < degree; i++) z[i] = i ? c_mul(z[i - 1], seed) : seed;

    for (it = 0; it < 2000; it++) {
        double change = 0;
        for (i = 0; i < degree; i++) {
            Cplx num = poly_at(degree, monic, z[i]), den = { 1, 0 }, step;
            int ok = 1;
            for (j = 0; j < degree; j++)
                if (j != i) den = c_mul(den, c_sub(z[i], z[j]));
            step = c_div(num, den, &ok);
            if (!ok) { z[i].re += 1e-6; continue; }
            z[i] = c_sub(z[i], step);
            change = fmax(change, c_abs(step));
        }
        if (change < 1e-15) break;
    }
    /* polish each root with a few Newton steps on the original polynomial */
    for (i = 0; i < degree; i++) {
        for (it = 0; it < 5; it++) {
            Cplx p = poly_at(degree, monic, z[i]), d = { 0, 0 }, one = { 1, 0 };
            int k, ok = 1;
            double dc[CW_POLY_MAX + 1];
            for (k = 0; k < degree; k++) dc[k] = monic[k] * (degree - k);
            d = poly_at(degree - 1, dc, z[i]);
            (void)one;
            if (c_abs(d) == 0) break;
            z[i] = c_sub(z[i], c_div(p, d, &ok));
        }
        if (fabs(z[i].im) < 1e-9 * fmax(1.0, c_abs(z[i]))) z[i].im = 0;
        z[i].re = clean(z[i].re);
        z[i].im = clean(z[i].im);
        roots[i] = z[i];
    }
    return degree;
}

/* coef[] is highest power first: a·x³ + b·x² + c·x + d -> {a, b, c, d} */
int eq_poly(int degree, const double coef[], Cplx roots[])
{
    int n;
    if (degree < 1 || degree > CW_POLY_MAX || coef[0] == 0) return -1;
    if (degree == 1) { roots[0].re = clean(-coef[1] / coef[0]); roots[0].im = 0; return 1; }
    if (degree == 2) n = quadratic(coef[0], coef[1], coef[2], roots);
    else             n = durand_kerner(degree, coef, roots);
    if (degree > 2) sort_roots(roots, n);
    return n;
}

/* Turning points the real calculator also shows:
 *   degree 2: the vertex (minimum when a > 0, maximum when a < 0)
 *   degree 3: the local maximum and minimum, if there are any
 * kinds[i] is 1 for a maximum, -1 for a minimum. */
int eq_poly_extrema(int degree, const double c[], double xs[], double ys[], int kinds[])
{
    Cplx z;
    if (degree == 2) {
        xs[0] = clean(-c[1] / (2 * c[0]));
        z.re = xs[0]; z.im = 0;
        ys[0] = clean(poly_at(2, c, z).re);
        kinds[0] = c[0] > 0 ? -1 : 1;
        return 1;
    }
    if (degree == 3) {
        /* f'(x) = 3a·x² + 2b·x + c */
        double a = 3 * c[0], b = 2 * c[1], cc = c[2];
        double d = b * b - 4 * a * cc;
        int i;
        if (d <= 0) return 0;
        xs[0] = (-b - sqrt(d)) / (2 * a);
        xs[1] = (-b + sqrt(d)) / (2 * a);
        for (i = 0; i < 2; i++) {
            double second = 6 * c[0] * xs[i] + 2 * c[1];
            z.re = xs[i]; z.im = 0;
            ys[i] = clean(poly_at(3, c, z).re);
            xs[i] = clean(xs[i]);
            kinds[i] = second < 0 ? 1 : -1;
        }
        if (kinds[0] == -1) {        /* list the maximum first */
            double t = xs[0]; xs[0] = xs[1]; xs[1] = t;
            t = ys[0]; ys[0] = ys[1]; ys[1] = t;
            kinds[0] = 1; kinds[1] = -1;
        }
        return 2;
    }
    return 0;
}
