/*
 * lexer.c - splits the expression text into tokens.
 *
 *   "2sin(30)+x²"  ->  [2] [sin] [(] [30] [)] [+] [x] [²]
 *
 * The lexer accepts both the calculator symbols (×, ÷, √, π, ², ⁻¹ ...) and
 * plain keyboard text (*, /, sqrt, pi, ^2 ...), so the terminal version and
 * the web version can type the same expressions.
 */
#include "internal.h"
#include <string.h>
#include <stdlib.h>
#include <ctype.h>
#include <math.h>

/* ---------------------------------------------------------------- functions */
const FuncInfo cw_funcs[] = {
    { "sin",   F_SIN,   1, 1, 0 }, { "cos",   F_COS,   1, 1, 0 }, { "tan",   F_TAN,   1, 1, 0 },
    { "asin",  F_ASIN,  1, 1, 0 }, { "acos",  F_ACOS,  1, 1, 0 }, { "atan",  F_ATAN,  1, 1, 0 },
    { "sin⁻¹", F_ASIN,  1, 1, 0 }, { "cos⁻¹", F_ACOS,  1, 1, 0 }, { "tan⁻¹", F_ATAN,  1, 1, 0 },
    { "sinh",  F_SINH,  1, 1, 0 }, { "cosh",  F_COSH,  1, 1, 0 }, { "tanh",  F_TANH,  1, 1, 0 },
    { "asinh", F_ASINH, 1, 1, 0 }, { "acosh", F_ACOSH, 1, 1, 0 }, { "atanh", F_ATANH, 1, 1, 0 },
    { "sinh⁻¹", F_ASINH, 1, 1, 0 }, { "cosh⁻¹", F_ACOSH, 1, 1, 0 }, { "tanh⁻¹", F_ATANH, 1, 1, 0 },
    { "log",   F_LOG,   1, 2, 0 }, { "ln",    F_LN,    1, 1, 0 },
    { "sqrt",  F_SQRT,  1, 1, 0 }, { "cbrt",  F_CBRT,  1, 1, 0 }, { "root",  F_ROOT,  2, 2, 0 },
    { "abs",   F_ABS,   1, 1, 0 }, { "Abs",   F_ABS,   1, 1, 0 },
    { "Int",   F_INT,   1, 1, 0 }, { "Intg",  F_INTG,  1, 1, 0 }, { "Rnd",   F_RND,   1, 1, 0 },
    { "GCD",   F_GCD,   2, 2, 0 }, { "LCM",   F_LCM,   2, 2, 0 },
    { "gcd",   F_GCD,   2, 2, 0 }, { "lcm",   F_LCM,   2, 2, 0 },
    { "RanInt", F_RANINT, 2, 2, 0 },
    { "Pol",   F_POL,   2, 2, 0 }, { "Rec",   F_REC,   2, 2, 0 },
    { "∫",     F_INTEGRAL, 3, 3, 1 }, { "integrate", F_INTEGRAL, 3, 3, 1 },
    { "d/dx",  F_DERIV, 2, 2, 1 },    { "deriv", F_DERIV, 2, 2, 1 },
    { "Σ",     F_SUM,   3, 3, 1 },    { "sum",   F_SUM,   3, 3, 1 },
    { "det",   F_DET,   1, 1, 0 }, { "Det",   F_DET,   1, 1, 0 },
    { "trn",   F_TRN,   1, 1, 0 }, { "Trn",   F_TRN,   1, 1, 0 },
    { "Identity", F_IDENTITY, 1, 1, 0 },
    { "Ref",   F_REF,   1, 1, 0 }, { "Rref",  F_RREF,  1, 1, 0 },
    { "Rank",  F_RANK,  1, 1, 0 }, { "Trace", F_TRACE, 1, 1, 0 },
    { "Angle", F_ANGLE, 2, 2, 0 }, { "UnitV", F_UNITV, 1, 1, 0 },
    { "Conj",  F_CONJ,  1, 1, 0 }, { "Arg",   F_ARG,   1, 1, 0 },
    { "ReP",   F_REP,   1, 1, 0 }, { "ImP",   F_IMP,   1, 1, 0 },
    { "Not",   F_NOT,   1, 1, 0 }, { "Neg",   F_NEGATE, 1, 1, 0 },
    { NULL, 0, 0, 0, 0 }
};

/* ---------------------------------------------------------------- constants
 * CODATA values. In an expression a constant is written {code}, e.g. {c}. */
