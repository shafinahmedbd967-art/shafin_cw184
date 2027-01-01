/*
 * distrib.c - the Distribution app.
 *
 *   Normal PD / CD, Inverse Normal, Binomial PD / CD, Poisson PD / CD
 *
 * The normal CD uses the error function erf() from <math.h>.
 * Inverse Normal has no formula, so it is found with the bisection method:
 * halve the interval [-40σ, 40σ] again and again until the area matches.
 * Binomial and Poisson probabilities are built with logarithms
 * (lgamma = ln of the factorial) so big n like 1000 doesn't overflow.
 */
#include "cw.h"
#include <math.h>

double dist_normal_pd(double x, double mu, double sigma)
{
    double z = (x - mu) / sigma;
    return exp(-0.5 * z * z) / (sigma * sqrt(2 * M_PI));
}

static double phi(double z) { return 0.5 * (1 + erf(z / sqrt(2.0))); }

/* P(lo ≤ X ≤ hi); use -1e99 / 1e99 for an open end */
double dist_normal_cd(double lo, double hi, double mu, double sigma)
{
    double a = lo <= -1e99 ? 0 : phi((lo - mu) / sigma);
    double b = hi >= 1e99 ? 1 : phi((hi - mu) / sigma);
    return b - a;
}

/* tail 0: P(X ≤ x) = area, 1: P(X ≥ x) = area, 2: P(µ-d ≤ X ≤ µ+d) = area */
double dist_inv_normal(double area, double mu, double sigma, int tail, CwStatus *st)
{
    double lo = -40, hi = 40, target = area;
    int i;
    if (!(area > 0 && area < 1) || sigma <= 0) { st->err = ERR_MATH; return 0; }
    if (tail == 1) target = 1 - area;
    if (tail == 2) target = 0.5 + area / 2;      /* right end of the centre part */
    for (i = 0; i < 200; i++) {                  /* bisection */
        double mid = (lo + hi) / 2;
        if (phi(mid) < target) lo = mid; else hi = mid;
    }
    return mu + sigma * (lo + hi) / 2;
}

static int bad_count(double x) { return x < 0 || x != floor(x); }

/* ln( n! / (x! (n-x)!) ) + x ln p + (n-x) ln(1-p) */
double dist_binomial_pd(double x, double n, double p, CwStatus *st)
{
    if (bad_count(n) || n > 100000 || p < 0 || p > 1) { st->err = ERR_MATH; return 0; }
    if (bad_count(x) || x > n) return 0;
    if (p == 0) return x == 0 ? 1 : 0;
    if (p == 1) return x == n ? 1 : 0;
    return exp(lgamma(n + 1) - lgamma(x + 1) - lgamma(n - x + 1) + x * log(p) + (n - x) * log(1 - p));
}

double dist_binomial_cd(double x, double n, double p, CwStatus *st)
{
    double s = 0;
    int k;
    if (bad_count(n) || n > 100000 || p < 0 || p > 1) { st->err = ERR_MATH; return 0; }
    if (x < 0) return 0;
    if (x > n) x = n;
    for (k = 0; k <= (int)floor(x); k++) s += dist_binomial_pd(k, n, p, st);
    return s > 1 ? 1 : s;
}

/* e^(-λ) λ^x / x! */
double dist_poisson_pd(double x, double lambda, CwStatus *st)
{
    if (lambda <= 0 || lambda > 1e6) { st->err = ERR_MATH; return 0; }
    if (bad_count(x)) return 0;
    return exp(-lambda + x * log(lambda) - lgamma(x + 1));
}

double dist_poisson_cd(double x, double lambda, CwStatus *st)
{
    double s = 0;
    int k;
    if (lambda <= 0 || lambda > 1e6) { st->err = ERR_MATH; return 0; }
    if (x < 0) return 0;
    if (x > 1e6) { st->err = ERR_MATH; return 0; }
    for (k = 0; k <= (int)floor(x); k++) s += dist_poisson_pd(k, lambda, st);
    return s > 1 ? 1 : s;
}
