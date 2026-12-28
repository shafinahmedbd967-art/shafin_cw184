/*
 * api.c - the bridge between the C engine and the web page.
 *
 * The web version compiles the engine to WebAssembly with Emscripten.
 * JavaScript calls the functions below and gets small JSON strings back.
 * Bigger inputs (equation coefficients, statistics data, matrices) are
 * written by JavaScript into a shared buffer of doubles: cw_buffer().
 */
#include "internal.h"
#include <stdio.h>
#include <string.h>
#include <math.h>

#ifdef __EMSCRIPTEN__
#include <emscripten.h>
#define EXPORT EMSCRIPTEN_KEEPALIVE
#else
#define EXPORT
#endif

extern int cw_pair_result;
extern double cw_pair_a, cw_pair_b;

static char   out[16384];
static size_t used;
static double buffer[1024];

/* ---------------------------------------------------------------- JSON helpers */
static void put(const char *s)
{
    size_t k = strlen(s);
    if (used + k >= sizeof out) return;
    memcpy(out + used, s, k + 1);
    used += k;
}

static void put_str(const char *s)     /* a JSON string with escapes */
{
    char c[3] = { 0, 0, 0 };
    put("\"");
    for (; *s; s++) {
        if (*s == '"' || *s == '\\') { c[0] = '\\'; c[1] = *s; put(c); c[1] = 0; }
        else { c[0] = *s; put(c); }
    }
    put("\"");
}

static void put_key(const char *k) { put("\""); put(k); put("\":"); }

static void put_num(double v)
{
    char b[40];
    if (!isfinite(v)) { put("null"); return; }
    snprintf(b, sizeof b, "%.15g", v);
    put(b);
}

static void begin(void) { used = 0; out[0] = '\0'; }

static const char *error_json(CwStatus *st)
{
    char b[16];
    begin();
    put("{\"ok\":0,\"err\":");
    put_str(cw_error_text(st->err));
    snprintf(b, sizeof b, "%d", st->pos);
    put(",\"pos\":"); put(b);
    put("}");
    return out;
}

static void put_real_text(double v)
{
    char t[CW_TEXT];
    Value x = val_real(v);
    CwStatus st = { ERR_NONE, -1 };
    fmt_value(&x, OUT_STANDARD, t, sizeof t, &st);
    put_str(t);
}

/* statistics read better as decimals: 2.1, not 21/10 */
static void put_dec_text(double v)
{
    char t[CW_TEXT];
    fmt_real(v, t, sizeof t);
    put_str(t);
}

static void put_matrix(const Matrix *m)
{
    int r, c;
    char t[CW_TEXT];
    put("[");
    for (r = 0; r < m->rows; r++) {
        put(r ? ",[" : "[");
        for (c = 0; c < m->cols; c++) {
            Value v = val_real(m->a[r][c]);
            CwStatus st = { ERR_NONE, -1 };
            if (c) put(",");
            fmt_value(&v, OUT_STANDARD, t, sizeof t, &st);
            put_str(t);
        }
        put("]");
    }
    put("]");
}

/* ---------------------------------------------------------------- settings */
EXPORT void cw_set(int key, int value)
{
    switch (key) {
    case 0: cw_settings.angle  = (AngleUnit)value; break;
    case 1: cw_settings.numfmt = (NumFormat)value; break;
    case 2: cw_settings.digits = value; break;
    case 3: cw_settings.mixed  = value; break;
    case 4: cw_settings.polar  = value; break;
    case 5: cw_settings.base   = value; break;
    }
}

EXPORT double *cw_buffer(void) { return buffer; }

EXPORT void cw_clear_all(void) { cw_reset(); }

