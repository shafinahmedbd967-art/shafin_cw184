/*
 * main.c - Shafin CW184, terminal edition.
 *
 * A menu-driven console program that uses the same C engine as the web
 * version. Build:  make cli     (or open the project in Code::Blocks)
 */
#include "../engine/internal.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include <ctype.h>

#ifdef _WIN32
#include <windows.h>
#endif

#define LINE 512

extern int cw_pair_result;
extern double cw_pair_a, cw_pair_b;

/* ---------------------------------------------------------------- input helpers */

/* read one line; returns 0 at end of input */
static int read_line(const char *prompt, char *buf, int size)
{
    size_t n;
    printf("%s", prompt);
    fflush(stdout);
    if (!fgets(buf, size, stdin)) return 0;
    n = strlen(buf);
    while (n > 0 && (buf[n - 1] == '\n' || buf[n - 1] == '\r')) buf[--n] = '\0';
    return 1;
}

/* read a number; the user may type an expression like 1/3 or √2 */
static int read_number(const char *prompt, double *out)
{
    char buf[LINE];
    for (;;) {
        CwStatus st = { ERR_NONE, -1 };
        Value v;
        if (!read_line(prompt, buf, sizeof buf)) return 0;
        if (buf[0] == '\0') continue;
        v = cw_evaluate(buf, APP_CALCULATE, &st);
        if (st.err == ERR_NONE) { *out = v.z.re; return 1; }
        printf("  %s, try again\n", cw_error_text(st.err));
    }
}

static int read_choice(const char *prompt, int lo, int hi)
{
    double d;
    for (;;) {
        if (!read_number(prompt, &d)) return -1;
        if (d >= lo && d <= hi && d == (int)d) return (int)d;
        printf("  choose %d-%d\n", lo, hi);
    }
}

static void print_error(const char *src, CwStatus *st)
{
    printf("  %s\n", cw_error_text(st->err));
    if (st->pos >= 0 && src) {
        int i;
        printf("  %s\n  ", src);
        for (i = 0; i < st->pos; i++)
            if ((src[i] & 0xC0) != 0x80) putchar(' ');   /* one space per character */
        printf("^\n");
    }
}

static void print_value(const Value *v, OutFormat f)
{
    char t[CW_TEXT * 4];
    CwStatus st = { ERR_NONE, -1 };
    if (v->kind == VAL_VEC) {
        int c;
        printf("  = [");
        for (c = 0; c < v->m.cols; c++) {
            Value x = val_real(v->m.a[0][c]);
            fmt_value(&x, OUT_STANDARD, t, sizeof t, &st);
            printf("%s%s", c ? ", " : "", t);
        }
        printf("]\n");
        return;
    }
    if (v->kind == VAL_MAT) {
        int r, c;
        if (v->m.rows == 1) {
            printf("  [");
            for (c = 0; c < v->m.cols; c++) {
                Value x = val_real(v->m.a[0][c]);
                fmt_value(&x, OUT_STANDARD, t, sizeof t, &st);
                printf(" %10s", t);
            }
            printf(" ]\n");
            return;
        }
        for (r = 0; r < v->m.rows; r++) {
            printf("  %s", r == 0 ? "⎡" : (r == v->m.rows - 1 ? "⎣" : "⎢"));
            for (c = 0; c < v->m.cols; c++) {
                Value x = val_real(v->m.a[r][c]);
                fmt_value(&x, OUT_STANDARD, t, sizeof t, &st);
                printf(" %10s", t);
            }
            printf(" %s\n", r == 0 ? "⎤" : (r == v->m.rows - 1 ? "⎦" : "⎥"));
        }
        return;
    }
    if (!fmt_value(v, f, t, sizeof t, &st)) { printf("  %s\n", cw_error_text(st.err)); return; }
    printf("  = %s\n", t);
}

static void print_help_calc(void)
{
    puts("  Type an expression and press Enter, for example:");
    puts("    2+3×4    1/2+1/3    sin(30)    √2    5!    10nCr3    log(2,8)");
    puts("    ∫(x²,0,3)   d/dx(x³,2)   Σ(x,1,100)   Pol(3,4)   {c}×2");
    puts("  Keyboard spellings work too: * /  sqrt( )  pi  ^2  integrate(x^2,0,3)");
    puts("  Commands:");
    puts("    :dec :frac :mixed :eng :prime :dms   show the last answer another way");
    puts("    :sto A         store the last answer in A (A-F, x, y, z)");
    puts("    :vars          list the variables");
    puts("    :calc EXPR     evaluate EXPR, asking for each variable it uses");
    puts("    :solve EQ      solve an equation for x, e.g.  :solve x²+x=6");
    puts("    :hist          calculation history     :const   scientific constants (47)");
    puts("    :units         unit conversions, used like  5in▶cm  or  100km/h▶m/s");
    puts("    :back          back to the menu");
}

static int var_index(const char *s)
{
    int i;
    while (*s == ' ') s++;
    for (i = 0; i < VAR_COUNT; i++)
        if (strcmp(cw_var_name(i), s) == 0 || (s[0] == cw_var_name(i)[0] && s[1] == '\0')) return i;
    return -1;
}

