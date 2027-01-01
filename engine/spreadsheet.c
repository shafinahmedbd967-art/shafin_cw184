/*
 * spreadsheet.c - the Spreadsheet app: columns A to J, rows 1 to 100
 * (the real calculator: A to E, rows 1 to 45).
 *
 * A cell holds a number (12.5) or a formula (=A1×2+Sum(B1:B5)).
 * To work out a formula, every cell it refers to is worked out first:
 * a depth-first search through the cells. A cell that is still "being
 * worked out" when we reach it again means the formulas go round in a
 * circle (A1 = B1 + 1, B1 = A1), which gives "Circular ERROR".
 *
 * The formula text is then rewritten with the numbers in place of the cell
 * names and handed to the normal calculator engine:
 *     =A1×2+Sum(B1:B3)   ->   (5)×2+(12)
 */
#include "internal.h"
#include <stdio.h>
#include <string.h>
#include <ctype.h>
#include <math.h>

Cell ss_cells[SS_ROWS][SS_COLS];

enum { UNSEEN = 0, WORKING = 1, DONE = 2 };
static int visit[SS_ROWS][SS_COLS];

/* ---------------------------------------------------------------- cell names */

/* reads a cell name like B7, $B7, B$7 or $B$7. Returns its length or 0. */
static int read_ref(const char *s, int *row, int *col, int *abs_col, int *abs_row)
{
    int i = 0, r = 0, digits = 0;
    *abs_col = *abs_row = 0;
    if (s[i] == '$') { *abs_col = 1; i++; }
    if (s[i] < 'A' || s[i] >= 'A' + SS_COLS) return 0;
    *col = s[i] - 'A';
    i++;
    if (s[i] == '$') { *abs_row = 1; i++; }
    while (isdigit((unsigned char)s[i]) && digits < 4) { r = r * 10 + (s[i] - '0'); i++; digits++; }
    if (!digits || r < 1 || r > SS_ROWS || isdigit((unsigned char)s[i])) return 0;
    *row = r - 1;
    return i;
}

/* a cell name can't be glued to a word before it (so "MatA1" is not A1) */
static int ref_can_start(const char *text, int pos)
{
    unsigned char before = pos > 0 ? (unsigned char)text[pos - 1] : ' ';
    return !(isalpha(before) || before == '$');
}

/* ---------------------------------------------------------------- evaluation */

static int eval_cell(int r, int c, CwStatus *st);

static int cell_number(int r, int c, double *v, CwStatus *st)
{
    if (!eval_cell(r, c, st)) return 0;
    *v = ss_cells[r][c].kind == CELL_EMPTY ? 0 : ss_cells[r][c].value;
    return 1;
}

/* Sum( Min( Max( Mean( over a range like A1:B4; empty cells are skipped */
static int range_function(const char *name, int r0, int c0, int r1, int c1, double *out, CwStatus *st)
{
    int r, c, n = 0;
    double acc = 0;
    if (r0 > r1) { int t = r0; r0 = r1; r1 = t; }
    if (c0 > c1) { int t = c0; c0 = c1; c1 = t; }
    for (r = r0; r <= r1; r++)
        for (c = c0; c <= c1; c++) {
            double v;
            if (!cell_number(r, c, &v, st)) return 0;
            if (ss_cells[r][c].kind == CELL_EMPTY) continue;
            if (n == 0 && (strcmp(name, "Min") == 0 || strcmp(name, "Max") == 0)) acc = v;
            else if (strcmp(name, "Min") == 0) acc = fmin(acc, v);
            else if (strcmp(name, "Max") == 0) acc = fmax(acc, v);
            else acc += v;
            n++;
        }
    if (strcmp(name, "Mean") == 0) {
        if (n == 0) { st->err = ERR_MATH; return 0; }
        acc /= n;
    }
    *out = acc;
    return 1;
}

static int append(char *out, size_t *k, size_t n, const char *s)
{
    size_t len = strlen(s);
    if (*k + len >= n) return 0;
    memcpy(out + *k, s, len + 1);
    *k += len;
    return 1;
}

