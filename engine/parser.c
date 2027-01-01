/*
 * parser.c - turns tokens into an answer.
 *
 * Step 1 (compile): the shunting-yard algorithm by Edsger Dijkstra.
 *   It reads the tokens left to right and uses an OPERATOR STACK to put
 *   them in postfix order (Reverse Polish Notation) in an OUTPUT QUEUE:
 *
 *        2 + 3 × 4      ->      2 3 4 × +
 *
 * Step 2 (run): the postfix queue is evaluated with a VALUE STACK:
 *   a number is pushed; an operator pops its operands and pushes the result.
 *
 * Operator priority follows the real calculator, highest first:
 *   ² ³ ⁻¹ ! %   →   ^   →   (-) √   →   implicit ×  (2π, 3x)
 *   →   nPr nCr ∠   →   × ÷   →   + −   →   and   →   or xor xnor
 * So 1÷2π means 1÷(2π), and -2² = -4, exactly like the calculator.
 */
#include "internal.h"
#include <math.h>
#include <string.h>
#include <stdlib.h>
#include <stdio.h>
#include <stdint.h>

Value  cw_vars[VAR_COUNT];
Value  cw_ans;
Matrix cw_mats[5];
Matrix cw_vcts[5];

static const char *VAR_NAMES[VAR_COUNT] = { "A", "B", "C", "D", "E", "F", "x", "y", "z" };
const char *cw_var_name(int i) { return (i >= 0 && i < VAR_COUNT) ? VAR_NAMES[i] : "?"; }

/* ================================================================ program */

#define MAX_BODIES 4
#define BODY_LEN   CW_MAX_EXPR

typedef struct {
    Token rpn[CW_MAX_TOKENS];       /* the output queue, in postfix order */
    int   count;
    char  bodies[MAX_BODIES][BODY_LEN];
    int   nbodies;
} Program;

/* ---------------------------------------------------------------- the stacks */

/* operator stack entry: a token plus, for "(", how many commas we saw */
typedef struct { Token tok; int commas; int empty; } OpEntry;

typedef struct { OpEntry items[CW_MAX_TOKENS]; int top; } OpStack;

static void ops_push(OpStack *s, OpEntry e) { s->items[s->top++] = e; }
static OpEntry ops_pop(OpStack *s)          { return s->items[--s->top]; }
static OpEntry *ops_peek(OpStack *s)        { return s->top ? &s->items[s->top - 1] : NULL; }

static int queue_push(Program *p, Token t, CwStatus *st)
{
    if (p->count >= CW_MAX_TOKENS) { st->err = ERR_STACK; return 0; }
    p->rpn[p->count++] = t;
    return 1;
}

/* ---------------------------------------------------------------- priorities */

static int priority(const Token *t)
{
    if (t->type == T_PREFIX) return 7;
    if (t->type != T_OP) return 0;
    switch (t->id) {
    case OP_OR: case OP_XOR: case OP_XNOR: return 1;
    case OP_AND:                           return 2;
    case OP_ADD: case OP_SUB:              return 3;
    case OP_MUL: case OP_DIV: case OP_DOT: return 4;
    case OP_NPR: case OP_NCR: case OP_ANGLE: return 5;
    case OP_IMPMUL:                        return 6;
    case OP_POW:                           return 8;
    }
    return 0;
}

static int right_assoc(const Token *t) { return t->type == T_OP && t->id == OP_POW; }

/* tokens that end a value (a number, a variable, a closing bracket ...) */
static int ends_value(TokType t)
{
    return t == T_NUM || t == T_VAR || t == T_ANS || t == T_MAT || t == T_VCT || t == T_CONST ||
           t == T_RAN || t == T_RPAREN || t == T_POSTFIX;
}

/* tokens that start a value */
static int starts_value(const Token *t)
{
    return t->type == T_NUM || t->type == T_VAR || t->type == T_ANS || t->type == T_MAT || t->type == T_VCT ||
           t->type == T_CONST || t->type == T_RAN || t->type == T_FUNC ||
           t->type == T_LPAREN || (t->type == T_PREFIX && t->id != PRE_NEG);
}

/* a decimal typed by the user is an exact fraction: 0.25 = 1/4 */
static int decimal_fraction(const char *text, int len, long long *num, long long *den)
{
    long long n = 0, d = 1;
    int i, digits = 0, after = 0;
    for (i = 0; i < len; i++) {
        char c = text[i];
        if (c == '.') { after = 1; continue; }
        if (c < '0' || c > '9') return 0;          /* has an exponent: skip */
        if (++digits > 15) return 0;
        n = n * 10 + (c - '0');
        if (after) d *= 10;
    }
    *num = n;
    *den = d;
    return 1;
}

/* ================================================================ compile */

