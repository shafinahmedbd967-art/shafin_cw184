/*
 * internal.h - what the lexer and the parser share (not part of the public API).
 */
#ifndef CW_INTERNAL_H
#define CW_INTERNAL_H

#include "cw.h"

typedef enum {
    T_NUM,      /* 12.5                          */
    T_VAR,      /* A-F, x, y, z                  */
    T_ANS,      /* Ans                           */
    T_MAT,      /* MatA .. MatD, MatAns          */
    T_VCT,      /* VctA .. VctD, VctAns          */
    T_CONST,    /* π, e, i and scientific constants */
    T_RAN,      /* Ran# (random 0..1)            */
    T_FUNC,     /* sin, log, ∫ ...               */
    T_OP,       /* binary operators              */
    T_PREFIX,   /* (-) and √ without brackets    */
    T_POSTFIX,  /* ², ³, ⁻¹, !, %, °             */
    T_LPAREN,
    T_RPAREN,
    T_COMMA,
    T_EQUALS,   /* only used by SOLVE            */
    T_END
} TokType;

/* binary operators */
enum {
    OP_ADD, OP_SUB, OP_MUL, OP_DIV, OP_POW, OP_IMPMUL,
    OP_NPR, OP_NCR, OP_ANGLE,
    OP_AND, OP_OR, OP_XOR, OP_XNOR,
    OP_DOT                               /* VctA • VctB: dot product */
};

/* prefix operators */
enum { PRE_NEG, PRE_SQRT, PRE_CBRT };

/* postfix operators */
enum { POST_SQUARE, POST_CUBE, POST_INVERSE, POST_FACT, POST_PERCENT, POST_DEGREE,
       POST_CONVERT };                  /* 5in▶cm: unit conversion */

/* functions */
enum {
    F_SIN, F_COS, F_TAN, F_ASIN, F_ACOS, F_ATAN,
    F_SINH, F_COSH, F_TANH, F_ASINH, F_ACOSH, F_ATANH,
    F_LOG, F_LN, F_SQRT, F_CBRT, F_ROOT, F_ABS,
    F_INT, F_INTG, F_RND, F_GCD, F_LCM, F_RANINT,
    F_POL, F_REC,
    F_INTEGRAL, F_DERIV, F_SUM,          /* these take an expression in x */
    F_DET, F_TRN, F_IDENTITY, F_REF, F_RREF, F_RANK, F_TRACE,
    F_ANGLE, F_UNITV,                    /* Vector                        */
    F_CONJ, F_ARG, F_REP, F_IMP,
    F_NOT, F_NEGATE,                     /* Base-N                        */
    F_COUNT
};

typedef struct {
    TokType   type;
    int       id;       /* which operator / function / variable / constant */
    double    num;      /* value of a number token                          */
    int       pos;      /* where the token starts in the source text        */
    int       len;      /* how many characters it covers                    */
    int       argc;     /* functions: number of arguments (set by parser)   */
    int       body;     /* ∫ d/dx Σ: index into the expression-body table   */
    long long fnum, fden; /* a typed decimal as an exact fraction (fden > 1)  */
    int       u_from, u_to; /* unit conversion: indexes into cw_units        */
} Token;

typedef struct {
    const char *name;
    int id, min_args, max_args, lazy;
} FuncInfo;

extern const FuncInfo cw_funcs[];

/* scientific constants, written {c}, {h} ... in expressions */
typedef struct { const char *code, *label; double value; } ConstInfo;
extern const ConstInfo cw_consts[];
extern const int cw_const_count;
#define CONST_PI  1000
#define CONST_E   1001
#define CONST_I   1002

int lex(const char *src, CwApp app, Token toks[], int max, CwStatus *st);

/* evaluating a sub-expression in x (used by ∫, d/dx, Σ and SOLVE) */
Value eval_with_var(const char *body, int var, double value, CwStatus *st);

#endif