static void show_history(void)
{
    HistNode *h;
    int k = 1;
    if (!hist_first()) { puts("  (empty)"); return; }
    for (h = hist_first(); h; h = h->next) printf("  %2d. %s = %s\n", k++, h->expr, h->result);
}

/* ---------------------------------------------------------------- Calculate / Complex */

static void evaluate_line(const char *line, CwApp app)
{
    CwStatus st = { ERR_NONE, -1 };
    Value v = cw_evaluate(line, app, &st);
    char t[CW_TEXT];
    if (st.err != ERR_NONE) { print_error(line, &st); return; }
    cw_ans = v;
    if (v.kind == VAL_MAT) cw_mats[4] = v.m;
    if (cw_pair_result) {
        char a[CW_TEXT], b[CW_TEXT];
        Value va = val_real(cw_pair_a), vb = val_real(cw_pair_b);
        fmt_value(&va, OUT_STANDARD, a, sizeof a, &st);
        fmt_value(&vb, OUT_STANDARD, b, sizeof b, &st);
        if (cw_pair_result == F_POL) printf("  r = %s,  θ = %s\n", a, b);
        else printf("  x = %s,  y = %s\n", a, b);
    } else {
        print_value(&v, OUT_STANDARD);
    }
    if (v.kind == VAL_MAT) snprintf(t, sizeof t, "MatAns");
    else fmt_value(&v, OUT_STANDARD, t, sizeof t, &st);
    hist_add(line, t);
}

static void calc_with_prompts(const char *expr, CwApp app)
{
    int used[VAR_COUNT], i;
    cw_vars_used(expr, used);
    for (i = 0; i < VAR_COUNT; i++) {
        if (used[i]) {
            char p[32];
            double d;
            snprintf(p, sizeof p, "  %s? ", cw_var_name(i));
            if (!read_number(p, &d)) return;
            cw_vars[i] = val_real(d);
        }
    }
    evaluate_line(expr, app);
}

static void solve_command(const char *eq)
{
    CwStatus st = { ERR_NONE, -1 };
    double guess = 0, residual, x;
    int used[VAR_COUNT], var = VAR_X, i;
    char t[CW_TEXT], r[CW_TEXT];
    Value v;
    if (cw_vars_used(eq, used) > 0 && !used[VAR_X]) {
        for (i = 0; i < VAR_COUNT; i++) if (used[i]) { var = i; break; }
    }
    if (!read_number("  start value? ", &guess)) return;
    x = num_solve(eq, var, guess, &residual, &st);
    if (st.err != ERR_NONE) { print_error(NULL, &st); return; }
    cw_vars[var] = val_real(x);
    cw_ans = cw_vars[var];
    v = val_real(x);
    fmt_value(&v, OUT_STANDARD, t, sizeof t, &st);
    v = val_real(residual);
    fmt_value(&v, OUT_STANDARD, r, sizeof r, &st);
    printf("  %s = %s\n  L-R = %s\n", cw_var_name(var), t, r);
}

static void calculate_app(CwApp app)
{
    char line[LINE];
    printf("\n== %s ==   (:help for help, :back for the menu)\n", app == APP_COMPLEX ? "Complex" : "Calculate");
    if (app == APP_COMPLEX) puts("  use i for √(-1) and r∠θ for polar form; :polar / :rect switch the answer style");
    while (read_line(app == APP_COMPLEX ? "cplx> " : "calc> ", line, sizeof line)) {
        if (line[0] == '\0') continue;
        if (line[0] != ':') { evaluate_line(line, app); continue; }
        if (strcmp(line, ":back") == 0) return;
        else if (strcmp(line, ":help") == 0) print_help_calc();
        else if (strcmp(line, ":dec") == 0)   print_value(&cw_ans, OUT_DECIMAL);
        else if (strcmp(line, ":frac") == 0)  print_value(&cw_ans, OUT_IMPROPER);
        else if (strcmp(line, ":mixed") == 0) print_value(&cw_ans, OUT_MIXED);
        else if (strcmp(line, ":eng") == 0)   print_value(&cw_ans, OUT_ENG);
        else if (strcmp(line, ":prime") == 0) print_value(&cw_ans, OUT_PRIME);
        else if (strcmp(line, ":dms") == 0)   print_value(&cw_ans, OUT_DMS);
        else if (strcmp(line, ":polar") == 0) { cw_settings.polar = 1; print_value(&cw_ans, OUT_POLAR); }
        else if (strcmp(line, ":rect") == 0)  { cw_settings.polar = 0; print_value(&cw_ans, OUT_RECT); }
        else if (strcmp(line, ":hist") == 0)  show_history();
        else if (strcmp(line, ":vars") == 0) {
            int i;
            for (i = 0; i < VAR_COUNT; i++) {
                char t[CW_TEXT];
                CwStatus st = { ERR_NONE, -1 };
                fmt_value(&cw_vars[i], OUT_STANDARD, t, sizeof t, &st);
                printf("  %s = %s\n", cw_var_name(i), t);
            }
        }
        else if (strcmp(line, ":units") == 0) {
            int i;
            const char *group = "";
            for (i = 0; i < cw_unit_count; i++) {
                if (strcmp(group, cw_units[i].group) != 0) { group = cw_units[i].group; printf("\n  %s:", group); }
                printf("  %s", cw_units[i].code);
            }
            puts("\n  e.g. 5in▶cm   (type ▶ or ->)");
        }
        else if (strcmp(line, ":const") == 0) {
            int i;
            for (i = 0; i < cw_const_count; i++)
                printf("  {%s}%*s %-26s %.10g\n", cw_consts[i].code, (int)(6 - strlen(cw_consts[i].code)), "",
                       cw_consts[i].label, cw_consts[i].value);
        }
        else if (strncmp(line, ":sto", 4) == 0) {
            int i = var_index(line + 4);
            if (i < 0) puts("  usage: :sto A");
            else { cw_vars[i] = cw_ans; printf("  Ans → %s\n", cw_var_name(i)); }
        }
        else if (strncmp(line, ":calc ", 6) == 0) calc_with_prompts(line + 6, app);
        else if (strncmp(line, ":solve ", 7) == 0) solve_command(line + 7);
        else puts("  unknown command, try :help");
    }
}