static int finish_function(Program *p, OpStack *ops, OpEntry paren, CwStatus *st)
{
    OpEntry *f = ops_peek(ops);
    if (f && f->tok.type == T_FUNC) {
        const FuncInfo *info = NULL;
        int i, argc = paren.empty ? 0 : paren.commas + 1;
        OpEntry fe = ops_pop(ops);
        for (i = 0; cw_funcs[i].name; i++)
            if (cw_funcs[i].id == fe.tok.id) { info = &cw_funcs[i]; break; }
        if (!info || argc < info->min_args || argc > info->max_args) {
            st->err = ERR_ARGUMENT; st->pos = fe.tok.pos; return 0;
        }
        fe.tok.argc = argc;
        return queue_push(p, fe.tok, st);
    }
    if (paren.empty) { st->err = ERR_SYNTAX; st->pos = paren.tok.pos; return 0; }
    return 1;
}

static int compile(const char *src, CwApp app, Program *p, CwStatus *st)
{
    Token toks[CW_MAX_TOKENS + 1];
    OpStack ops;
    int n, i;
    TokType prev = T_END;          /* type of the previous token (T_END = start) */
    int prev_op = 1;               /* previous token was an operator / start     */

    memset(p, 0, sizeof *p);
    ops.top = 0;
    n = lex(src, app, toks, CW_MAX_TOKENS, st);
    if (n < 0) return 0;
    if (n == 0) { st->err = ERR_SYNTAX; st->pos = 0; return 0; }

    for (i = 0; i < n; i++) {
        Token t = toks[i];

        /* implicit multiplication: 2π, 3(4), x²y, 2sin(30) */
        if (ends_value(prev) && starts_value(&t)) {
            Token mul;
            if (prev == T_NUM && t.type == T_NUM) { st->err = ERR_SYNTAX; st->pos = t.pos; return 0; }
            memset(&mul, 0, sizeof mul);
            mul.type = T_OP; mul.id = OP_IMPMUL; mul.pos = t.pos;
            while (ops.top && (ops_peek(&ops)->tok.type == T_OP || ops_peek(&ops)->tok.type == T_PREFIX) &&
                   priority(&ops_peek(&ops)->tok) > priority(&mul)) {
                if (!queue_push(p, ops_pop(&ops).tok, st)) return 0;
            }
            ops_push(&ops, (OpEntry){ mul, 0, 0 });
            prev_op = 1;
        }

        /* a minus at the start or after an operator is the (-) sign */
        if (t.type == T_OP && (t.id == OP_SUB || t.id == OP_ADD) && prev_op) {
            if (t.id == OP_ADD) { prev = T_OP; continue; }    /* unary + does nothing */
            t.type = T_PREFIX; t.id = PRE_NEG;
        }

        switch (t.type) {
        case T_NUM: case T_VAR: case T_ANS: case T_MAT: case T_VCT: case T_CONST: case T_RAN:
            if (t.type == T_MAT && app != APP_MATRIX) { st->err = ERR_SYNTAX; st->pos = t.pos; return 0; }
            if (t.type == T_VCT && app != APP_VECTOR) { st->err = ERR_SYNTAX; st->pos = t.pos; return 0; }
            if (t.type == T_NUM && app != APP_BASEN)
                decimal_fraction(src + t.pos, t.len, &t.fnum, &t.fden);
            if (!queue_push(p, t, st)) return 0;
            prev_op = 0;
            break;

        case T_POSTFIX:
            if (prev_op) { st->err = ERR_SYNTAX; st->pos = t.pos; return 0; }
            /* postfix operators bind tightest, so they go straight to the queue */
            if (!queue_push(p, t, st)) return 0;
            prev_op = 0;
            break;

        case T_PREFIX:
            ops_push(&ops, (OpEntry){ t, 0, 0 });
            prev_op = 1;
            break;

        case T_FUNC:
            if (toks[i + 1].type != T_LPAREN) { st->err = ERR_SYNTAX; st->pos = toks[i + 1].pos; return 0; }
            ops_push(&ops, (OpEntry){ t, 0, 0 });
            /* ∫(body, a, b), d/dx(body, a), Σ(body, a, b): keep the body as text */
            {
                int k, depth = 0, lazy = 0;
                for (k = 0; cw_funcs[k].name; k++)
                    if (cw_funcs[k].id == t.id) { lazy = cw_funcs[k].lazy; break; }
                if (lazy) {
                    int start = i + 2, end = -1, len;
                    OpEntry paren;
                    Token placeholder;
                    for (k = start; k < n; k++) {
                        if (toks[k].type == T_LPAREN) depth++;
                        else if (toks[k].type == T_RPAREN) { if (depth == 0) break; depth--; }
                        else if (toks[k].type == T_COMMA && depth == 0) { end = k; break; }
                    }
                    if (end < 0 || end == start) { st->err = ERR_ARGUMENT; st->pos = t.pos; return 0; }
                    if (p->nbodies >= MAX_BODIES) { st->err = ERR_STACK; st->pos = t.pos; return 0; }
                    len = toks[end].pos - toks[start].pos;
                    if (len >= BODY_LEN) { st->err = ERR_STACK; st->pos = t.pos; return 0; }
                    memcpy(p->bodies[p->nbodies], src + toks[start].pos, len);
                    p->bodies[p->nbodies][len] = '\0';
                    ops_peek(&ops)->tok.body = p->nbodies++;
                    /* push "(" and a placeholder for the body, then continue at the comma */
                    paren.tok = toks[i + 1]; paren.commas = 0; paren.empty = 0;
                    ops_push(&ops, paren);
                    memset(&placeholder, 0, sizeof placeholder);
                    placeholder.type = T_NUM;
                    if (!queue_push(p, placeholder, st)) return 0;
                    i = end - 1;               /* the loop moves on to the comma */
                    prev = T_NUM; prev_op = 0;
                    continue;
                }
            }
            prev_op = 1;
            break;

        case T_LPAREN:
            ops_push(&ops, (OpEntry){ t, 0, 1 });
            prev_op = 1;
            break;

        case T_COMMA: {
            OpEntry *top;
            while ((top = ops_peek(&ops)) && top->tok.type != T_LPAREN)
                if (!queue_push(p, ops_pop(&ops).tok, st)) return 0;
            if (!top || prev_op) { st->err = ERR_SYNTAX; st->pos = t.pos; return 0; }
            top->commas++;
            prev_op = 1;
            break;
        }

        case T_RPAREN: {
            OpEntry *top, paren;
            while ((top = ops_peek(&ops)) && top->tok.type != T_LPAREN)
                if (!queue_push(p, ops_pop(&ops).tok, st)) return 0;
            if (!top) { st->err = ERR_SYNTAX; st->pos = t.pos; return 0; }
            if (prev_op && !top->empty) { st->err = ERR_SYNTAX; st->pos = t.pos; return 0; }
            paren = ops_pop(&ops);
            if (!finish_function(p, &ops, paren, st)) return 0;
            prev_op = 0;
            break;
        }

        case T_OP: {
            OpEntry *top;
            if (prev_op) { st->err = ERR_SYNTAX; st->pos = t.pos; return 0; }
            while ((top = ops_peek(&ops)) && (top->tok.type == T_OP || top->tok.type == T_PREFIX) &&
                   (priority(&top->tok) > priority(&t) ||
                    (priority(&top->tok) == priority(&t) && !right_assoc(&t)))) {
                if (!queue_push(p, ops_pop(&ops).tok, st)) return 0;
            }
            ops_push(&ops, (OpEntry){ t, 0, 0 });
            prev_op = 1;
            break;
        }

        case T_EQUALS:
        default:
            st->err = ERR_SYNTAX; st->pos = t.pos;
            return 0;
        }

        /* mark that the "(" on the stack now has something inside it */
        if (t.type != T_LPAREN && ops.top) {
            int k;
            for (k = ops.top - 1; k >= 0; k--)
                if (ops.items[k].tok.type == T_LPAREN) { ops.items[k].empty = 0; break; }
        }
        prev = t.type;
    }

    if (prev_op) { st->err = ERR_SYNTAX; st->pos = (int)strlen(src); return 0; }

    /* like the real calculator, missing ")" at the end are closed automatically */
    while (ops.top) {
        OpEntry e = ops_pop(&ops);
        if (e.tok.type == T_LPAREN) {
            if (!finish_function(p, &ops, e, st)) return 0;
        } else if (e.tok.type == T_FUNC) {
            st->err = ERR_SYNTAX; st->pos = e.tok.pos; return 0;
        } else if (!queue_push(p, e.tok, st)) {
            return 0;
        }
    }
    return 1;
}

