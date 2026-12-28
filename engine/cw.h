/*
 * cw.h - Shafin CW184 calculator engine (C99)
 *
 * One engine, two front ends:
 *   - cli/main.c      : terminal version
 *   - engine/api.c    : WebAssembly bridge for the web version
 *
 * Every app of the calculator lives in its own .c file:
 *   lexer.c     text  -> tokens
 *   parser.c    tokens -> postfix (shunting-yard, uses a stack and a queue) -> value
 *   value.c     numbers: exact fractions, real and complex numbers, formatting
 *   numeric.c   integration, differentiation, sum, SOLVE, primes, gcd, nPr, nCr
 *   equation.c  simultaneous equations and polynomials
 *   stats.c     1-variable and 2-variable statistics, regression, merge sort
 *   matrix.c    matrix arithmetic, determinant, inverse
 *   basen.c     binary / octal / decimal / hexadecimal and logic operations
 *   history.c   calculation history (doubly linked list)
 */
#ifndef CW_H
#define CW_H

#include <stddef.h>

/* strict C99 compilers (MinGW in Code::Blocks) don't define these */
#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif
#ifndef M_E
#define M_E  2.71828182845904523536
#endif

/* ------------------------------------------------------------------ limits */
#define CW_MAX_TOKENS   256     /* longest expression, in tokens            */
#define CW_MAX_EXPR     512     /* longest expression, in characters        */
#define CW_MAT_MAX      4       /* matrices up to 4 x 4, like the real one  */
#define CW_STAT_MAX     160     /* statistics rows                          */
#define CW_HISTORY_MAX  30      /* how many past calculations are kept      */
#define CW_TEXT         160     /* size of a formatted result string        */

/* ------------------------------------------------------------------ numbers */
typedef struct { double re, im; } Cplx;

typedef struct {
    int rows, cols;
    double a[CW_MAT_MAX][CW_MAT_MAX];
} Matrix;

typedef enum { VAL_NUM, VAL_MAT } ValKind;

/* A calculator value. Numbers keep an exact fraction num/den while they can,
 * so 1/2 + 1/3 shows 5/6 instead of 0.8333333333. */
typedef struct {
    ValKind kind;
    Cplx    z;          /* the number (im = 0 for real numbers)   */
    int     exact;      /* 1 if num/den is the exact real value   */
    long long num, den; /* the exact fraction (den > 0)           */
    Matrix  m;          /* used when kind == VAL_MAT              */
} Value;

/* ------------------------------------------------------------------ apps */
typedef enum {
    APP_CALCULATE = 0,
    APP_COMPLEX   = 1,
    APP_BASEN     = 2,
    APP_MATRIX    = 3
} CwApp;

typedef enum { ANG_DEG = 0, ANG_RAD = 1, ANG_GRA = 2 } AngleUnit;
typedef enum { FMT_NORM = 0, FMT_FIX = 1, FMT_SCI = 2 } NumFormat;

typedef struct {
    AngleUnit angle;     /* Deg / Rad / Gra                          */
    NumFormat numfmt;    /* Norm / Fix / Sci                         */
    int digits;          /* Fix: decimals (0-9), Sci: digits (1-10)  */
    int mixed;           /* fraction results: 0 improper, 1 mixed    */
    int polar;           /* complex results: 0 a+bi, 1 r∠θ           */
    int base;            /* Base-N: 2, 8, 10 or 16                   */
} Settings;

extern Settings cw_settings;

/* ------------------------------------------------------------------ errors */
typedef enum {
    ERR_NONE = 0,
    ERR_SYNTAX,         /* "Syntax ERROR"   : the expression is not valid    */
    ERR_MATH,           /* "Math ERROR"     : e.g. division by zero, log(-1) */
    ERR_STACK,          /* "Stack ERROR"    : expression too long or nested  */
    ERR_DIMENSION,      /* "Dimension ERROR": matrix sizes don't match       */
    ERR_ARGUMENT,       /* "Argument ERROR" : wrong number of arguments      */
    ERR_CANT_SOLVE,     /* "Can't Solve"    : SOLVE found no answer          */
    ERR_TIME            /* "Time Out"       : too many steps                 */
} CwError;

typedef struct {
    CwError err;
    int     pos;        /* character position of the error, or -1  */
} CwStatus;

const char *cw_error_text(CwError e);

/* ------------------------------------------------------------------ value.c */
Value  val_real(double x);
Value  val_frac(long long num, long long den);   /* exact fraction       */
Value  val_cplx(double re, double im);
Value  val_matrix(const Matrix *m);
int    val_is_real(const Value *v);
double val_to_double(const Value *v);

Value  val_add(Value a, Value b, CwStatus *st);
Value  val_sub(Value a, Value b, CwStatus *st);
Value  val_mul(Value a, Value b, CwStatus *st);
Value  val_div(Value a, Value b, CwStatus *st);
Value  val_pow(Value a, Value b, CwStatus *st);
Value  val_neg(Value a);

Cplx   c_add(Cplx a, Cplx b);
Cplx   c_sub(Cplx a, Cplx b);
Cplx   c_mul(Cplx a, Cplx b);
Cplx   c_div(Cplx a, Cplx b, int *ok);
Cplx   c_pow(Cplx a, Cplx b, int *ok);
Cplx   c_sqrt(Cplx a);
Cplx   c_exp(Cplx a);
Cplx   c_ln(Cplx a, int *ok);
double c_abs(Cplx a);
double c_arg(Cplx a);