/* ---------------------------------------------------------------- Base-N */

static void basen_app(void)
{
    char line[LINE];
    const char *names[] = { "", "", "BIN", "", "", "", "", "", "OCT", "", "DEC", "", "", "", "", "", "HEX" };
    puts("\n== Base-N ==   (:bin :oct :dec :hex change the base, :back for the menu)");
    puts("  logic: and or xor xnor Not( Neg(      prefixes: b1010 o17 d99 hFF");
    for (;;) {
        char prompt[16];
        snprintf(prompt, sizeof prompt, "%s> ", names[cw_settings.base]);
        if (!read_line(prompt, line, sizeof line)) return;
        if (line[0] == '\0') continue;
        if (strcmp(line, ":back") == 0) return;
        if (strcmp(line, ":bin") == 0) { cw_settings.base = 2; continue; }
        if (strcmp(line, ":oct") == 0) { cw_settings.base = 8; continue; }
        if (strcmp(line, ":dec") == 0) { cw_settings.base = 10; continue; }
        if (strcmp(line, ":hex") == 0) { cw_settings.base = 16; continue; }
        {
            CwStatus st = { ERR_NONE, -1 };
            Value v = cw_evaluate(line, APP_BASEN, &st);
            long long n;
            char b2[40], b8[40], b10[40], b16[40];
            if (st.err != ERR_NONE) { print_error(line, &st); continue; }
            basen_check(v.z.re, &n);
            basen_format(n, 2, b2, sizeof b2);
            basen_format(n, 8, b8, sizeof b8);
            basen_format(n, 10, b10, sizeof b10);
            basen_format(n, 16, b16, sizeof b16);
            printf("  DEC %s\n  HEX %s\n  BIN %s\n  OCT %s\n", b10, b16, b2, b8);
            cw_ans = v;
        }
    }
}

/* ---------------------------------------------------------------- Matrix */

static void define_matrix(int id)
{
    Matrix m;
    int r, c;
    char p[48];
    memset(&m, 0, sizeof m);
    m.rows = read_choice("  rows (1-10)? ", 1, CW_MAT_MAX);
    if (m.rows < 0) return;
    m.cols = read_choice("  columns (1-10)? ", 1, CW_MAT_MAX);
    if (m.cols < 0) return;
    for (r = 0; r < m.rows; r++)
        for (c = 0; c < m.cols; c++) {
            snprintf(p, sizeof p, "  [%d,%d]? ", r + 1, c + 1);
            if (!read_number(p, &m.a[r][c])) return;
        }
    cw_mats[id] = m;
    {
        Value v = val_matrix(&m);
        print_value(&v, OUT_STANDARD);
    }
}

static void matrix_app(void)
{
    char line[LINE];
    puts("\n== Matrix ==   (:def A to enter MatA, :back for the menu)");
    puts("  e.g.  MatA×MatB   det(MatA)   MatA⁻¹  (or MatA^-1)   trn(MatA)   MatA²   Identity(3)");
    puts("        Ref(MatA)   Rref(MatA)   Rank(MatA)   Trace(MatA)   Abs(MatA)      (up to 10×10)");
    while (read_line("mat> ", line, sizeof line)) {
        if (line[0] == '\0') continue;
        if (strcmp(line, ":back") == 0) return;
        if (strncmp(line, ":def", 4) == 0) {
            const char *s = line + 4;
            while (*s == ' ') s++;
            if (*s >= 'A' && *s <= 'D') define_matrix(*s - 'A');
            else puts("  usage: :def A   (A, B, C or D)");
            continue;
        }
        evaluate_line(line, APP_MATRIX);
    }
}

/* ---------------------------------------------------------------- Equation */