/* ================================================================ run */

static double to_radians(double x)
{
    if (cw_settings.angle == ANG_DEG) return x * M_PI / 180.0;
    if (cw_settings.angle == ANG_GRA) return x * M_PI / 200.0;
    return x;
}

static double from_radians(double x)
{
    if (cw_settings.angle == ANG_DEG) return x * 180.0 / M_PI;
    if (cw_settings.angle == ANG_GRA) return x * 200.0 / M_PI;
    return x;
}

/* angle in degrees (whatever the unit), used to make sin 180° exactly 0 */
static double in_degrees(double x)
{
    if (cw_settings.angle == ANG_DEG) return x;
    if (cw_settings.angle == ANG_GRA) return x * 0.9;
    return x * 180.0 / M_PI;
}

static double snap(double r) { return fabs(r) < 1e-14 ? 0.0 : r; }

static double trig(int f, double x, CwStatus *st)
{
    double d = fmod(in_degrees(x), 360.0);
    int exact_deg = cw_settings.angle != ANG_RAD;
    if (fabs(x) > 1e10) { st->err = ERR_MATH; return 0; }
    if (exact_deg && fmod(d, 90.0) == 0.0) {
        int q = (int)(((long long)(d / 90.0) % 4 + 4) % 4);   /* quarter turns */
        static const double S[4] = { 0, 1, 0, -1 }, C[4] = { 1, 0, -1, 0 };
        if (f == F_SIN) return S[q];
        if (f == F_COS) return C[q];
        if (q % 2) { st->err = ERR_MATH; return 0; }          /* tan 90° */
        return 0.0;
    }
    if (f == F_SIN) return snap(sin(to_radians(x)));
    if (f == F_COS) return snap(cos(to_radians(x)));
    return snap(tan(to_radians(x)));
}

