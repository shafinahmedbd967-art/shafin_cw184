/*
 * stats.c - the Statistics app.
 *
 * 1-variable: n, mean, sums, standard deviations, min, Q1, median, Q3, max.
 * 2-variable: all the sums plus 7 regression types (least squares).
 * Multi-variable: 3 to 10 variables, correlation matrix, multiple regression.
 * Quartiles need the data in order, so the values are sorted with merge sort.
 */
#include "cw.h"
#include <math.h>
#include <string.h>

/* ================================================================ merge sort
 * Sorts keys[] ascending and moves vals[] (the frequencies) with them.
 * O(n log n): split in half, sort each half, then merge the two halves. */
static double tmp_k[CW_STAT_MAX], tmp_v[CW_STAT_MAX];

static void merge(double k[], double v[], int lo, int mid, int hi)
{
    int i = lo, j = mid, t = lo;
    while (i < mid && j < hi) {
        if (k[i] <= k[j]) { tmp_k[t] = k[i]; tmp_v[t++] = v[i++]; }
        else              { tmp_k[t] = k[j]; tmp_v[t++] = v[j++]; }
    }
    while (i < mid) { tmp_k[t] = k[i]; tmp_v[t++] = v[i++]; }
    while (j < hi)  { tmp_k[t] = k[j]; tmp_v[t++] = v[j++]; }
    for (t = lo; t < hi; t++) { k[t] = tmp_k[t]; v[t] = tmp_v[t]; }
}

static void merge_sort_range(double k[], double v[], int lo, int hi)
{
    int mid;
    if (hi - lo < 2) return;
    mid = (lo + hi) / 2;
    merge_sort_range(k, v, lo, mid);
    merge_sort_range(k, v, mid, hi);
    merge(k, v, lo, mid, hi);
}

void merge_sort(double keys[], double vals[], int n)
{
    merge_sort_range(keys, vals, 0, n);
}

/* ================================================================ quartiles */

/* the k-th value (1-based) of the sorted data, counting frequencies */
static double kth(const double x[], const double f[], int n, long long k)
{
    long long seen = 0;
    int i;
    for (i = 0; i < n; i++) {
        seen += (long long)f[i];
        if (seen >= k) return x[i];
    }
    return x[n - 1];
}

/* median of `count` values starting at position `start` (1-based) */
static double median_of(const double x[], const double f[], int n, long long start, long long count)
{
    if (count % 2) return kth(x, f, n, start + count / 2);
    return (kth(x, f, n, start + count / 2 - 1) + kth(x, f, n, start + count / 2)) / 2;
}

/* ================================================================ regression */

/* weighted least squares for v = A + B·u */
static int fit_line(int n, const double u[], const double v[], const double f[],
                    double *A, double *B, double *r)
{
    double sw = 0, su = 0, sv = 0, suu = 0, svv = 0, suv = 0, Suu, Svv, Suv;
    int i;
    for (i = 0; i < n; i++) {
        sw += f[i]; su += f[i] * u[i]; sv += f[i] * v[i];
        suu += f[i] * u[i] * u[i]; svv += f[i] * v[i] * v[i]; suv += f[i] * u[i] * v[i];
    }
    Suu = suu - su * su / sw;
    Svv = svv - sv * sv / sw;
    Suv = suv - su * sv / sw;
    if (fabs(Suu) < 1e-300) return 0;
    *B = Suv / Suu;
    *A = (sv - *B * su) / sw;
    *r = (Svv > 0) ? Suv / sqrt(Suu * Svv) : 1.0;
    return 1;
}

static double tidy(double v)
{
    if (fabs(v) < 1e-13) return 0.0;
    if (fabs(v - round(v)) < 1e-10 * fmax(1.0, fabs(v))) return round(v);
    return v;
}