static void equation_app(void)
{
    int kind, n, i, j;
    char p[64];
    puts("\n== Equation ==");
    puts("  [1] Simultaneous linear equations   [2] Polynomial");
    kind = read_choice("  choice? ", 1, 2);
    if (kind == 1) {
        double aug[CW_MAT_MAX][CW_MAT_MAX + 1], x[CW_MAT_MAX];
        n = read_choice("  number of unknowns (2-10)? ", 2, CW_MAT_MAX);
        if (n < 0) return;
        for (i = 0; i < n; i++) {
            printf("  equation %d:  ", i + 1);
            for (j = 0; j < n; j++) printf("a%d·x%d %c ", j + 1, j + 1, j < n - 1 ? '+' : '=');
            printf("b\n");
            for (j = 0; j <= n; j++) {
                if (j < n) snprintf(p, sizeof p, "    a%d? ", j + 1);
                else snprintf(p, sizeof p, "    b? ");
                if (!read_number(p, &aug[i][j])) return;
            }
        }
        switch (eq_linear(n, aug, x)) {
        case EQ_INFINITE: puts("  Infinite Solution"); break;
        case EQ_NONE:     puts("  No Solution"); break;
        default:
            for (i = 0; i < n; i++) {
                Value v = val_real(x[i]);
                char t[CW_TEXT];
                CwStatus st = { ERR_NONE, -1 };
                fmt_value(&v, OUT_STANDARD, t, sizeof t, &st);
                printf("  x%d = %s\n", i + 1, t);
            }
        }
    } else if (kind == 2) {
        double c[CW_POLY_MAX + 1], xs[2], ys[2];
        Cplx roots[CW_POLY_MAX];
        int kinds[2], k;
        n = read_choice("  degree (2-6)? ", 2, CW_POLY_MAX);
        if (n < 0) return;
        for (i = 0; i <= n; i++) {
            snprintf(p, sizeof p, "  coefficient of x^%d? ", n - i);
            if (!read_number(p, &c[i])) return;
        }
        k = eq_poly(n, c, roots);
        if (k < 0) { puts("  Math ERROR (the first coefficient can't be 0)"); return; }
        for (i = 0; i < k; i++) {
            Value v = val_cplx(roots[i].re, roots[i].im);
            char t[CW_TEXT];
            CwStatus st = { ERR_NONE, -1 };
            fmt_value(&v, OUT_STANDARD, t, sizeof t, &st);
            printf("  x%d = %s\n", i + 1, t);
        }
        k = eq_poly_extrema(n, c, xs, ys, kinds);
        for (i = 0; i < k; i++) {
            Value vx = val_real(xs[i]), vy = val_real(ys[i]);
            char a[CW_TEXT], b[CW_TEXT];
            CwStatus st = { ERR_NONE, -1 };
            fmt_value(&vx, OUT_STANDARD, a, sizeof a, &st);
            fmt_value(&vy, OUT_STANDARD, b, sizeof b, &st);
            printf("  %s at x = %s, y = %s\n", kinds[i] > 0 ? "Maximum" : "Minimum", a, b);
        }
    }
}

/* ---------------------------------------------------------------- Statistics */

/* printf counts bytes, but x̄ or σ take 2-3 bytes: pad by characters instead */
static void print_padded(const char *s, int width)
{
    int chars = 0;
    const char *p;
    for (p = s; *p; p++) if ((*p & 0xC0) != 0x80) chars++;
    printf("%s%*s", s, width > chars ? width - chars : 0, "");
}

static void print_stat(const char *name, double v)
{
    char t[CW_TEXT];
    Value x = val_real(v);
    CwStatus st = { ERR_NONE, -1 };
    printf("  ");
    print_padded(name, 8);
    if (v != v) { printf(" —\n"); return; }
    fmt_value(&x, OUT_DECIMAL, t, sizeof t, &st);
    printf(" %s\n", t);
}

/* 3 to 10 variables: one row per line, the last number of a row is y */
static void multi_stat_app(void)
{
    static double data[MV_ROWS * MV_MAX];
    static MultiStat m;
    CwStatus st = { ERR_NONE, -1 };
    char line[LINE];
    int k, n = 0, i, j;

    k = read_choice("  how many variables (3-10)? ", 3, MV_MAX);
    if (k < 0) return;
    printf("  enter one row per line: x1 ... x%d y  (%d numbers); an empty line ends\n", k - 1, k);
    while (n < MV_ROWS) {
        char prompt[16], *p = line;
        int got = 0, used;
        snprintf(prompt, sizeof prompt, "  %3d: ", n + 1);
        if (!read_line(prompt, line, sizeof line) || line[0] == '\0') break;
        for (i = 0; line[i]; i++) if (line[i] == ',') line[i] = ' ';
        while (got < k && sscanf(p, "%lf%n", &data[n * k + got], &used) == 1) { p += used; got++; }
        if (got < k) { printf("  %d numbers please\n", k); continue; }
        n++;
    }
    if (!stats_multi(n, k, data, &m, &st)) { printf("  %s\n", cw_error_text(st.err)); return; }
    printf("  n = %d\n  %-5s %12s %12s %12s %12s %12s\n", n, "", "mean", "σ", "s", "min", "max");
    for (j = 0; j < k; j++) {
        char name[8];
        if (j == k - 1) snprintf(name, sizeof name, "y"); else snprintf(name, sizeof name, "x%d", j + 1);
        printf("  %-5s %12.6g %12.6g %12.6g %12.6g %12.6g\n", name, m.mean[j], m.sd_pop[j], m.sd_samp[j], m.min[j], m.max[j]);
    }
    puts("  correlation r:");
    for (i = 0; i < k; i++) {
        printf("   ");
        for (j = 0; j < k; j++) printf(" %8.4f", m.corr[i][j]);
        putchar('\n');
    }
    if (!m.has_reg) { puts("  no regression: need more rows than variables"); return; }
    printf("  y = %.10g", m.coef[0]);
    for (j = 1; j < k; j++) printf(" %c %.10g·x%d", m.coef[j] < 0 ? '-' : '+', fabs(m.coef[j]), j);
    printf("\n  R² = %.10g\n", m.r2);
    printf("  estimate ŷ: type %d numbers x1 ... x%d; empty line ends\n", k - 1, k - 1);
    while (read_line("  est> ", line, sizeof line) && line[0]) {
        double x[MV_MAX];
        char *p = line;
        int got = 0, used;
        for (i = 0; line[i]; i++) if (line[i] == ',') line[i] = ' ';
        while (got < k - 1 && sscanf(p, "%lf%n", &x[got], &used) == 1) { p += used; got++; }
        if (got < k - 1) { printf("  %d numbers please\n", k - 1); continue; }
        printf("  ŷ = %.10g\n", stats_multi_predict(&m, x, &st));
    }
}