/* Result formats (the FORMAT key) */
typedef enum {
    OUT_STANDARD = 0,   /* fraction when exact, otherwise decimal  */
    OUT_DECIMAL,
    OUT_IMPROPER,       /* 7/2                                     */
    OUT_MIXED,          /* 3 1/2                                   */
    OUT_ENG,            /* engineering: exponent is a multiple of 3 */
    OUT_PRIME,          /* prime factorization: 2²×3×5             */
    OUT_DMS,            /* degrees, minutes, seconds: 12°30'0"     */
    OUT_RECT,           /* complex as a+bi                         */
    OUT_POLAR           /* complex as r∠θ                          */
} OutFormat;

void   fmt_real(double x, char *out, size_t n);          /* uses cw_settings */
int    fmt_value(const Value *v, OutFormat f, char *out, size_t n, CwStatus *st);
int    to_fraction(double x, long long *num, long long *den);  /* decimal -> fraction */

/* ------------------------------------------------------------------ parser.c */
Value  cw_evaluate(const char *src, CwApp app, CwStatus *st);

/* variables A-F, x, y, z and the last answer */
enum { VAR_A, VAR_B, VAR_C, VAR_D, VAR_E, VAR_F, VAR_X, VAR_Y, VAR_Z, VAR_COUNT };
extern Value cw_vars[VAR_COUNT];
extern Value cw_ans;
extern Matrix cw_mats[5];               /* MatA, MatB, MatC, MatD, MatAns */
const char *cw_var_name(int i);
int    cw_vars_used(const char *src, int used[VAR_COUNT]);   /* for CALC   */

/* ------------------------------------------------------------------ numeric.c */
double num_integrate(const char *body, double a, double b, CwStatus *st);
double num_derivative(const char *body, double at, CwStatus *st);
Value  num_sum(const char *body, double a, double b, CwStatus *st);
double num_solve(const char *src, int var, double guess, double *residual, CwStatus *st);
long long num_gcd(long long a, long long b);
long long num_lcm(long long a, long long b, int *ok);
double num_factorial(double n, int *ok);
double num_npr(double n, double r, int *ok);
double num_ncr(double n, double r, int *ok);
int    num_prime_factors(long long n, long long primes[], int powers[], int max);

/* ------------------------------------------------------------------ equation.c */
typedef enum { EQ_UNIQUE = 0, EQ_INFINITE, EQ_NONE } EqResult;
EqResult eq_linear(int n, double aug[][CW_MAT_MAX + 1], double x[]);
int    eq_poly(int degree, const double coef[], Cplx roots[]);   /* returns root count */
int    eq_poly_extrema(int degree, const double coef[], double xs[], double ys[], int kinds[]);

/* ------------------------------------------------------------------ stats.c */
typedef enum {
    REG_LINEAR = 0,     /* y = a + bx        */
    REG_QUADRATIC,      /* y = a + bx + cx²  */
    REG_LOG,            /* y = a + b·ln x    */
    REG_EXP,            /* y = a·e^(bx)      */
    REG_AB_EXP,         /* y = a·b^x         */
    REG_POWER,          /* y = a·x^b         */
    REG_INVERSE         /* y = a + b/x       */
} RegType;

typedef struct {
    int    two_var;
    double n, mean_x, sum_x, sum_x2, sd_pop_x, sd_samp_x;
    double min_x, q1, median, q3, max_x;
    double mean_y, sum_y, sum_y2, sum_xy, sum_x3, sum_x2y, sum_x4;
    double sd_pop_y, sd_samp_y, min_y, max_y;
    RegType reg;
    double a, b, c, r;   /* regression coefficients and correlation */
    int    has_r;
} StatResult;

int    stats_compute(int n, const double x[], const double y[], const double freq[],
                     int two_var, RegType reg, StatResult *out, CwStatus *st);
double stats_estimate_y(const StatResult *s, double x, CwStatus *st);
int    stats_estimate_x(const StatResult *s, double y, double out[2], CwStatus *st);
void   merge_sort(double keys[], double vals[], int n);

/* ------------------------------------------------------------------ matrix.c */
int    mat_add(const Matrix *a, const Matrix *b, Matrix *out, int sign);
int    mat_mul(const Matrix *a, const Matrix *b, Matrix *out);
void   mat_scale(const Matrix *a, double k, Matrix *out);
void   mat_transpose(const Matrix *a, Matrix *out);
int    mat_det(const Matrix *a, double *det);
int    mat_inverse(const Matrix *a, Matrix *out);
void   mat_identity(int n, Matrix *out);

/* ------------------------------------------------------------------ basen.c */
int    basen_format(long long v, int base, char *out, size_t n);
int    basen_check(double x, long long *out);   /* fits in 32-bit signed? */

/* ------------------------------------------------------------------ history.c */
typedef struct HistNode {
    char expr[CW_MAX_EXPR];
    char result[CW_TEXT];
    struct HistNode *prev, *next;
} HistNode;

void      hist_add(const char *expr, const char *result);
HistNode *hist_first(void);          /* newest entry */
int       hist_count(void);
void      hist_clear(void);

void   cw_reset(void);

#endif