static int need_real(const Value *v, CwStatus *st)
{
    if (v->kind != VAL_NUM || v->z.im != 0.0) { st->err = ERR_MATH; return 0; }
    return 1;
}

static int need_int(const Value *v, CwStatus *st)
{
    if (!need_real(v, st)) return 0;
    if (v->z.re != floor(v->z.re) || fabs(v->z.re) > 1e15) { st->err = ERR_MATH; return 0; }
    return 1;
}

/* exact square / cube root of a fraction when possible: √(9/4) = 3/2 */
static int exact_root(const Value *v, int k, Value *out)
{
    long long a, b;
    if (!v->exact || v->num < 0) return 0;
    a = (long long)llround(pow((double)v->num, 1.0 / k));
    b = (long long)llround(pow((double)v->den, 1.0 / k));
    if (k == 2 ? (a * a == v->num && b * b == v->den)
               : (a * a * a == v->num && b * b * b == v->den)) {
        *out = val_frac(a, b);
        return 1;
    }
    return 0;
}

static double rnd_display(double x)
{
    char buf[CW_TEXT];
    int sig = 10;
    if (cw_settings.numfmt == FMT_FIX) {
        double k = pow(10, cw_settings.digits);
        return round(x * k) / k;
    }
    if (cw_settings.numfmt == FMT_SCI && cw_settings.digits > 0) sig = cw_settings.digits;
    snprintf(buf, sizeof buf, "%.*e", sig - 1, x);
    return atof(buf);
}

/* the Pol( and Rec( answers have two parts; the second goes to y */
int cw_pair_result = 0;
double cw_pair_a, cw_pair_b;