static void statistics_app(void)
{
    static double x[CW_STAT_MAX], y[CW_STAT_MAX], f[CW_STAT_MAX];
    const char *reg_names[] = { "y=a+bx", "y=a+bx+cx²", "y=a+b·lnx", "y=a·e^(bx)", "y=a·b^x", "y=a·x^b", "y=a+b/x" };
    StatResult s;
    CwStatus st = { ERR_NONE, -1 };
    char line[LINE];
    int two, reg = 0, n = 0, i;

    puts("\n== Statistics ==");
    puts("  [1] 1-Variable   [2] 2-Variable (regression)   [3] Multi-Variable (3-10)");
    two = read_choice("  choice? ", 1, 3);
    if (two == 3) { multi_stat_app(); return; }
    two = two == 2;
    if (two) {
        for (i = 0; i < 7; i++) printf("  [%d] %s\n", i + 1, reg_names[i]);
        reg = read_choice("  regression? ", 1, 7) - 1;
        if (reg < 0) return;
    }
    printf("  enter one row per line: %s [frequency]; an empty line ends\n", two ? "x y" : "x");
    while (n < CW_STAT_MAX) {
        char *p;
        int got;
        snprintf(line, sizeof line, "  %3d: ", n + 1);
        if (!read_line(line, line, sizeof line) || line[0] == '\0') break;
        for (p = line; *p; p++) if (*p == ',') *p = ' ';
        f[n] = 1;
        got = two ? sscanf(line, "%lf %lf %lf", &x[n], &y[n], &f[n]) : sscanf(line, "%lf %lf", &x[n], &f[n]);
        if (got < (two ? 2 : 1)) { puts("  numbers please"); continue; }
        n++;
    }
    if (n == 0) return;
    if (!stats_compute(n, x, y, f, two, (RegType)reg, &s, &st)) { printf("  %s\n", cw_error_text(st.err)); return; }

    print_stat("n", s.n);
    print_stat("x̄", s.mean_x);
    print_stat("Σx", s.sum_x);
    print_stat("Σx²", s.sum_x2);
    print_stat("σx", s.sd_pop_x);
    print_stat("sx", s.sd_samp_x);
    if (!two) {
        print_stat("min(x)", s.min_x);
        print_stat("Q1", s.q1);
        print_stat("Med", s.median);
        print_stat("Q3", s.q3);
        print_stat("max(x)", s.max_x);
        return;
    }
    print_stat("ȳ", s.mean_y);
    print_stat("Σy", s.sum_y);
    print_stat("Σxy", s.sum_xy);
    print_stat("σy", s.sd_pop_y);
    printf("  regression %s\n", reg_names[reg]);
    print_stat("a", s.a);
    print_stat("b", s.b);
    if (reg == REG_QUADRATIC) print_stat("c", s.c);
    if (s.has_r) print_stat("r", s.r);
    puts("  estimates: type  y 5  (ŷ for x=5)  or  x 12  (x̂ for y=12); empty line ends");
    while (read_line("  est> ", line, sizeof line) && line[0]) {
        double v, out[2];
        int k;
        char t[CW_TEXT];
        if (sscanf(line + 1, "%lf", &v) != 1) continue;
        st.err = ERR_NONE;
        if (line[0] == 'y') {
            Value r = val_real(stats_estimate_y(&s, v, &st));
            if (st.err) { printf("  %s\n", cw_error_text(st.err)); continue; }
            fmt_value(&r, OUT_STANDARD, t, sizeof t, &st);
            printf("  ŷ = %s\n", t);
        } else {
            k = stats_estimate_x(&s, v, out, &st);
            if (st.err) { printf("  %s\n", cw_error_text(st.err)); continue; }
            for (i = 0; i < k; i++) {
                Value r = val_real(out[i]);
                fmt_value(&r, OUT_STANDARD, t, sizeof t, &st);
                printf("  x̂%s = %s\n", k > 1 ? (i ? "2" : "1") : "", t);
            }
        }
    }
}

/* ---------------------------------------------------------------- Settings */


/* ---------------------------------------------------------------- Vector */