const ConstInfo cw_consts[] = {
    /* Universal */
    { "h",    "Planck constant",                  6.62607015e-34 },
    { "hbar", "reduced Planck constant",          1.054571817e-34 },
    { "c",    "speed of light in vacuum",         299792458.0 },
    { "eps0", "electric constant",                8.8541878128e-12 },
    { "mu0",  "magnetic constant",                1.25663706212e-6 },
    { "Z0",   "characteristic impedance of vacuum", 376.730313668 },
    { "G",    "Newtonian constant of gravitation", 6.67430e-11 },
    { "lP",   "Planck length",                    1.616255e-35 },
    { "tP",   "Planck time",                      5.391247e-44 },
    /* Electromagnetic */
    { "muN",  "nuclear magneton",                 5.0507837461e-27 },
    { "muB",  "Bohr magneton",                    9.2740100783e-24 },
    { "q",    "elementary charge",                1.602176634e-19 },
    { "Phi0", "magnetic flux quantum",            2.067833848e-15 },
    { "G0",   "conductance quantum",              7.748091729e-5 },
    { "KJ",   "Josephson constant",               483597.8484e9 },
    { "RK",   "von Klitzing constant",            25812.80745 },
    /* Atomic & nuclear */
    { "mp",   "proton mass",                      1.67262192369e-27 },
    { "mn",   "neutron mass",                     1.67492749804e-27 },
    { "me",   "electron mass",                    9.1093837015e-31 },
    { "mmu",  "muon mass",                        1.883531627e-28 },
    { "a0",   "Bohr radius",                      5.29177210903e-11 },
    { "alpha","fine-structure constant",          7.2973525693e-3 },
    { "re",   "classical electron radius",        2.8179403262e-15 },
    { "lc",   "Compton wavelength",               2.42631023867e-12 },
    { "gp",   "proton gyromagnetic ratio",        2.6752218744e8 },
    { "lcp",  "proton Compton wavelength",        1.32140985539e-15 },
    { "lcn",  "neutron Compton wavelength",       1.31959090581e-15 },
    { "Rinf", "Rydberg constant",                 10973731.568160 },
    { "mup",  "proton magnetic moment",           1.41060679736e-26 },
    { "mue",  "electron magnetic moment",         -9.2847647043e-24 },
    { "mun",  "neutron magnetic moment",          -9.6623651e-27 },
    { "mumu", "muon magnetic moment",             -4.49044830e-26 },
    { "mtau", "tau mass",                         3.16754e-27 },
    /* Physico-chemical */
    { "u",    "atomic mass constant",             1.66053906660e-27 },
    { "F",    "Faraday constant",                 96485.33212 },
    { "NA",   "Avogadro constant",                6.02214076e23 },
    { "k",    "Boltzmann constant",               1.380649e-23 },
    { "Vm",   "molar volume of ideal gas (273.15 K, 100 kPa)", 22.71095464e-3 },
    { "R",    "molar gas constant",               8.314462618 },
    { "c1",   "first radiation constant",         3.741771852e-16 },
    { "c2",   "second radiation constant",        1.438776877e-2 },
    { "sigma","Stefan-Boltzmann constant",        5.670374419e-8 },
    /* Adopted values */
    { "g",    "standard acceleration of gravity", 9.80665 },
    { "atm",  "standard atmosphere",              101325.0 },
    { "RK90", "conventional von Klitzing constant", 25812.807 },
    { "KJ90", "conventional Josephson constant",  483597.9e9 },
    /* Other */
    { "t",    "Celsius temperature (0 °C in K)",  273.15 },
};
const int cw_const_count = (int)(sizeof cw_consts / sizeof cw_consts[0]);

/* ---------------------------------------------------------------- symbols */
typedef struct { const char *text; TokType type; int id; int basen_only; } Symbol;