static Value call_function(const Program *p, const Token *f, Value *args, CwApp app, CwStatus *st)
{
    Value a = args[0];
    double x = a.z.re;
    int ok = 1;

    switch (f->id) {
    case F_SIN: case F_COS: case F_TAN:
        if (!need_real(&a, st)) return a;
        return val_real(trig(f->id, x, st));

    case F_ASIN: case F_ACOS:
        if (!need_real(&a, st)) return a;
        if (x < -1 || x > 1) { st->err = ERR_MATH; return a; }
        return val_real(snap(from_radians(f->id == F_ASIN ? asin(x) : acos(x))));
    case F_ATAN:
        if (!need_real(&a, st)) return a;
        return val_real(snap(from_radians(atan(x))));

    case F_SINH:  if (!need_real(&a, st)) return a; return val_real(sinh(x));
    case F_COSH:  if (!need_real(&a, st)) return a; return val_real(cosh(x));
    case F_TANH:  if (!need_real(&a, st)) return a; return val_real(tanh(x));
    case F_ASINH: if (!need_real(&a, st)) return a; return val_real(asinh(x));
    case F_ACOSH:
        if (!need_real(&a, st)) return a;
        if (x < 1) { st->err = ERR_MATH; return a; }
        return val_real(acosh(x));
    case F_ATANH:
        if (!need_real(&a, st)) return a;
        if (x <= -1 || x >= 1) { st->err = ERR_MATH; return a; }
        return val_real(atanh(x));

    case F_LOG:
        if (f->argc == 2) {             /* log(base, x) */
            double base = x, v = args[1].z.re, r;
            if (!need_real(&a, st) || !need_real(&args[1], st)) return a;
            if (base <= 0 || base == 1 || v <= 0) { st->err = ERR_MATH; return a; }
            r = log(v) / log(base);
            if (fabs(r - round(r)) < 1e-13) r = round(r);
            return val_real(r);
        }
        /* fall through */
    case F_LN: {
        if (app == APP_COMPLEX && (a.z.im != 0 || x < 0)) {
            Cplx r = c_ln(a.z, &ok);
            if (!ok) { st->err = ERR_MATH; return a; }
            if (f->id == F_LOG) { r.re /= log(10.0); r.im /= log(10.0); }
            return val_cplx(r.re, r.im);
        }
        if (!need_real(&a, st)) return a;
        if (x <= 0) { st->err = ERR_MATH; return a; }
        if (f->id == F_LOG) {
            double r = log10(x);
            if (fabs(r - round(r)) < 1e-13) r = round(r);
            return val_real(r);
        }
        return val_real(log(x));
    }

    case F_SQRT: {
        Value r;
        if (a.kind != VAL_NUM) { st->err = ERR_MATH; return a; }
        if (exact_root(&a, 2, &r)) return r;
        if (a.z.im != 0 || x < 0) {
            Cplx c;
            if (app != APP_COMPLEX) { st->err = ERR_MATH; return a; }
            c = c_sqrt(a.z);
            return val_cplx(c.re, c.im);
        }
        return val_real(sqrt(x));
    }
    case F_CBRT: {
        Value r, neg;
        if (!need_real(&a, st)) return a;
        if (exact_root(&a, 3, &r)) return r;
        neg = val_neg(a);
        if (x < 0 && exact_root(&neg, 3, &r)) return val_neg(r);
        return val_real(cbrt(x));
    }
    case F_ROOT: {                       /* root(n, x): n-th root of x */
        Value inv;
        CwStatus tmp = { ERR_NONE, -1 };
        if (!need_real(&a, st) || !need_real(&args[1], st)) return a;
        if (x == 0) { st->err = ERR_MATH; return a; }
        inv = val_div(val_real(1), a, &tmp);
        return val_pow(args[1], inv, st);
    }

    case F_ABS:
        if (a.kind == VAL_VEC) return val_real(vec_norm(&a.m));     /* |VctA| = length */
        if (a.kind == VAL_MAT) {                                     /* Abs(MatA): each cell */
            Matrix m = a.m;
            int r, c;
            for (r = 0; r < m.rows; r++)
                for (c = 0; c < m.cols; c++) m.a[r][c] = fabs(m.a[r][c]);
            return val_matrix(&m);
        }
        if (a.z.im != 0) return val_real(c_abs(a.z));
        if (a.exact) return val_frac(llabs(a.num), a.den);
        return val_real(fabs(x));

    case F_INT:  if (!need_real(&a, st)) return a; return val_real(trunc(x));
    case F_INTG: if (!need_real(&a, st)) return a; return val_real(floor(x));
    case F_RND:  if (!need_real(&a, st)) return a; return val_real(rnd_display(x));

    case F_GCD: case F_LCM: {
        long long u, v, r;
        if (!need_int(&a, st) || !need_int(&args[1], st)) return a;
        u = llabs((long long)x); v = llabs((long long)args[1].z.re);
        if (f->id == F_GCD) return val_real((double)num_gcd(u, v));
        r = num_lcm(u, v, &ok);
        if (!ok) { st->err = ERR_MATH; return a; }
        return val_real((double)r);
    }

    case F_RANINT: {
        double lo = x, hi = args[1].z.re;
        if (!need_int(&a, st) || !need_int(&args[1], st)) return a;
        if (lo >= hi || hi - lo > 1e10) { st->err = ERR_MATH; return a; }
        return val_real(lo + floor((double)rand() / ((double)RAND_MAX + 1.0) * (hi - lo + 1)));
    }

    case F_POL: case F_REC: {
        double u = x, v = args[1].z.re;
        if (!need_real(&a, st) || !need_real(&args[1], st)) return a;
        if (f->id == F_POL) {
            if (u == 0 && v == 0) { st->err = ERR_MATH; return a; }
            cw_pair_a = hypot(u, v);
            cw_pair_b = snap(from_radians(atan2(v, u)));
        } else {
            cw_pair_a = u * cos(to_radians(v));
            cw_pair_b = u * sin(to_radians(v));
            if (cw_settings.angle != ANG_RAD) {
                cw_pair_a = u * trig(F_COS, v, st);
                cw_pair_b = u * trig(F_SIN, v, st);
            }
        }
        cw_pair_result = f->id;
        cw_vars[VAR_X] = val_real(cw_pair_a);
        cw_vars[VAR_Y] = val_real(cw_pair_b);
        return val_real(cw_pair_a);
    }

    case F_INTEGRAL: {
        double lo, hi, r;
        if (!need_real(&args[1], st) || !need_real(&args[2], st)) return a;
        lo = args[1].z.re; hi = args[2].z.re;
        r = num_integrate(p->bodies[f->body], lo, hi, st);
        return val_real(r);
    }
    case F_DERIV: {
        if (!need_real(&args[1], st)) return a;
        return val_real(num_derivative(p->bodies[f->body], args[1].z.re, st));
    }
    case F_SUM: {
        if (!need_int(&args[1], st) || !need_int(&args[2], st)) return a;
        return num_sum(p->bodies[f->body], args[1].z.re, args[2].z.re, st);
    }

    case F_DET: {
        double d;
        if (a.kind != VAL_MAT) { st->err = ERR_MATH; return a; }
        if (!mat_det(&a.m, &d)) { st->err = ERR_DIMENSION; return a; }
        if (fabs(d - round(d)) < 1e-9 * fmax(1.0, fabs(d))) d = round(d);
        return val_real(d);
    }
    case F_TRN: {
        Matrix m;
        if (a.kind != VAL_MAT) { st->err = ERR_MATH; return a; }
        mat_transpose(&a.m, &m);
        return val_matrix(&m);
    }
    case F_IDENTITY: {
        Matrix m;
        if (!need_int(&a, st)) return a;
        if (x < 1 || x > CW_MAT_MAX) { st->err = ERR_DIMENSION; return a; }
        mat_identity((int)x, &m);
        return val_matrix(&m);
    }

    case F_REF: case F_RREF: {
        Matrix m;
        if (a.kind != VAL_MAT) { st->err = ERR_MATH; return a; }
        mat_ref(&a.m, &m, f->id == F_RREF);
        return val_matrix(&m);
    }
    case F_RANK:
        if (a.kind != VAL_MAT) { st->err = ERR_MATH; return a; }
        return val_real(mat_rank(&a.m));
    case F_TRACE: {
        double tr;
        if (a.kind != VAL_MAT) { st->err = ERR_MATH; return a; }
        if (!mat_trace(&a.m, &tr)) { st->err = ERR_DIMENSION; return a; }
        return val_real(tr);
    }
    case F_ANGLE: {
        double r;
        if (a.kind != VAL_VEC || args[1].kind != VAL_VEC) { st->err = ERR_MATH; return a; }
        if (args[0].m.cols != args[1].m.cols) { st->err = ERR_DIMENSION; return a; }
        if (!vec_angle(&args[0].m, &args[1].m, &r)) { st->err = ERR_MATH; return a; }
        r = from_radians(r);
        if (fabs(r - round(r)) < 1e-9) r = round(r);
        return val_real(r);
    }
    case F_UNITV: {
        Matrix m;
        if (a.kind != VAL_VEC) { st->err = ERR_MATH; return a; }
        if (!vec_unit(&a.m, &m)) { st->err = ERR_MATH; return a; }
        return val_vector(&m);
    }

    case F_CONJ: return val_cplx(a.z.re, -a.z.im);
    case F_ARG:  return val_real(snap(from_radians(c_arg(a.z))));
    case F_REP:  return val_real(a.z.re);
    case F_IMP:  return val_real(a.z.im);

    case F_NOT: case F_NEGATE: {
        long long v;
        if (!basen_check(x, &v)) { st->err = ERR_MATH; return a; }
        if (f->id == F_NOT) return val_real((double)(int32_t)~(uint32_t)v);
        if (v == INT32_MIN) { st->err = ERR_MATH; return a; }
        return val_real((double)(-v));
    }
    }
    st->err = ERR_SYNTAX;
    return a;
}