/* ---------------------------------------------------------------- calculate */
static const char *value_json(const Value *v, CwApp app, OutFormat f)
{
    char t[CW_TEXT * 4], d[CW_TEXT];
    CwStatus st = { ERR_NONE, -1 };

    if (!fmt_value(v, f, t, sizeof t, &st)) return error_json(&st);
    begin();
    put("{\"ok\":1,\"kind\":");
    if (v->kind == VAL_MAT) {
        char b[24];
        put("\"mat\",\"rows\":");
        snprintf(b, sizeof b, "%d,\"cols\":%d", v->m.rows, v->m.cols);
        put(b);
        put(",\"cells\":");
        put_matrix(&v->m);
        put("}");
        return out;
    }
    put(cw_pair_result ? "\"pair\"" : "\"num\"");
    put(",\"text\":"); put_str(t);
    fmt_real(v->z.re, d, sizeof d);
    put(",\"dec\":"); put_str(d);
    put(",\"re\":"); put_num(v->z.re);
    put(",\"im\":"); put_num(v->z.im);
    if (cw_pair_result) {
        put(",\"pair\":["); put_real_text(cw_pair_a); put(","); put_real_text(cw_pair_b); put("]");
        put(",\"pairNames\":"); put(cw_pair_result == F_POL ? "[\"r\",\"θ\"]" : "[\"x\",\"y\"]");
    }
    if (app == APP_BASEN) {
        long long n;
        char b2[40], b8[40], b10[40], b16[40];
        if (basen_check(v->z.re, &n)) {
            basen_format(n, 2, b2, sizeof b2);   basen_format(n, 8, b8, sizeof b8);
            basen_format(n, 10, b10, sizeof b10); basen_format(n, 16, b16, sizeof b16);
            put(",\"bin\":"); put_str(b2);  put(",\"oct\":"); put_str(b8);
            put(",\"decN\":"); put_str(b10); put(",\"hex\":"); put_str(b16);
        }
    }
    put("}");
    return out;
}

EXPORT const char *cw_calc(const char *expr, int app)
{
    CwStatus st = { ERR_NONE, -1 };
    Value v = cw_evaluate(expr, (CwApp)app, &st);
    const char *json;
    if (st.err != ERR_NONE) return error_json(&st);
    cw_ans = v;
    if (v.kind == VAL_MAT) cw_mats[4] = v.m;           /* MatAns */
    json = value_json(&v, (CwApp)app, OUT_STANDARD);
    {
        char t[CW_TEXT];
        CwStatus s2 = { ERR_NONE, -1 };
        if (v.kind == VAL_MAT) snprintf(t, sizeof t, "MatAns");
        else if (app == APP_BASEN) {
            long long n = 0;
            basen_check(v.z.re, &n);
            basen_format(n, cw_settings.base, t, sizeof t);
        } else fmt_value(&v, OUT_STANDARD, t, sizeof t, &s2);
        hist_add(expr, t);
    }
    return json;
}

/* evaluate without touching Ans or the history (for table cells) */
EXPORT const char *cw_eval_quiet(const char *expr)
{
    CwStatus st = { ERR_NONE, -1 };
    Value v = cw_evaluate(expr, APP_CALCULATE, &st);
    if (st.err != ERR_NONE) return error_json(&st);
    return value_json(&v, APP_CALCULATE, OUT_STANDARD);
}

/* FORMAT key: show the last answer another way */
EXPORT const char *cw_format_ans(int format)
{
    return value_json(&cw_ans, cw_ans.z.im != 0 ? APP_COMPLEX : APP_CALCULATE, (OutFormat)format);
}

/* ---------------------------------------------------------------- variables */
EXPORT void cw_set_var(int i, double re, double im)
{
    if (i >= 0 && i < VAR_COUNT) cw_vars[i] = val_cplx(re, im);
}

/* store Ans into a variable (STO) */
EXPORT void cw_store_ans(int i)
{
    if (i >= 0 && i < VAR_COUNT && cw_ans.kind == VAL_NUM) cw_vars[i] = cw_ans;
}

EXPORT const char *cw_get_vars(void)
{
    int i;
    char t[CW_TEXT];
    begin();
    put("[");
    for (i = 0; i < VAR_COUNT; i++) {
        CwStatus st = { ERR_NONE, -1 };
        if (i) put(",");
        put("{\"name\":"); put_str(cw_var_name(i));
        fmt_value(&cw_vars[i], OUT_STANDARD, t, sizeof t, &st);
        put(",\"text\":"); put_str(t);
        put(",\"re\":"); put_num(cw_vars[i].z.re);
        put("}");
    }
    put("]");
    return out;
}

EXPORT const char *cw_used_vars(const char *expr)
{
    int used_vars[VAR_COUNT], i, first = 1;
    char b[8];
    cw_vars_used(expr, used_vars);
    begin();
    put("[");
    for (i = 0; i < VAR_COUNT; i++) {
        if (!used_vars[i]) continue;
        if (!first) put(",");
        snprintf(b, sizeof b, "%d", i);
        put(b);
        first = 0;
    }
    put("]");
    return out;
}