int stats_compute(int n, const double x[], const double y[], const double freq[],
                  int two_var, RegType reg, StatResult *out, CwStatus *st)
{
    double sx[CW_STAT_MAX], sf[CW_STAT_MAX], f[CW_STAT_MAX];
    double total = 0;
    int i;

    memset(out, 0, sizeof *out);
    st->err = ERR_NONE;
    if (n < 1 || n > CW_STAT_MAX) { st->err = ERR_MATH; return 0; }
    for (i = 0; i < n; i++) {
        f[i] = freq ? freq[i] : 1;
        if (f[i] < 0 || f[i] != floor(f[i])) { st->err = ERR_MATH; return 0; }
        total += f[i];
    }
    if (total <= 0) { st->err = ERR_MATH; return 0; }

    out->two_var = two_var;
    out->n = total;
    out->min_x = out->min_y = INFINITY;
    out->max_x = out->max_y = -INFINITY;
    for (i = 0; i < n; i++) {
        double w = f[i], xi = x[i], yi = two_var ? y[i] : 0;
        if (w == 0) continue;
        out->sum_x  += w * xi;        out->sum_x2  += w * xi * xi;
        out->sum_x3 += w * xi * xi * xi; out->sum_x4 += w * xi * xi * xi * xi;
        out->min_x = fmin(out->min_x, xi); out->max_x = fmax(out->max_x, xi);
        if (two_var) {
            out->sum_y  += w * yi;    out->sum_y2  += w * yi * yi;
            out->sum_xy += w * xi * yi; out->sum_x2y += w * xi * xi * yi;
            out->min_y = fmin(out->min_y, yi); out->max_y = fmax(out->max_y, yi);
        }
    }
    out->mean_x = out->sum_x / total;
    out->sd_pop_x = sqrt(fmax(0, out->sum_x2 / total - out->mean_x * out->mean_x));
    out->sd_samp_x = total > 1 ? out->sd_pop_x * sqrt(total / (total - 1)) : NAN;
    if (two_var) {
        out->mean_y = out->sum_y / total;
        out->sd_pop_y = sqrt(fmax(0, out->sum_y2 / total - out->mean_y * out->mean_y));
        out->sd_samp_y = total > 1 ? out->sd_pop_y * sqrt(total / (total - 1)) : NAN;
    }
    out->sd_pop_x = tidy(out->sd_pop_x);
    out->mean_x = tidy(out->mean_x);

    /* quartiles: sort a copy of x, then take medians of the halves */
    memcpy(sx, x, sizeof(double) * n);
    memcpy(sf, f, sizeof(double) * n);
    merge_sort(sx, sf, n);
    {
        long long N = (long long)total, half = N / 2;
        out->median = median_of(sx, sf, n, 1, N);
        if (N == 1) { out->q1 = out->q3 = out->median; }
        else {
            out->q1 = median_of(sx, sf, n, 1, half);
            out->q3 = median_of(sx, sf, n, N - half + 1, half);
        }
    }

    if (!two_var) return 1;

    /* ---------------------------------------------------------- regression */
    out->reg = reg;
    if (reg == REG_QUADRATIC) {
        double aug[CW_MAT_MAX][CW_MAT_MAX + 1], sol[CW_MAT_MAX];
        double N = total;
        memset(aug, 0, sizeof aug);
        /* normal equations for y = a + bx + cx² */
        aug[0][0] = N;           aug[0][1] = out->sum_x;  aug[0][2] = out->sum_x2; aug[0][3] = out->sum_y;
        aug[1][0] = out->sum_x;  aug[1][1] = out->sum_x2; aug[1][2] = out->sum_x3; aug[1][3] = out->sum_xy;
        aug[2][0] = out->sum_x2; aug[2][1] = out->sum_x3; aug[2][2] = out->sum_x4; aug[2][3] = out->sum_x2y;
        if (eq_linear(3, aug, sol) != EQ_UNIQUE) { st->err = ERR_MATH; return 0; }
        out->a = tidy(sol[0]); out->b = tidy(sol[1]); out->c = tidy(sol[2]);
        out->has_r = 0;
        return 1;
    }
    {
        double u[CW_STAT_MAX], v[CW_STAT_MAX], A, B, r;
        for (i = 0; i < n; i++) {
            double xi = x[i], yi = y[i];
            int bad = 0;
            switch (reg) {
            case REG_LINEAR:  u[i] = xi;      v[i] = yi;      break;
            case REG_LOG:     bad = xi <= 0;  u[i] = log(xi); v[i] = yi; break;
            case REG_EXP:
            case REG_AB_EXP:  bad = yi <= 0;  u[i] = xi;      v[i] = log(yi); break;
            case REG_POWER:   bad = xi <= 0 || yi <= 0; u[i] = log(xi); v[i] = log(yi); break;
            case REG_INVERSE: bad = xi == 0;  u[i] = 1 / xi;  v[i] = yi; break;
            default: break;
            }
            if (bad && f[i] > 0) { st->err = ERR_MATH; return 0; }
        }
        if (!fit_line(n, u, v, f, &A, &B, &r)) { st->err = ERR_MATH; return 0; }
        switch (reg) {
        case REG_EXP:    out->a = exp(A); out->b = B;      break;
        case REG_AB_EXP: out->a = exp(A); out->b = exp(B); break;
        case REG_POWER:  out->a = exp(A); out->b = B;      break;
        default:         out->a = A;      out->b = B;      break;
        }
        out->a = tidy(out->a);
        out->b = tidy(out->b);
        out->r = tidy(r);
        out->has_r = 1;
    }
    return 1;
}