static const Symbol SYMBOLS[] = {
    { "+",  T_OP, OP_ADD, 0 },     { "-",  T_OP, OP_SUB, 0 },     { "−", T_OP, OP_SUB, 0 },
    { "*",  T_OP, OP_MUL, 0 },     { "×",  T_OP, OP_MUL, 0 },     { "·", T_OP, OP_MUL, 0 },
    { "/",  T_OP, OP_DIV, 0 },     { "÷",  T_OP, OP_DIV, 0 },
    { "^",  T_OP, OP_POW, 0 },
    { "nPr", T_OP, OP_NPR, 0 },    { "nCr", T_OP, OP_NCR, 0 },
    { "∠",  T_OP, OP_ANGLE, 0 },
    { "(",  T_LPAREN, 0, 0 },      { ")",  T_RPAREN, 0, 0 },
    { ",",  T_COMMA, 0, 0 },       { "=",  T_EQUALS, 0, 0 },
    { "²",  T_POSTFIX, POST_SQUARE, 0 },  { "³", T_POSTFIX, POST_CUBE, 0 },
    { "⁻¹", T_POSTFIX, POST_INVERSE, 0 }, { "!", T_POSTFIX, POST_FACT, 0 },
    { "%",  T_POSTFIX, POST_PERCENT, 0 }, { "°", T_POSTFIX, POST_DEGREE, 0 },
    { "√",  T_PREFIX, PRE_SQRT, 0 },      { "∛", T_PREFIX, PRE_CBRT, 0 },
    { "π",  T_CONST, CONST_PI, 0 },       { "pi", T_CONST, CONST_PI, 0 },
    { "e",  T_CONST, CONST_E, 0 },        { "i",  T_CONST, CONST_I, 0 },
    { "Ans", T_ANS, 0, 0 },               { "Ran#", T_RAN, 0, 0 },
    { "MatA", T_MAT, 0, 0 }, { "MatB", T_MAT, 1, 0 }, { "MatC", T_MAT, 2, 0 },
    { "MatD", T_MAT, 3, 0 }, { "MatAns", T_MAT, 4, 0 },
    { "VctA", T_VCT, 0, 0 }, { "VctB", T_VCT, 1, 0 }, { "VctC", T_VCT, 2, 0 },
    { "VctD", T_VCT, 3, 0 }, { "VctAns", T_VCT, 4, 0 },
    { "•", T_OP, OP_DOT, 0 },
    { "A", T_VAR, VAR_A, 0 }, { "B", T_VAR, VAR_B, 0 }, { "C", T_VAR, VAR_C, 0 },
    { "D", T_VAR, VAR_D, 0 }, { "E", T_VAR, VAR_E, 0 }, { "F", T_VAR, VAR_F, 0 },
    { "x", T_VAR, VAR_X, 0 }, { "y", T_VAR, VAR_Y, 0 }, { "z", T_VAR, VAR_Z, 0 },
    { "and", T_OP, OP_AND, 1 }, { "or", T_OP, OP_OR, 1 },
    { "xor", T_OP, OP_XOR, 1 }, { "xnor", T_OP, OP_XNOR, 1 },
    { NULL, T_END, 0, 0 }
};

/* value of a digit in the given base, or -1 */
static int digit_value(char c, int base)
{
    int v = -1;
    if (c >= '0' && c <= '9') v = c - '0';
    else if (c >= 'A' && c <= 'F') v = c - 'A' + 10;
    return v < base ? v : -1;
}

/* Base-N literal: digits of the current base, optionally with a prefix
 * d (decimal), h (hex), b (binary), o (octal) like the real calculator. */
static int lex_basen_number(const char *s, int *len, double *value)
{
    int base = cw_settings.base, i = 0, any = 0;
    long long v = 0;
    if ((s[0] == 'd' || s[0] == 'h' || s[0] == 'b' || s[0] == 'o') && digit_value(s[1], 16) >= 0) {
        base = s[0] == 'd' ? 10 : s[0] == 'h' ? 16 : s[0] == 'b' ? 2 : 8;
        i = 1;
    }
    while (digit_value(s[i], base) >= 0) {
        v = v * base + digit_value(s[i], base);
        if (v > 0xFFFFFFFFLL) return 0;          /* more than 32 bits */
        i++;
        any = 1;
    }
    if (!any) return 0;
    /* 32-bit two's complement: FFFFFFFF means -1 */
    if (base != 10 && v > 0x7FFFFFFFLL) v -= 0x100000000LL;
    if (base == 10 && v > 0x7FFFFFFFLL) return 0;
    *len = i;
    *value = (double)v;
    return 1;
}

static int lex_number(const char *s, int *len, double *value)
{
    char buf[64];
    int i = 0, j = 0, dots = 0;
    while ((isdigit((unsigned char)s[i]) || s[i] == '.') && j < 60) {
        if (s[i] == '.' && ++dots > 1) return 0;
        buf[j++] = s[i++];
    }
    if (j == 0 || (j == 1 && buf[0] == '.')) return 0;
    /* exponent: 1.5ᴇ3 (the ×10ˣ key) or 1.5E3 typed on a keyboard */
    {
        int elen = 0;
        if (strncmp(s + i, "ᴇ", strlen("ᴇ")) == 0) elen = (int)strlen("ᴇ");
        else if (s[i] == 'E') elen = 1;
        if (elen) {
            int k = i + elen, neg = 0;
            if (s[k] == '-' || s[k] == '+') { neg = (s[k] == '-'); k++; }
            else if (strncmp(s + k, "−", strlen("−")) == 0) { neg = 1; k += (int)strlen("−"); }
            if (isdigit((unsigned char)s[k])) {
                buf[j++] = 'e';
                if (neg) buf[j++] = '-';
                while (isdigit((unsigned char)s[k]) && j < 62) buf[j++] = s[k++];
                i = k;
            }
        }
    }
    buf[j] = '\0';
    *value = strtod(buf, NULL);
    *len = i;
    return 1;
}