static void define_vector(int id)
{
    Matrix m;
    int c;
    char p[48];
    memset(&m, 0, sizeof m);
    m.rows = 1;
    m.cols = read_choice("  size (2-10)? ", 2, CW_VEC_MAX);
    if (m.cols < 0) return;
    for (c = 0; c < m.cols; c++) {
        snprintf(p, sizeof p, "  [%d]? ", c + 1);
        if (!read_number(p, &m.a[0][c])) return;
    }
    cw_vcts[id] = m;
    {
        Value v = val_vector(&m);
        print_value(&v, OUT_STANDARD);
    }
}

static void vector_app(void)
{
    char line[LINE];
    puts("\n== Vector ==   (:def A to enter VctA, :back for the menu)");
    puts("  e.g.  VctA•VctB (dot)   VctA×VctB (cross)   Abs(VctA)   UnitV(VctA)   Angle(VctA,VctB)");
    while (read_line("vct> ", line, sizeof line)) {
        if (line[0] == '\0') continue;
        if (strcmp(line, ":back") == 0) return;
        if (strncmp(line, ":def", 4) == 0) {
            const char *s = line + 4;
            while (*s == ' ') s++;
            if (*s >= 'A' && *s <= 'D') define_vector(*s - 'A');
            else puts("  usage: :def A   (A, B, C or D)");
            continue;
        }
        {
            char dot[LINE * 2];
            const char *src = line;
            char *o = dot;
            /* on a keyboard "." between two vectors means the dot product */
            for (; *src && o < dot + sizeof dot - 4; src++) {
                if (*src == '.' && src > line && src[-1] >= 'A' && src[1] == 'V') { memcpy(o, "•", 3); o += 3; }
                else *o++ = *src;
            }
            *o = '\0';
            evaluate_line(dot, APP_VECTOR);
        }
    }
}

/* ---------------------------------------------------------------- Distribution */

static void distribution_app(void)
{
    double a, b, c, r = 0;
    int k;
    CwStatus st = { ERR_NONE, -1 };
    puts("\n== Distribution ==");
    puts("  [1] Normal PD   [2] Normal CD   [3] Inverse Normal");
    puts("  [4] Binomial PD [5] Binomial CD [6] Poisson PD   [7] Poisson CD");
    k = read_choice("  choice? ", 1, 7);
    switch (k) {
    case 1:
        if (!read_number("  x? ", &a) || !read_number("  σ? ", &b) || !read_number("  µ? ", &c)) return;
        if (b <= 0) { puts("  Math ERROR"); return; }
        r = dist_normal_pd(a, c, b);
        break;
    case 2: {
        double s, m;
        if (!read_number("  lower? ", &a) || !read_number("  upper? ", &b) ||
            !read_number("  σ? ", &s) || !read_number("  µ? ", &m)) return;
        if (s <= 0 || b < a) { puts("  Math ERROR"); return; }
        r = dist_normal_cd(a, b, m, s);
        break;
    }
    case 3: {
        int tail = read_choice("  tail [0] left [1] right [2] centre? ", 0, 2);
        if (!read_number("  area? ", &a) || !read_number("  σ? ", &b) || !read_number("  µ? ", &c)) return;
        r = dist_inv_normal(a, c, b, tail, &st);
        if (tail == 2 && st.err == ERR_NONE) printf("  x1 = %.10g\n", 2 * c - r);
        break;
    }
    case 4: case 5:
        if (!read_number("  x? ", &a) || !read_number("  N? ", &b) || !read_number("  p? ", &c)) return;
        r = k == 4 ? dist_binomial_pd(a, b, c, &st) : dist_binomial_cd(a, b, c, &st);
        break;
    case 6: case 7:
        if (!read_number("  x? ", &a) || !read_number("  λ? ", &b)) return;
        r = k == 6 ? dist_poisson_pd(a, b, &st) : dist_poisson_cd(a, b, &st);
        break;
    default: return;
    }
    if (st.err != ERR_NONE) { printf("  %s\n", cw_error_text(st.err)); return; }
    {
        char t[CW_TEXT];
        fmt_real(r, t, sizeof t);
        printf("  %s = %s\n", k == 3 ? "x" : "P", t);
    }
}

/* ---------------------------------------------------------------- Table */

static void table_app(void)
{
    char f[LINE], g[LINE];
    double a, b, s, xs[TABLE_MAX], fx[TABLE_MAX], gx[TABLE_MAX];
    int fo[TABLE_MAX], go[TABLE_MAX], n, i;
    CwStatus st = { ERR_NONE, -1 };
    puts("\n== Table ==  (up to 200 rows; leave g(x) empty if you don't need it)");
    if (!read_line("  f(x) = ", f, sizeof f)) return;
    if (!read_line("  g(x) = ", g, sizeof g)) return;
    if (!read_number("  start? ", &a) || !read_number("  end? ", &b) || !read_number("  step? ", &s)) return;
    n = table_make(f, g, a, b, s, xs, fx, gx, fo, go, &st);
    if (st.err != ERR_NONE) { printf("  %s\n", cw_error_text(st.err)); return; }
    printf("  %14s  %14s%s\n", "x", "f(x)", g[0] ? "            g(x)" : "");
    for (i = 0; i < n; i++) {
        char tx[CW_TEXT], tf[CW_TEXT], tg[CW_TEXT];
        fmt_real(xs[i], tx, sizeof tx);
        if (fo[i]) fmt_real(fx[i], tf, sizeof tf); else snprintf(tf, sizeof tf, "ERROR");
        if (go[i]) fmt_real(gx[i], tg, sizeof tg); else snprintf(tg, sizeof tg, "ERROR");
        printf("  %14s  %14s", tx, f[0] ? tf : "");
        if (g[0]) printf("  %14s", tg);
        putchar('\n');
    }
}