/* ŷ: the estimated y for a given x */
double stats_estimate_y(const StatResult *s, double x, CwStatus *st)
{
    switch (s->reg) {
    case REG_LINEAR:    return s->a + s->b * x;
    case REG_QUADRATIC: return s->a + s->b * x + s->c * x * x;
    case REG_LOG:       if (x <= 0) break; return s->a + s->b * log(x);
    case REG_EXP:       return s->a * exp(s->b * x);
    case REG_AB_EXP:    return s->a * pow(s->b, x);
    case REG_POWER:     if (x <= 0) break; return s->a * pow(x, s->b);
    case REG_INVERSE:   if (x == 0) break; return s->a + s->b / x;
    }
    st->err = ERR_MATH;
    return 0;
}

/* x̂: the estimated x for a given y (quadratic has two answers) */
int stats_estimate_x(const StatResult *s, double y, double out[2], CwStatus *st)
{
    double t;
    switch (s->reg) {
    case REG_LINEAR:
        if (s->b == 0) break;
        out[0] = (y - s->a) / s->b; return 1;
    case REG_QUADRATIC: {
        double d;
        if (s->c == 0) {
            if (s->b == 0) break;
            out[0] = (y - s->a) / s->b; return 1;
        }
        d = s->b * s->b - 4 * s->c * (s->a - y);
        if (d < 0) break;
        out[0] = (-s->b + sqrt(d)) / (2 * s->c);
        out[1] = (-s->b - sqrt(d)) / (2 * s->c);
        return 2;
    }
    case REG_LOG:
        if (s->b == 0) break;
        out[0] = exp((y - s->a) / s->b); return 1;
    case REG_EXP:
        t = y / s->a;
        if (t <= 0 || s->b == 0) break;
        out[0] = log(t) / s->b; return 1;
    case REG_AB_EXP:
        t = y / s->a;
        if (t <= 0 || s->b <= 0 || s->b == 1) break;
        out[0] = log(t) / log(s->b); return 1;
    case REG_POWER:
        t = y / s->a;
        if (t <= 0 || s->b == 0) break;
        out[0] = pow(t, 1 / s->b); return 1;
    case REG_INVERSE:
        if (y == s->a) break;
        out[0] = s->b / (y - s->a); return 1;
    }
    st->err = ERR_MATH;
    return 0;
}

/* ================================================================ multi-variable
 * 3 to 10 variables measured together (the real calculator stops at 2).
 *   - each variable: n, mean, sum, σ, s, min, max
 *   - the correlation matrix: r between every pair of variables
 *   - multiple linear regression of the last variable on the others:
 *         y = a + b₁x₁ + b₂x₂ + ... ,   found by least squares.
 *     The best a, b₁, b₂ ... solve the "normal equations"  (XᵀX)·β = Xᵀy,
 *     a k × k linear system that equation.c already knows how to solve. */
