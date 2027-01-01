/*
 * vector.c - the Vector app.
 *
 * A vector is stored in a Matrix with one row: VctA = [1, 2, 3].
 * The real calculator has 2- and 3-dimensional vectors; this one takes
 * 2 to 10 numbers. The cross product only exists in 3 dimensions, so a
 * 2-dimensional vector is treated as [x, y, 0] there.
 */
#include "cw.h"
#include <math.h>
#include <string.h>

static double tidy(double v)
{
    if (fabs(v) < 1e-13) return 0.0;
    if (fabs(v - round(v)) < 1e-11 * fmax(1.0, fabs(v))) return round(v);
    return v;
}

/* a · b = a₁b₁ + a₂b₂ + ... */
int vec_dot(const Matrix *a, const Matrix *b, double *out)
{
    int i;
    double s = 0;
    if (a->cols != b->cols) return 0;
    for (i = 0; i < a->cols; i++) s += a->a[0][i] * b->a[0][i];
    *out = tidy(s);
    return 1;
}

/* a × b = [a₂b₃ − a₃b₂, a₃b₁ − a₁b₃, a₁b₂ − a₂b₁] */
int vec_cross(const Matrix *a, const Matrix *b, Matrix *out)
{
    double x[3] = { 0, 0, 0 }, y[3] = { 0, 0, 0 };
    int i;
    if (a->cols != b->cols || a->cols < 2 || a->cols > 3) return 0;
    for (i = 0; i < a->cols; i++) { x[i] = a->a[0][i]; y[i] = b->a[0][i]; }
    memset(out, 0, sizeof *out);
    out->rows = 1;
    out->cols = 3;
    out->a[0][0] = tidy(x[1] * y[2] - x[2] * y[1]);
    out->a[0][1] = tidy(x[2] * y[0] - x[0] * y[2]);
    out->a[0][2] = tidy(x[0] * y[1] - x[1] * y[0]);
    return 1;
}

/* |a| = √(a · a) */
double vec_norm(const Matrix *a)
{
    double s = 0;
    int i;
    for (i = 0; i < a->cols; i++) s += a->a[0][i] * a->a[0][i];
    return sqrt(s);
}

int vec_unit(const Matrix *a, Matrix *out)
{
    double n = vec_norm(a);
    int i;
    if (n == 0) return 0;
    *out = *a;
    for (i = 0; i < a->cols; i++) out->a[0][i] = a->a[0][i] / n;
    return 1;
}

/* the angle between a and b:  cos θ = (a · b) / (|a| |b|) */
int vec_angle(const Matrix *a, const Matrix *b, double *radians)
{
    double d, na = vec_norm(a), nb = vec_norm(b), c;
    if (!vec_dot(a, b, &d) || na == 0 || nb == 0) return 0;
    c = d / (na * nb);
    if (c > 1) c = 1;
    if (c < -1) c = -1;
    *radians = acos(c);
    return 1;
}