/* rewrite a formula with numbers in place of cell names and ranges */
static int expand(const char *f, char *out, size_t n, CwStatus *st)
{
    static const char *FUNCS[] = { "Sum", "Min", "Max", "Mean" };
    size_t k = 0;
    int i = 0, j;
    char num[48];
    out[0] = '\0';
    while (f[i]) {
        int done = 0;
        /* Sum(A1:B3) ... */
        for (j = 0; j < 4 && !done; j++) {
            int len = (int)strlen(FUNCS[j]), r0, c0, r1, c1, a, b, l1, l2;
            if (strncmp(f + i, FUNCS[j], len) || f[i + len] != '(' || !ref_can_start(f, i)) continue;
            l1 = read_ref(f + i + len + 1, &r0, &c0, &a, &b);
            if (!l1 || f[i + len + 1 + l1] != ':') { st->err = ERR_SYNTAX; return 0; }
            l2 = read_ref(f + i + len + 2 + l1, &r1, &c1, &a, &b);
            if (!l2) { st->err = ERR_SYNTAX; return 0; }
            {
                double v;
                int end = i + len + 2 + l1 + l2;
                if (f[end] == ')') end++;
                if (!range_function(FUNCS[j], r0, c0, r1, c1, &v, st)) return 0;
                snprintf(num, sizeof num, "(%.17g)", v);
                if (!append(out, &k, n, num)) { st->err = ERR_STACK; return 0; }
                i = end;
                done = 1;
            }
        }
        if (done) continue;
        /* a single cell name */
        if (ref_can_start(f, i)) {
            int r, c, a, b, len = read_ref(f + i, &r, &c, &a, &b);
            if (len) {
                double v;
                if (!cell_number(r, c, &v, st)) return 0;
                snprintf(num, sizeof num, "(%.17g)", v);
                if (!append(out, &k, n, num)) { st->err = ERR_STACK; return 0; }
                i += len;
                continue;
            }
        }
        if (k + 1 >= n) { st->err = ERR_STACK; return 0; }
        out[k++] = f[i++];
        out[k] = '\0';
    }
    return 1;
}

static int eval_cell(int r, int c, CwStatus *st)
{
    Cell *cell = &ss_cells[r][c];
    char text[CW_MAX_EXPR];
    CwStatus inner = { ERR_NONE, -1 };
    Value v;

    if (visit[r][c] == DONE) {
        if (cell->err != ERR_NONE) { st->err = cell->err; return 0; }
        return 1;
    }
    if (visit[r][c] == WORKING) { st->err = ERR_CIRCULAR; return 0; }   /* went round a circle */
    if (cell->kind != CELL_FORMULA) { visit[r][c] = DONE; return 1; }

    visit[r][c] = WORKING;
    if (expand(cell->text + 1, text, sizeof text, &inner)) {
        v = cw_evaluate(text, APP_CALCULATE, &inner);
        if (inner.err == ERR_NONE && !val_is_real(&v)) inner.err = ERR_MATH;
        if (inner.err == ERR_NONE) cell->value = val_to_double(&v);
    }
    cell->err = inner.err;
    visit[r][c] = DONE;
    if (inner.err != ERR_NONE) { st->err = inner.err; return 0; }
    return 1;
}

void ss_recalc(void)
{
    int r, c;
    memset(visit, 0, sizeof visit);
    for (r = 0; r < SS_ROWS; r++)
        for (c = 0; c < SS_COLS; c++) {
            CwStatus st = { ERR_NONE, -1 };
            eval_cell(r, c, &st);
        }
}

/* ---------------------------------------------------------------- editing */