static Value postfix(const Token *t, Value a, CwStatus *st)
{
    switch (t->id) {
    case POST_SQUARE:  return val_pow(a, val_real(2), st);
    case POST_CUBE:    return val_pow(a, val_real(3), st);
    case POST_INVERSE:
        if (a.kind == VAL_MAT) {
            Matrix m;
            if (!mat_inverse(&a.m, &m)) { st->err = ERR_MATH; return a; }
            return val_matrix(&m);
        }
        return val_div(val_real(1), a, st);
    case POST_FACT: {
        int ok = 1;
        double r;
        if (!need_int(&a, st)) return a;
        r = num_factorial(a.z.re, &ok);
        if (!ok) { st->err = ERR_MATH; return a; }
        return val_real(r);
    }
    case POST_PERCENT: return val_div(a, val_real(100), st);
    case POST_CONVERT: {
        double r;
        if (!need_real(&a, st)) return a;
        if (!unit_convert(a.z.re, t->u_from, t->u_to, &r)) { st->err = ERR_MATH; return a; }
        return val_real(r);
    }
    case POST_DEGREE:
        if (!need_real(&a, st)) return a;
        if (cw_settings.angle == ANG_RAD) return val_real(a.z.re * M_PI / 180.0);
        if (cw_settings.angle == ANG_GRA) return val_div(val_mul(a, val_real(10), st), val_real(9), st);
        return a;
    }
    st->err = ERR_SYNTAX;
    return a;
}