/* ---------------------------------------------------------------- Inequality */

static void inequality_app(void)
{
    double c[CW_POLY_MAX + 1];
    Interval iv[CW_POLY_MAX + 1];
    int n, t, i, k, all = 0;
    char p[48];
    CwStatus st = { ERR_NONE, -1 };
    const char *signs[] = { ">", "<", "≥", "≤" };
    puts("\n== Inequality ==");
    n = read_choice("  degree (1-6)? ", 1, CW_POLY_MAX);
    if (n < 0) return;
    t = read_choice("  [0] > 0   [1] < 0   [2] ≥ 0   [3] ≤ 0 ? ", 0, 3);
    if (t < 0) return;
    for (i = 0; i <= n; i++) {
        snprintf(p, sizeof p, "  coefficient of x^%d? ", n - i);
        if (!read_number(p, &c[i])) return;
    }
    k = ineq_solve(n, c, (IneqType)t, iv, CW_POLY_MAX + 1, &all, &st);
    if (st.err != ERR_NONE) { printf("  %s\n", cw_error_text(st.err)); return; }
    printf("  solving ... %s 0\n", signs[t]);
    if (all) { puts("  All Real Numbers"); return; }
    if (k == 0) { puts("  No Solution"); return; }
    for (i = 0; i < k; i++) {
        char lo[CW_TEXT], hi[CW_TEXT];
        fmt_real(iv[i].lo, lo, sizeof lo);
        fmt_real(iv[i].hi, hi, sizeof hi);
        if (!iv[i].lo_inf && !iv[i].hi_inf && iv[i].lo == iv[i].hi) printf("  x = %s\n", lo);
        else if (iv[i].lo_inf) printf("  x %s %s\n", iv[i].hi_closed ? "≤" : "<", hi);
        else if (iv[i].hi_inf) printf("  x %s %s\n", iv[i].lo_closed ? "≥" : ">", lo);
        else printf("  %s %s x %s %s\n", lo, iv[i].lo_closed ? "≤" : "<", iv[i].hi_closed ? "≤" : "<", hi);
    }
}

/* ---------------------------------------------------------------- Ratio */

static void ratio_app(void)
{
    double a, b, cd, x;
    int k;
    CwStatus st = { ERR_NONE, -1 };
    puts("\n== Ratio ==   [0] A:B = X:D    [1] A:B = C:X");
    k = read_choice("  choice? ", 0, 1);
    if (k < 0) return;
    if (!read_number("  A? ", &a) || !read_number("  B? ", &b) || !read_number(k ? "  C? " : "  D? ", &cd)) return;
    x = ratio_solve(a, b, cd, k, &st);
    if (st.err != ERR_NONE) { printf("  %s\n", cw_error_text(st.err)); return; }
    {
        char t[CW_TEXT];
        Value v = val_real(x);
        fmt_value(&v, OUT_STANDARD, t, sizeof t, &st);
        printf("  X = %s\n", t);
    }
}

/* ---------------------------------------------------------------- Spreadsheet */

static void show_sheet(void)
{
    int r, c, last = -1;
    for (r = 0; r < SS_ROWS; r++)
        for (c = 0; c < SS_COLS; c++) if (ss_cells[r][c].kind != CELL_EMPTY) last = r;
    if (last < 0) { puts("  (empty)"); return; }
    printf("     ");
    for (c = 0; c < SS_COLS; c++) printf("%11c", 'A' + c);
    putchar('\n');
    for (r = 0; r <= last; r++) {
        printf("  %3d", r + 1);
        for (c = 0; c < SS_COLS; c++) {
            Cell *cell = &ss_cells[r][c];
            char t[CW_TEXT];
            if (cell->kind == CELL_EMPTY) t[0] = '\0';
            else if (cell->err != ERR_NONE) snprintf(t, sizeof t, "ERROR");
            else fmt_real(cell->value, t, sizeof t);
            printf("%11.10s", t);
        }
        putchar('\n');
    }
}

static int parse_cell(const char *s, int *r, int *c)
{
    int n = 0;
    if (*s < 'A' || *s > 'A' + SS_COLS - 1) return 0;
    *c = *s - 'A';
    if (sscanf(s + 1, "%d%n", r, &n) != 1 || *r < 1 || *r > SS_ROWS) return 0;
    (*r)--;
    return 1 + n;
}