int ss_set(int r, int c, const char *text, CwStatus *st)
{
    Cell *cell;
    st->err = ERR_NONE;
    if (r < 0 || r >= SS_ROWS || c < 0 || c >= SS_COLS) { st->err = ERR_RANGE; return 0; }
    cell = &ss_cells[r][c];
    while (*text == ' ') text++;
    if (strlen(text) >= SS_TEXT) { st->err = ERR_STACK; return 0; }
    if (*text == '\0') { memset(cell, 0, sizeof *cell); return 1; }
    if (*text == '=') {
        cell->kind = CELL_FORMULA;
        snprintf(cell->text, SS_TEXT, "%s", text);
        cell->err = ERR_NONE;
        return 1;
    }
    /* a constant: work it out once now, like the real calculator */
    {
        Value v = cw_evaluate(text, APP_CALCULATE, st);
        if (st->err != ERR_NONE) return 0;
        if (!val_is_real(&v)) { st->err = ERR_MATH; return 0; }
        cell->kind = CELL_NUMBER;
        cell->value = val_to_double(&v);
        cell->err = ERR_NONE;
        snprintf(cell->text, SS_TEXT, "%s", text);
    }
    return 1;
}

/* move the relative parts of every cell name by (dr, dc); $ parts stay */
int ss_shift_refs(const char *src, int dr, int dc, char *out, size_t n, CwStatus *st)
{
    size_t k = 0;
    int i = 0;
    out[0] = '\0';
    while (src[i]) {
        int r, c, ac, ar, len = ref_can_start(src, i) ? read_ref(src + i, &r, &c, &ac, &ar) : 0;
        if (len) {
            char ref[16];
            if (!ac) c += dc;
            if (!ar) r += dr;
            if (r < 0 || r >= SS_ROWS || c < 0 || c >= SS_COLS) { st->err = ERR_RANGE; return 0; }
            snprintf(ref, sizeof ref, "%s%c%s%d", ac ? "$" : "", 'A' + c, ar ? "$" : "", r + 1);
            if (!append(out, &k, n, ref)) { st->err = ERR_STACK; return 0; }
            i += len;
            continue;
        }
        if (k + 1 >= n) { st->err = ERR_STACK; return 0; }
        out[k++] = src[i++];
        out[k] = '\0';
    }
    return 1;
}

/* Fill Formula / Fill Value: the formula is written for the top-left cell
 * of the range; the other cells get it with their cell names moved. */
int ss_fill(const char *text, int r0, int c0, int r1, int c1, CwStatus *st)
{
    int r, c;
    char buf[SS_TEXT];
    st->err = ERR_NONE;
    if (r0 > r1) { int t = r0; r0 = r1; r1 = t; }
    if (c0 > c1) { int t = c0; c0 = c1; c1 = t; }
    if (r0 < 0 || c0 < 0 || r1 >= SS_ROWS || c1 >= SS_COLS) { st->err = ERR_RANGE; return 0; }
    for (r = r0; r <= r1; r++)
        for (c = c0; c <= c1; c++) {
            if (text[0] == '=') {
                if (!ss_shift_refs(text, r - r0, c - c0, buf, sizeof buf, st)) return 0;
            } else {
                snprintf(buf, sizeof buf, "%s", text);
            }
            if (!ss_set(r, c, buf, st)) return 0;
        }
    return 1;
}

/* Copy & Paste / Cut & Paste of one cell */
int ss_copy(int fr, int fc, int tr, int tc, int cut, CwStatus *st)
{
    char buf[SS_TEXT];
    Cell from;
    st->err = ERR_NONE;
    if (fr < 0 || fr >= SS_ROWS || fc < 0 || fc >= SS_COLS ||
        tr < 0 || tr >= SS_ROWS || tc < 0 || tc >= SS_COLS) { st->err = ERR_RANGE; return 0; }
    from = ss_cells[fr][fc];
    if (from.kind == CELL_FORMULA && !cut) {
        if (!ss_shift_refs(from.text, tr - fr, tc - fc, buf, sizeof buf, st)) return 0;
    } else {
        snprintf(buf, sizeof buf, "%s", from.text);
    }
    if (cut) memset(&ss_cells[fr][fc], 0, sizeof(Cell));
    if (from.kind == CELL_EMPTY) { memset(&ss_cells[tr][tc], 0, sizeof(Cell)); return 1; }
    return ss_set(tr, tc, buf, st);
}

void ss_clear(void) { memset(ss_cells, 0, sizeof ss_cells); }
