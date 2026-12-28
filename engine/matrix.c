/*
 * matrix.c - the Matrix app: up to 4 × 4 matrices.
 *
 * The determinant uses cofactor expansion (a recursive function: the
 * determinant of an n × n matrix is built from (n-1) × (n-1) determinants).
 * The inverse uses Gauss–Jordan elimination on [A | I].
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

int mat_add(const Matrix *a, const Matrix *b, Matrix *out, int sign)
{
    int i, j;
    if (a->rows != b->rows || a->cols != b->cols) return 0;
    memset(out, 0, sizeof *out);
    out->rows = a->rows;
    out->cols = a->cols;
    for (i = 0; i < a->rows; i++)
        for (j = 0; j < a->cols; j++)
            out->a[i][j] = tidy(a->a[i][j] + sign * b->a[i][j]);
    return 1;
}

/* (r × k) · (k × c) = (r × c);  out[i][j] = Σ a[i][t] · b[t][j] */
int mat_mul(const Matrix *a, const Matrix *b, Matrix *out)
{
    Matrix r;
    int i, j, t;
    if (a->cols != b->rows) return 0;
    memset(&r, 0, sizeof r);
    r.rows = a->rows;
    r.cols = b->cols;
    for (i = 0; i < r.rows; i++)
        for (j = 0; j < r.cols; j++) {
            double s = 0;
            for (t = 0; t < a->cols; t++) s += a->a[i][t] * b->a[t][j];
            r.a[i][j] = tidy(s);
        }
    *out = r;
    return 1;
}

void mat_scale(const Matrix *a, double k, Matrix *out)
{
    int i, j;
    Matrix r = *a;
    for (i = 0; i < a->rows; i++)
        for (j = 0; j < a->cols; j++) r.a[i][j] = tidy(a->a[i][j] * k);
    *out = r;
}

void mat_transpose(const Matrix *a, Matrix *out)
{
    Matrix r;
    int i, j;
    memset(&r, 0, sizeof r);
    r.rows = a->cols;
    r.cols = a->rows;
    for (i = 0; i < a->rows; i++)
        for (j = 0; j < a->cols; j++) r.a[j][i] = a->a[i][j];
    *out = r;
}

void mat_identity(int n, Matrix *out)
{
    int i;
    memset(out, 0, sizeof *out);
    out->rows = out->cols = n;
    for (i = 0; i < n; i++) out->a[i][i] = 1;
}

/* the matrix without row `row` and column `col` */
static void minor_of(const Matrix *a, int row, int col, Matrix *out)
{
    int i, j, r = 0;
    memset(out, 0, sizeof *out);
    out->rows = out->cols = a->rows - 1;
    for (i = 0; i < a->rows; i++) {
        int c = 0;
        if (i == row) continue;
        for (j = 0; j < a->cols; j++) {
            if (j == col) continue;
            out->a[r][c++] = a->a[i][j];
        }
        r++;
    }
}

/* recursive cofactor expansion along the first row */
static double det_rec(const Matrix *a)
{
    double d = 0;
    int j;
    if (a->rows == 1) return a->a[0][0];
    if (a->rows == 2) return a->a[0][0] * a->a[1][1] - a->a[0][1] * a->a[1][0];
    for (j = 0; j < a->cols; j++) {
        Matrix m;
        if (a->a[0][j] == 0) continue;
        minor_of(a, 0, j, &m);
        d += (j % 2 ? -1 : 1) * a->a[0][j] * det_rec(&m);
    }
    return d;
}

int mat_det(const Matrix *a, double *det)
{
    if (a->rows != a->cols || a->rows == 0) return 0;
    *det = tidy(det_rec(a));
    return 1;
}

/* Gauss–Jordan: turn [A | I] into [I | A⁻¹] */
int mat_inverse(const Matrix *a, Matrix *out)
{
    double m[CW_MAT_MAX][2 * CW_MAT_MAX];
    int n = a->rows, i, j, col;
    if (a->rows != a->cols || n == 0) return 0;
    for (i = 0; i < n; i++)
        for (j = 0; j < 2 * n; j++)
            m[i][j] = j < n ? a->a[i][j] : (j - n == i ? 1.0 : 0.0);

    for (col = 0; col < n; col++) {
        int best = col;
        double p;
        for (i = col + 1; i < n; i++)
            if (fabs(m[i][col]) > fabs(m[best][col])) best = i;
        if (fabs(m[best][col]) < 1e-12) return 0;      /* singular: no inverse */
        for (j = 0; j < 2 * n; j++) { double t = m[col][j]; m[col][j] = m[best][j]; m[best][j] = t; }
        p = m[col][col];
        for (j = 0; j < 2 * n; j++) m[col][j] /= p;
        for (i = 0; i < n; i++) {
            double k;
            if (i == col) continue;
            k = m[i][col];
            for (j = 0; j < 2 * n; j++) m[i][j] -= k * m[col][j];
        }
    }
    memset(out, 0, sizeof *out);
    out->rows = out->cols = n;
    for (i = 0; i < n; i++)
        for (j = 0; j < n; j++) out->a[i][j] = tidy(m[i][j + n]);
    return 1;
}