/* Base-N: whole numbers only, and the answer must fit in 32 bits */
static Value basen_op(int op, Value a, Value b, CwStatus *st)
{
    long long u, v, r = 0;
    if (!basen_check(a.z.re, &u) || !basen_check(b.z.re, &v)) { st->err = ERR_MATH; return a; }
    switch (op) {
    case OP_ADD: r = u + v; break;
    case OP_SUB: r = u - v; break;
    case OP_MUL: case OP_IMPMUL: r = u * v; break;
    case OP_DIV:
        if (v == 0) { st->err = ERR_MATH; return a; }
        r = u / v;                       /* whole-number division */
        break;
    case OP_AND:  r = (int32_t)((uint32_t)u & (uint32_t)v); break;
    case OP_OR:   r = (int32_t)((uint32_t)u | (uint32_t)v); break;
    case OP_XOR:  r = (int32_t)((uint32_t)u ^ (uint32_t)v); break;
    case OP_XNOR: r = (int32_t)~((uint32_t)u ^ (uint32_t)v); break;
    default: st->err = ERR_SYNTAX; return a;
    }
    if (r > INT32_MAX || r < INT32_MIN) { st->err = ERR_MATH; return a; }
    return val_real((double)r);
}

static Value binary(int op, Value a, Value b, CwApp app, CwStatus *st)
{
    int ok = 1;
    if (app == APP_BASEN) return basen_op(op, a, b, st);
    switch (op) {
    case OP_ADD: return val_add(a, b, st);
    case OP_SUB: return val_sub(a, b, st);
    case OP_MUL: case OP_IMPMUL: return val_mul(a, b, st);
    case OP_DIV: return val_div(a, b, st);
    case OP_POW: return val_pow(a, b, st);
    case OP_NPR: case OP_NCR: {
        double r;
        if (!need_int(&a, st) || !need_int(&b, st)) return a;
        r = op == OP_NPR ? num_npr(a.z.re, b.z.re, &ok) : num_ncr(a.z.re, b.z.re, &ok);
        if (!ok) { st->err = ERR_MATH; return a; }
        return val_real(r);
    }
    case OP_ANGLE: {                     /* r∠θ */
        double r = a.z.re, t = b.z.re;
        if (app != APP_COMPLEX || !need_real(&a, st) || !need_real(&b, st)) { st->err = ERR_SYNTAX; return a; }
        if (cw_settings.angle != ANG_RAD)
            return val_cplx(r * trig(F_COS, t, st), r * trig(F_SIN, t, st));
        return val_cplx(snap(r * cos(t)), snap(r * sin(t)));
    }
    case OP_DOT: {                       /* VctA • VctB */
        double d;
        if (a.kind != VAL_VEC || b.kind != VAL_VEC) { st->err = ERR_SYNTAX; return a; }
        if (!vec_dot(&a.m, &b.m, &d)) { st->err = ERR_DIMENSION; return a; }
        return val_real(d);
    }
    case OP_AND: case OP_OR: case OP_XOR: case OP_XNOR:
        st->err = ERR_SYNTAX;
        return a;
    }
    st->err = ERR_SYNTAX;
    return a;
}