/* SOLVE: find the variable that makes the equation true */
EXPORT const char *cw_solve(const char *expr, int var, double guess)
{
    CwStatus st = { ERR_NONE, -1 };
    double residual = 0, x = num_solve(expr, var, guess, &residual, &st);
    if (st.err != ERR_NONE) return error_json(&st);
    cw_vars[var] = val_real(x);
    cw_ans = cw_vars[var];
    begin();
    put("{\"ok\":1,\"var\":"); put_str(cw_var_name(var));
    put(",\"value\":"); put_real_text(x);
    put(",\"re\":"); put_num(x);
    put(",\"lr\":"); put_real_text(residual);
    put("}");
    {
        char t[CW_TEXT], e[CW_MAX_EXPR + 16];
        CwStatus s2 = { ERR_NONE, -1 };
        fmt_value(&cw_ans, OUT_STANDARD, t, sizeof t, &s2);
        snprintf(e, sizeof e, "SOLVE %s", expr);
        hist_add(e, t);
    }
    return out;
}

/* ---------------------------------------------------------------- Equation app */
EXPORT const char *cw_linear(int n)
{
    double aug[CW_MAT_MAX][CW_MAT_MAX + 1], x[CW_MAT_MAX];
    int i, j;
    EqResult r;
    if (n < 2 || n > 4) { CwStatus st = { ERR_ARGUMENT, -1 }; return error_json(&st); }
    for (i = 0; i < n; i++)
        for (j = 0; j <= n; j++) aug[i][j] = buffer[i * (n + 1) + j];
    r = eq_linear(n, aug, x);
    begin();
    if (r == EQ_INFINITE) { put("{\"ok\":1,\"status\":\"Infinite Solution\"}"); return out; }
    if (r == EQ_NONE)     { put("{\"ok\":1,\"status\":\"No Solution\"}"); return out; }
    put("{\"ok\":1,\"status\":\"\",\"x\":[");
    for (i = 0; i < n; i++) { if (i) put(","); put_real_text(x[i]); }
    put("]}");
    return out;
}

static void put_cplx_text(Cplx z)
{
    char t[CW_TEXT];
    Value v = val_cplx(z.re, z.im);
    CwStatus st = { ERR_NONE, -1 };
    fmt_value(&v, OUT_STANDARD, t, sizeof t, &st);
    put_str(t);
}

EXPORT const char *cw_poly(int degree)
{
    Cplx roots[4];
    double xs[2], ys[2];
    int kinds[2], n, k, i;
    n = eq_poly(degree, buffer, roots);
    if (n < 0) { CwStatus st = { ERR_MATH, -1 }; return error_json(&st); }
    k = eq_poly_extrema(degree, buffer, xs, ys, kinds);
    begin();
    put("{\"ok\":1,\"roots\":[");
    for (i = 0; i < n; i++) { if (i) put(","); put_cplx_text(roots[i]); }
    put("],\"extrema\":[");
    for (i = 0; i < k; i++) {
        if (i) put(",");
        put("{\"kind\":"); put(kinds[i] > 0 ? "\"max\"" : "\"min\"");
        put(",\"x\":"); put_real_text(xs[i]);
        put(",\"y\":"); put_real_text(ys[i]);
        put("}");
    }
    put("]}");
    return out;
}

/* ---------------------------------------------------------------- Statistics app */
static StatResult last_stats;

static void stat_item(const char *name, double v, int *first)
{
    if (!*first) put(",");
    *first = 0;
    put("[");
    put_str(name);
    put(",");
    if (isnan(v)) put_str("—"); else put_dec_text(v);
    put("]");
}