int stats_multi(int n, int k, const double data[], MultiStat *out, CwStatus *st)
{
    int i, j, r, c;
    double aug[CW_MAT_MAX][CW_MAT_MAX + 1], beta[CW_MAT_MAX];
    memset(out, 0, sizeof *out);
    if (k < 2 || k > MV_MAX) { st->err = ERR_ARGUMENT; return 0; }
    if (n < 2 || n > MV_ROWS) { st->err = n > MV_ROWS ? ERR_RANGE : ERR_MATH; return 0; }
    out->k = k;
    out->n = n;
#define D(row, col) data[(row) * k + (col)]

    for (j = 0; j < k; j++) {
        double s = 0, s2 = 0, lo = D(0, j), hi = D(0, j), m;
        for (i = 0; i < n; i++) {
            double v = D(i, j);
            s += v;
            if (v < lo) lo = v;
            if (v > hi) hi = v;
        }
        m = s / n;
        for (i = 0; i < n; i++) s2 += (D(i, j) - m) * (D(i, j) - m);   /* two-pass: accurate */
        out->sum[j] = s;
        out->mean[j] = m;
        out->sd_pop[j] = sqrt(s2 / n);
        out->sd_samp[j] = sqrt(s2 / (n - 1));
        out->min[j] = lo;
        out->max[j] = hi;
    }

    /* r(a,b) = Σ(a-ā)(b-b̄) / √(Σ(a-ā)² Σ(b-b̄)²) */
    for (r = 0; r < k; r++)
        for (c = 0; c < k; c++) {
            double sab = 0, saa = 0, sbb = 0;
            for (i = 0; i < n; i++) {
                double a = D(i, r) - out->mean[r], b = D(i, c) - out->mean[c];
                sab += a * b; saa += a * a; sbb += b * b;
            }
            out->corr[r][c] = (saa > 0 && sbb > 0) ? sab / sqrt(saa * sbb) : NAN;
            if (r == c && saa > 0) out->corr[r][c] = 1;
        }

    /* normal equations with X = [1, x₁, ..., x_{k-1}] and y = the last column */
    for (r = 0; r < k; r++) {
        for (c = 0; c <= k; c++) {
            double s = 0;
            for (i = 0; i < n; i++) {
                double xr = r == 0 ? 1 : D(i, r - 1);
                double xc = c == k ? D(i, k - 1) : (c == 0 ? 1 : D(i, c - 1));
                s += xr * xc;
            }
            aug[r][c] = s;
        }
    }
    out->has_reg = (n > k - 1) && eq_linear(k, aug, beta) == EQ_UNIQUE;
    if (out->has_reg) {
        double ss_res = 0, ss_tot = 0, ym = out->mean[k - 1];
        for (j = 0; j < k; j++) out->coef[j] = beta[j];
        for (i = 0; i < n; i++) {
            double yh = beta[0];
            for (j = 1; j < k; j++) yh += beta[j] * D(i, j - 1);
            ss_res += (D(i, k - 1) - yh) * (D(i, k - 1) - yh);
            ss_tot += (D(i, k - 1) - ym) * (D(i, k - 1) - ym);
        }
        out->r2 = ss_tot > 0 ? 1 - ss_res / ss_tot : 1;
        if (fabs(out->r2 - 1) < 1e-12) out->r2 = 1;
    }
#undef D
    return 1;
}

/* ŷ for given x₁ ... x_{k-1} */
double stats_multi_predict(const MultiStat *s, const double x[], CwStatus *st)
{
    double y;
    int j;
    if (!s->has_reg) { st->err = ERR_MATH; return 0; }
    y = s->coef[0];
    for (j = 1; j < s->k; j++) y += s->coef[j] * x[j - 1];
    return y;
}