static Value run(const Program *p, CwApp app, CwStatus *st)
{
    Value stack[CW_MAX_TOKENS];
    int top = 0, i;

    for (i = 0; i < p->count && st->err == ERR_NONE; i++) {
        const Token *t = &p->rpn[i];
        Value v;
        switch (t->type) {
        case T_NUM:
            /* a typed decimal is exact: 0.25 is 1/4 */
            v = t->fden > 1 ? val_frac(t->fnum, t->fden) : val_real(t->num);
            stack[top++] = v;
            break;
        case T_VAR:   stack[top++] = cw_vars[t->id]; break;
        case T_ANS:   stack[top++] = cw_ans; break;
        case T_MAT:
            if (cw_mats[t->id].rows == 0) { st->err = ERR_DIMENSION; st->pos = t->pos; break; }
            stack[top++] = val_matrix(&cw_mats[t->id]);
            break;
        case T_VCT:
            if (cw_vcts[t->id].cols == 0) { st->err = ERR_DIMENSION; st->pos = t->pos; break; }
            stack[top++] = val_vector(&cw_vcts[t->id]);
            break;
        case T_RAN:
            stack[top++] = val_real(floor((double)rand() / ((double)RAND_MAX + 1.0) * 1000.0) / 1000.0);
            break;
        case T_CONST:
            if (t->id == CONST_PI)      stack[top++] = val_real(M_PI);
            else if (t->id == CONST_E)  stack[top++] = val_real(M_E);
            else if (t->id == CONST_I)  stack[top++] = val_cplx(0, 1);
            else                        stack[top++] = val_real(cw_consts[t->id].value);
            break;
        case T_PREFIX:
            if (top < 1) { st->err = ERR_SYNTAX; break; }
            if (t->id == PRE_NEG) {
                if (app == APP_BASEN) {
                    Value zero = val_real(0);
                    stack[top - 1] = basen_op(OP_SUB, zero, stack[top - 1], st);
                } else {
                    stack[top - 1] = val_neg(stack[top - 1]);
                }
            } else {
                Token f = *t;
                f.type = T_FUNC; f.id = (t->id == PRE_SQRT) ? F_SQRT : F_CBRT; f.argc = 1;
                stack[top - 1] = call_function(p, &f, &stack[top - 1], app, st);
            }
            break;
        case T_POSTFIX:
            if (top < 1) { st->err = ERR_SYNTAX; break; }
            if (app == APP_BASEN) { st->err = ERR_SYNTAX; break; }
            stack[top - 1] = postfix(t, stack[top - 1], st);
            break;
        case T_OP:
            if (top < 2) { st->err = ERR_SYNTAX; break; }
            if (app == APP_BASEN && t->id == OP_POW) { st->err = ERR_SYNTAX; break; }
            stack[top - 2] = binary(t->id, stack[top - 2], stack[top - 1], app, st);
            top--;
            break;
        case T_FUNC:
            if (top < t->argc) { st->err = ERR_SYNTAX; break; }
            top -= t->argc;
            stack[top] = call_function(p, t, &stack[top], app, st);
            top++;
            break;
        default:
            st->err = ERR_SYNTAX;
        }
        if (st->err != ERR_NONE && st->pos < 0) st->pos = t->pos;
    }
    if (st->err == ERR_NONE && top != 1) st->err = ERR_SYNTAX;
    if (st->err != ERR_NONE) return val_real(0);
    return stack[0];
}

static int eval_depth = 0;

static Value evaluate(const char *src, CwApp app, CwStatus *st)
{
    static Program progs[4];
    Program *p;
    Value r;

    st->err = ERR_NONE;
    st->pos = -1;
    if (eval_depth >= 3) { st->err = ERR_STACK; return val_real(0); }
    if (strlen(src) >= CW_MAX_EXPR) { st->err = ERR_STACK; return val_real(0); }
    p = &progs[eval_depth];
    if (!compile(src, app, p, st)) return val_real(0);

    eval_depth++;
    r = run(p, app, st);
    eval_depth--;
    if (st->err != ERR_NONE) return r;

    /* a real-number app can't show a complex answer */
    if (r.kind == VAL_NUM && r.z.im != 0.0 && app != APP_COMPLEX) {
        if (fabs(r.z.im) < 1e-12 * fmax(1.0, fabs(r.z.re))) r = val_real(r.z.re);
        else { st->err = ERR_MATH; return r; }
    }
    if (r.kind == VAL_NUM && (!isfinite(r.z.re) || !isfinite(r.z.im) || fabs(r.z.re) >= 1e100)) {
        st->err = ERR_MATH;
    }
    if (r.kind == VAL_MAT && app != APP_MATRIX) st->err = ERR_SYNTAX;
    if (r.kind == VAL_VEC && app != APP_VECTOR) st->err = ERR_SYNTAX;
    return r;
}

Value cw_evaluate(const char *src, CwApp app, CwStatus *st)
{
    cw_pair_result = 0;
    return evaluate(src, app, st);
}

/* evaluate `body` with one variable temporarily set (∫, d/dx, Σ, SOLVE) */
Value eval_with_var(const char *body, int var, double value, CwStatus *st)
{
    Value saved = cw_vars[var], r;
    cw_vars[var] = val_real(value);
    r = evaluate(body, APP_CALCULATE, st);
    cw_vars[var] = saved;
    return r;
}

/* which variables does an expression use? (CALC asks for each of them) */
int cw_vars_used(const char *src, int used[VAR_COUNT])
{
    Token toks[CW_MAX_TOKENS + 1];
    CwStatus st = { ERR_NONE, -1 };
    int n, i, count = 0;
    memset(used, 0, sizeof(int) * VAR_COUNT);
    n = lex(src, APP_CALCULATE, toks, CW_MAX_TOKENS, &st);
    for (i = 0; i < n; i++) {
        if (toks[i].type == T_VAR && !used[toks[i].id]) { used[toks[i].id] = 1; count++; }
    }
    return count;
}

void cw_reset(void)
{
    int i;
    for (i = 0; i < VAR_COUNT; i++) cw_vars[i] = val_real(0);
    cw_ans = val_real(0);
    memset(cw_mats, 0, sizeof cw_mats);
    memset(cw_vcts, 0, sizeof cw_vcts);
    hist_clear();
}