/* buffer: x[0..n-1], then y[0..n-1], then freq[0..n-1] */
EXPORT const char *cw_stats(int n, int two_var, int reg)
{
    CwStatus st = { ERR_NONE, -1 };
    StatResult *s = &last_stats;
    int first = 1;
    if (!stats_compute(n, buffer, buffer + n, buffer + 2 * n, two_var, (RegType)reg, s, &st))
        return error_json(&st);
    begin();
    put("{\"ok\":1,\"items\":[");
    stat_item("n", s->n, &first);
    stat_item("x̄", s->mean_x, &first);
    stat_item("Σx", s->sum_x, &first);
    stat_item("Σx²", s->sum_x2, &first);
    stat_item("σx", s->sd_pop_x, &first);
    stat_item("sx", s->sd_samp_x, &first);
    if (two_var) {
        stat_item("ȳ", s->mean_y, &first);
        stat_item("Σy", s->sum_y, &first);
        stat_item("Σy²", s->sum_y2, &first);
        stat_item("Σxy", s->sum_xy, &first);
        stat_item("σy", s->sd_pop_y, &first);
        stat_item("sy", s->sd_samp_y, &first);
        stat_item("min(x)", s->min_x, &first);
        stat_item("max(x)", s->max_x, &first);
        stat_item("min(y)", s->min_y, &first);
        stat_item("max(y)", s->max_y, &first);
    } else {
        stat_item("min(x)", s->min_x, &first);
        stat_item("Q₁", s->q1, &first);
        stat_item("Med", s->median, &first);
        stat_item("Q₃", s->q3, &first);
        stat_item("max(x)", s->max_x, &first);
    }
    put("],\"reg\":[");
    if (two_var) {
        first = 1;
        stat_item("a", s->a, &first);
        stat_item("b", s->b, &first);
        if (s->reg == REG_QUADRATIC) stat_item("c", s->c, &first);
        if (s->has_r) stat_item("r", s->r, &first);
    }
    put("]}");
    return out;
}

/* which = 0: ŷ from x,  which = 1: x̂ from y */
EXPORT const char *cw_stat_estimate(int which, double v)
{
    CwStatus st = { ERR_NONE, -1 };
    double r[2];
    int k, i;
    if (which == 0) {
        r[0] = stats_estimate_y(&last_stats, v, &st);
        k = 1;
    } else {
        k = stats_estimate_x(&last_stats, v, r, &st);
    }
    if (st.err != ERR_NONE) return error_json(&st);
    begin();
    put("{\"ok\":1,\"values\":[");
    for (i = 0; i < k; i++) { if (i) put(","); put_dec_text(r[i]); }
    put("]}");
    return out;
}

/* ---------------------------------------------------------------- Matrix app */
EXPORT void cw_matrix_set(int id, int rows, int cols)
{
    Matrix m;
    int i, j;
    if (id < 0 || id > 4 || rows < 0 || rows > 4 || cols < 0 || cols > 4) return;
    memset(&m, 0, sizeof m);
    m.rows = rows;
    m.cols = cols;
    for (i = 0; i < rows; i++)
        for (j = 0; j < cols; j++) m.a[i][j] = buffer[i * cols + j];
    cw_mats[id] = m;
}

EXPORT const char *cw_matrix_get(int id)
{
    char b[32];
    begin();
    if (id < 0 || id > 4) { put("null"); return out; }
    snprintf(b, sizeof b, "{\"rows\":%d,\"cols\":%d,\"cells\":", cw_mats[id].rows, cw_mats[id].cols);
    put(b);
    put_matrix(&cw_mats[id]);
    put(",\"values\":[");
    {
        int i, j, first = 1;
        for (i = 0; i < cw_mats[id].rows; i++)
            for (j = 0; j < cw_mats[id].cols; j++) {
                if (!first) put(",");
                put_num(cw_mats[id].a[i][j]);
                first = 0;
            }
    }
    put("]}");
    return out;
}

/* ---------------------------------------------------------------- history & lists */
EXPORT const char *cw_history(void)
{
    HistNode *h;
    int first = 1;
    begin();
    put("[");
    for (h = hist_first(); h; h = h->next) {
        if (!first) put(",");
        put("{\"expr\":"); put_str(h->expr);
        put(",\"result\":"); put_str(h->result);
        put("}");
        first = 0;
    }
    put("]");
    return out;
}

EXPORT void cw_history_clear(void) { hist_clear(); }

EXPORT const char *cw_constants(void)
{
    int i;
    begin();
    put("[");
    for (i = 0; i < cw_const_count; i++) {
        if (i) put(",");
        put("{\"code\":"); put_str(cw_consts[i].code);
        put(",\"label\":"); put_str(cw_consts[i].label);
        put(",\"value\":"); put_num(cw_consts[i].value);
        put("}");
    }
    put("]");
    return out;
}