static void spreadsheet_app(void)
{
    char line[LINE];
    puts("\n== Spreadsheet ==   columns A-J, rows 1-100");
    puts("  A1=5   B1==A1×2   C1==Sum(A1:B1)   (Min Max Mean Sum)   :fill B2:B10 =B1+1");
    puts("  :show   :copy A1 B1   :clear   :back");
    while (read_line("sheet> ", line, sizeof line)) {
        int r, c, k;
        CwStatus st = { ERR_NONE, -1 };
        if (line[0] == '\0') continue;
        if (strcmp(line, ":back") == 0) return;
        if (strcmp(line, ":show") == 0) { show_sheet(); continue; }
        if (strcmp(line, ":clear") == 0) { ss_clear(); continue; }
        if (strncmp(line, ":fill ", 6) == 0) {
            int r0, c0, r1, c1, a = parse_cell(line + 6, &r0, &c0), b;
            if (!a || line[6 + a] != ':' || !(b = parse_cell(line + 7 + a, &r1, &c1)) || line[7 + a + b] != ' ') {
                puts("  usage: :fill B2:B10 =B1+1");
                continue;
            }
            if (!ss_fill(line + 8 + a + b, r0, c0, r1, c1, &st)) { printf("  %s\n", cw_error_text(st.err)); continue; }
            ss_recalc();
            show_sheet();
            continue;
        }
        if (strncmp(line, ":copy ", 6) == 0) {
            int r1, c1, a = parse_cell(line + 6, &r, &c);
            if (!a || !parse_cell(line + 7 + a, &r1, &c1)) { puts("  usage: :copy A1 B1"); continue; }
            if (!ss_copy(r, c, r1, c1, 0, &st)) { printf("  %s\n", cw_error_text(st.err)); continue; }
            ss_recalc();
            show_sheet();
            continue;
        }
        k = parse_cell(line, &r, &c);
        if (!k || line[k] != '=') { puts("  type a cell and a value, like A1=5 or B1==A1×2"); continue; }
        if (!ss_set(r, c, line + k + 1, &st)) { printf("  %s\n", cw_error_text(st.err)); continue; }
        ss_recalc();
        show_sheet();
    }
}


static void settings_app(void)
{
    const char *angles[] = { "Degree", "Radian", "Gradian" };
    const char *formats[] = { "Norm 1", "Fix", "Sci", "Norm 2" };
    int c;
    printf("\n== Settings ==  angle: %s, number format: %s, fractions: %s\n",
           angles[cw_settings.angle], formats[cw_settings.numfmt], cw_settings.mixed ? "mixed" : "improper");
    puts("  [1] Angle unit   [2] Number format   [3] Fraction result   [4] Reset all");
    puts("  [5] Engineering symbols (12.5k) on/off");
    c = read_choice("  choice? ", 1, 5);
    if (c == 1) cw_settings.angle = (AngleUnit)(read_choice("  [0] Degree [1] Radian [2] Gradian? ", 0, 2));
    if (c == 2) {
        cw_settings.numfmt = (NumFormat)read_choice("  [0] Norm 1 [1] Fix [2] Sci [3] Norm 2? ", 0, 3);
        if (cw_settings.numfmt == FMT_FIX) cw_settings.digits = read_choice("  decimals (0-9)? ", 0, 9);
        if (cw_settings.numfmt == FMT_SCI) cw_settings.digits = read_choice("  significant digits (1-10)? ", 1, 10);
    }
    if (c == 3) cw_settings.mixed = read_choice("  [0] improper 7/2  [1] mixed 3 1/2? ", 0, 1);
    if (c == 4) { cw_reset(); ss_clear(); puts("  variables, matrices, vectors, spreadsheet and history cleared"); }
    if (c == 5) { cw_settings.eng_symbol = !cw_settings.eng_symbol; printf("  engineering symbols %s\n", cw_settings.eng_symbol ? "on" : "off"); }
}

/* ---------------------------------------------------------------- main menu */

int main(void)
{
#ifdef _WIN32
    SetConsoleOutputCP(CP_UTF8);     /* so ², π, √ print correctly */
    SetConsoleCP(CP_UTF8);
#endif
    cw_reset();
    puts("╭──────────────────────────────────────────╮");
    puts("│   Shafin CW184  ·  scientific calculator │");
    puts("│   terminal edition, written in C         │");
    puts("╰──────────────────────────────────────────╯");
    for (;;) {
        int c;
        puts("\n  [1] Calculate    [2] Complex      [3] Base-N       [4] Matrix");
        puts("  [5] Equation     [6] Statistics   [7] Vector       [8] Distribution");
        puts("  [9] Table        [10] Inequality  [11] Ratio       [12] Spreadsheet");
        puts("  [13] Settings    [0] Exit");
        c = read_choice("menu> ", 0, 13);
        switch (c) {
        case 1: calculate_app(APP_CALCULATE); break;
        case 2: calculate_app(APP_COMPLEX); break;
        case 3: basen_app(); break;
        case 4: matrix_app(); break;
        case 5: equation_app(); break;
        case 6: statistics_app(); break;
        case 7: vector_app(); break;
        case 8: distribution_app(); break;
        case 9: table_app(); break;
        case 10: inequality_app(); break;
        case 11: ratio_app(); break;
        case 12: spreadsheet_app(); break;
        case 13: settings_app(); break;
        case 0: case -1:
            puts("bye!");
            hist_clear();
            return 0;
        }
    }
}