int lex(const char *src, CwApp app, Token toks[], int max, CwStatus *st)
{
    int pos = 0, n = 0;
    int srclen = (int)strlen(src);

    while (pos < srclen) {
        Token t;
        int best = 0, i;
        const char *s = src + pos;

        if (isspace((unsigned char)*s)) { pos++; continue; }
        if (n >= max - 1) { st->err = ERR_STACK; st->pos = pos; return -1; }

        memset(&t, 0, sizeof t);
        t.pos = pos;

        /* numbers */
        if (app == APP_BASEN) {
            double v;
            int len;
            if (lex_basen_number(s, &len, &v)) {
                t.type = T_NUM; t.num = v; t.len = len;
                toks[n++] = t; pos += len;
                continue;
            }
        } else if (isdigit((unsigned char)*s) || (*s == '.' && isdigit((unsigned char)s[1]))) {
            double v;
            int len;
            if (!lex_number(s, &len, &v)) { st->err = ERR_SYNTAX; st->pos = pos; return -1; }
            t.type = T_NUM; t.num = v; t.len = len;
            toks[n++] = t; pos += len;
            continue;
        }

        /* scientific constants: {c} {h} ... */
        if (*s == '{') {
            const char *close = strchr(s, '}');
            int found = 0;
            if (close) {
                int k = (int)(close - s - 1);
                for (i = 0; i < cw_const_count; i++) {
                    if ((int)strlen(cw_consts[i].code) == k && strncmp(cw_consts[i].code, s + 1, k) == 0) {
                        t.type = T_CONST; t.id = i; t.len = k + 2;
                        found = 1;
                        break;
                    }
                }
            }
            if (!found) { st->err = ERR_SYNTAX; st->pos = pos; return -1; }
            toks[n++] = t; pos += t.len;
            continue;
        }

        /* unit conversion: "in▶cm" or "in->cm" (written after a value, like the real one) */
        {
            int from, to, conv = 0;
            for (from = 0; from < cw_unit_count && !conv; from++) {
                int lf = (int)strlen(cw_units[from].code);
                int la;
                if (strncmp(s, cw_units[from].code, lf) != 0) continue;
                if (strncmp(s + lf, "▶", strlen("▶")) == 0) la = (int)strlen("▶");
                else if (strncmp(s + lf, "->", 2) == 0) la = 2;      /* keyboard spelling */
                else continue;
                for (to = 0; to < cw_unit_count; to++) {
                    int lt = (int)strlen(cw_units[to].code);
                    if (strcmp(cw_units[to].group, cw_units[from].group) == 0 &&
                        strncmp(s + lf + la, cw_units[to].code, lt) == 0 &&
                        lf + la + lt > conv) {
                        conv = lf + la + lt;
                        t.u_from = from; t.u_to = to;
                    }
                }
            }
            if (conv) {
                t.type = T_POSTFIX; t.id = POST_CONVERT; t.len = conv;
                toks[n++] = t; pos += conv;
                continue;
            }
        }

        /* the longest matching function name or symbol wins,
         * so "asin" is not read as "a" "sin" and "Ans" is not "A" "ns" */
        for (i = 0; cw_funcs[i].name; i++) {
            int len = (int)strlen(cw_funcs[i].name);
            if (len > best && strncmp(s, cw_funcs[i].name, len) == 0) {
                best = len;
                t.type = T_FUNC; t.id = cw_funcs[i].id; t.len = len;
            }
        }
        for (i = 0; SYMBOLS[i].text; i++) {
            int len = (int)strlen(SYMBOLS[i].text);
            if (SYMBOLS[i].basen_only && app != APP_BASEN) continue;
            if (len > best && strncmp(s, SYMBOLS[i].text, len) == 0) {
                best = len;
                t.type = SYMBOLS[i].type; t.id = SYMBOLS[i].id; t.len = len;
            }
        }
        if (best == 0) { st->err = ERR_SYNTAX; st->pos = pos; return -1; }

        /* "i" only exists in the Complex app; variables don't exist in Base-N */
        if (t.type == T_CONST && t.id == CONST_I && app != APP_COMPLEX) {
            st->err = ERR_SYNTAX; st->pos = pos; return -1;
        }
        if (app == APP_BASEN && (t.type == T_VAR || t.type == T_CONST)) {
            st->err = ERR_SYNTAX; st->pos = pos; return -1;
        }
        toks[n++] = t;
        pos += best;
    }
    toks[n].type = T_END;
    toks[n].pos = srclen;
    return n;
}
