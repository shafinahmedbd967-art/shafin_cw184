/*
 * test_engine.c - checks the engine against answers worked out by hand
 * (and against the fx-991CW manual's examples).
 *
 *   make test
 */
#include "../engine/cw.h"
#include <stdio.h>
#include <string.h>
#include <math.h>
#include <stdlib.h>

static int passed = 0, failed = 0;

static void check_fmt(const char *expr, CwApp app, OutFormat f, const char *want)
{
    CwStatus st = { ERR_NONE, -1 };
    char got[CW_TEXT];
    Value v = cw_evaluate(expr, app, &st);
    if (st.err != ERR_NONE) snprintf(got, sizeof got, "%s", cw_error_text(st.err));
    else if (!fmt_value(&v, f, got, sizeof got, &st)) snprintf(got, sizeof got, "%s", cw_error_text(st.err));
    if (strcmp(got, want) == 0) passed++;
    else { failed++; printf("FAIL  %-34s got %-24s want %s\n", expr, got, want); }
    if (st.err == ERR_NONE) cw_ans = v;
}

static void check(const char *expr, const char *want) { check_fmt(expr, APP_CALCULATE, OUT_STANDARD, want); }

static void check_num(const char *what, double got, double want, double tol)
{
    if (fabs(got - want) <= tol * fmax(1.0, fabs(want))) passed++;
    else { failed++; printf("FAIL  %-34s got %.12g want %.12g\n", what, got, want); }
}

int main(void)
{
    cw_reset();
    cw_settings.angle = ANG_DEG;

    puts("-- arithmetic and priority");
    check("2+3×4", "14");
    check("(2+3)×4", "20");
    check("2+3*4", "14");
    check("10÷4", "5/2");
    check("1÷2π", "0.1591549431");          /* implicit × binds first   */
    check("-2²", "-4");
    check("(-2)²", "4");
    check("2^3^2", "512");                  /* ^ is right-associative   */
    check("2^-1", "1/2");
    check("3(4+1)", "15");
    check("2(3", "6");                      /* missing ) closed at end  */
    check("0.1+0.2", "3/10");
    check("1/2+1/3", "5/6");
    check("1÷3×3", "1");
    check("7÷0", "Math ERROR");
    check("2++", "Syntax ERROR");
    check("5%", "1/20");
    check("1.5ᴇ3", "1500");
    check("2E3", "2000");
    check("123456789×987654321", "1.219326311×10¹⁷");

    puts("-- powers and roots");
    check("√16", "4");
    check("√(9/4)", "3/2");
    check("√2", "1.414213562");
    check("∛(-27)", "-3");
    check("root(4,81)", "3");
    check("(-8)^(1/3)", "-2");
    check("√(-4)", "Math ERROR");
    check("5³", "125");
    check("4⁻¹", "1/4");
    check("(2/3)^3", "8/27");

    puts("-- trigonometry (degrees)");
    check("sin(30)", "1/2");
    check("cos(60)", "1/2");
    check("sin(180)", "0");
    check("tan(45)", "1");
    check("tan(90)", "Math ERROR");
    check("sin⁻¹(0.5)", "30");
    check("asin(1)", "90");
    check("cos(30)", "0.8660254038");
    check("sinh(1)", "1.175201194");
    cw_settings.angle = ANG_RAD;
    check("sin(π)", "0");
    check("cos(π)", "-1");
    check("sin(90°)", "1");
    cw_settings.angle = ANG_DEG;

    puts("-- logs and exponentials");
    check("log(1000)", "3");
    check("log(2,8)", "3");
    check("ln(e)", "1");
    check("e^2", "7.389056099");
    check("10^-2", "1/100");
    check("ln(0)", "Math ERROR");

    puts("-- probability and numbers");
    check("5!", "120");
    check("0!", "1");
    check("70!", "Math ERROR");
    check("5nPr2", "20");
    check("10nCr3", "120");
    check("GCD(12,18)", "6");
    check("LCM(4,6)", "12");
    check("Abs(-7)", "7");
    check("Int(-3.7)", "-3");
    check("Intg(-3.7)", "-4");

    puts("-- variables and Ans");
    cw_vars[VAR_A] = val_real(3);
    cw_vars[VAR_X] = val_real(2);
    check("A+1", "4");
    check("2x", "4");
    check("Ax²", "12");
    check("Ans+1", "13");

    puts("-- calculus");
    check("∫(x²,0,3)", "9");
    check("∫(1/x,1,e)", "1");
    check("d/dx(x³,2)", "12");
    check("Σ(x,1,100)", "5050");
    check("Σ(1/x,1,3)", "11/6");
    check("∫(1/√x,0,1)", "2");
    check("∫(Abs(x-1),0,3)", "5/2");
    check("∫(e^(-x²),-10,10)", "1.772453851");
    check("∫(ln(x),0,1)", "-1");
    cw_settings.angle = ANG_RAD;
    check("∫(sin(x),0,π)", "2");
    check("∫(sin(x)²,0,10π)", "15.70796327");
    cw_settings.angle = ANG_DEG;
    check("d/dx(x²+3x,1)", "5");
    check("∫(x,0", "Argument ERROR");
    {
        CwStatus st = { ERR_NONE, -1 };
        double res;
        double r = num_solve("x²-2=0", VAR_X, 1, &res, &st);
        check_num("SOLVE x²=2 from 1", r, sqrt(2), 1e-10);
        r = num_solve("x³+x=10", VAR_X, 0, &res, &st);
        check_num("SOLVE x³+x=10", r, 2, 1e-10);
        r = num_solve("cos(x)=x", VAR_X, 0, &res, &st);
        cw_settings.angle = ANG_RAD;
        r = num_solve("cos(x)=x", VAR_X, 0, &res, &st);
        check_num("SOLVE cos x = x (rad)", r, 0.7390851332, 1e-9);
        cw_settings.angle = ANG_DEG;
        st.err = ERR_NONE;
        num_solve("x²+1=0", VAR_X, 0, &res, &st);
        if (st.err == ERR_CANT_SOLVE) passed++; else { failed++; puts("FAIL  SOLVE x²+1=0 should be Can't Solve"); }
    }

    puts("-- FORMAT");
    check_fmt("7÷2", APP_CALCULATE, OUT_MIXED, "3 1/2");
    check_fmt("7÷2", APP_CALCULATE, OUT_DECIMAL, "3.5");
    check_fmt("0.375", APP_CALCULATE, OUT_IMPROPER, "3/8");
    check_fmt("12345", APP_CALCULATE, OUT_ENG, "12.345×10³");
    check_fmt("360", APP_CALCULATE, OUT_PRIME, "2³×3²×5");
    check_fmt("97", APP_CALCULATE, OUT_PRIME, "97");
    check_fmt("12.5", APP_CALCULATE, OUT_DMS, "12°30'0\"");

    puts("-- complex");
    check_fmt("(1+2i)(3-i)", APP_COMPLEX, OUT_STANDARD, "5+5i");
    check_fmt("i²", APP_COMPLEX, OUT_STANDARD, "-1");
    check_fmt("√(-4)", APP_COMPLEX, OUT_STANDARD, "2i");
    check_fmt("1÷(1+i)", APP_COMPLEX, OUT_STANDARD, "1/2-1/2i");
    check_fmt("2∠90", APP_COMPLEX, OUT_STANDARD, "2i");
    check_fmt("1+i", APP_COMPLEX, OUT_POLAR, "1.414213562∠45");
    check_fmt("Conj(3+4i)", APP_COMPLEX, OUT_STANDARD, "3-4i");
    check_fmt("Abs(3+4i)", APP_COMPLEX, OUT_STANDARD, "5");
    check("1+i", "Syntax ERROR");

    puts("-- Base-N");
    {
        char out[64];
        CwStatus st = { ERR_NONE, -1 };
        Value v;
        cw_settings.base = 16;
        v = cw_evaluate("1F+1", APP_BASEN, &st);
        basen_format((long long)v.z.re, 16, out, sizeof out);
        if (strcmp(out, "20") == 0) passed++; else { failed++; printf("FAIL  hex 1F+1 = %s\n", out); }
        cw_settings.base = 2;
        v = cw_evaluate("1010 and 0110", APP_BASEN, &st);
        basen_format((long long)v.z.re, 2, out, sizeof out);
        if (strcmp(out, "10") == 0) passed++; else { failed++; printf("FAIL  1010 and 0110 = %s\n", out); }
        cw_settings.base = 10;
        v = cw_evaluate("Not(0)", APP_BASEN, &st);
        basen_format((long long)v.z.re, 16, out, sizeof out);
        if (strcmp(out, "FFFFFFFF") == 0) passed++; else { failed++; printf("FAIL  Not(0) = %s\n", out); }
        v = cw_evaluate("7÷2", APP_BASEN, &st);
        check_num("base-N 7÷2", v.z.re, 3, 0);
        v = cw_evaluate("h10+d10", APP_BASEN, &st);
        check_num("base-N h10+d10", v.z.re, 26, 0);
        st.err = ERR_NONE;
        cw_evaluate("2147483647+1", APP_BASEN, &st);
        if (st.err == ERR_MATH) passed++; else { failed++; puts("FAIL  base-N overflow"); }
    }

    puts("-- matrices");
    {
        Matrix a = { 2, 2, { { 1, 2 }, { 3, 4 } } };
        Matrix b = { 2, 2, { { 0, 1 }, { 1, 0 } } };
        cw_mats[0] = a;
        cw_mats[1] = b;
        check_fmt("det(MatA)", APP_MATRIX, OUT_STANDARD, "-2");
        check_fmt("MatA×MatB", APP_MATRIX, OUT_STANDARD, "[[2,1],[4,3]]");
        check_fmt("MatA⁻¹", APP_MATRIX, OUT_STANDARD, "[[-2,1],[3/2,-1/2]]");
        check_fmt("MatA²", APP_MATRIX, OUT_STANDARD, "[[7,10],[15,22]]");
        check_fmt("trn(MatA)", APP_MATRIX, OUT_STANDARD, "[[1,3],[2,4]]");
        check_fmt("2MatA", APP_MATRIX, OUT_STANDARD, "[[2,4],[6,8]]");
        check_fmt("MatA+Identity(2)", APP_MATRIX, OUT_STANDARD, "[[2,2],[3,5]]");
        check_fmt("MatC", APP_MATRIX, OUT_STANDARD, "Dimension ERROR");
        {
            Matrix c = { 3, 3, { { 2, -1, 0 }, { -1, 2, -1 }, { 0, -1, 2 } } };
            cw_mats[2] = c;
            check_fmt("det(MatC)", APP_MATRIX, OUT_STANDARD, "4");
            check_fmt("MatA×MatC", APP_MATRIX, OUT_STANDARD, "Dimension ERROR");
        }
    }

    puts("-- equations");
    {
        double aug[CW_MAT_MAX][CW_MAT_MAX + 1] = { { 2, 3, 8 }, { 1, -1, -1 } }, x[4];
        Cplx r[4];
        double c2[] = { 1, -5, 6 }, c2b[] = { 1, 2, 5 }, c3[] = { 1, -6, 11, -6 }, c4[] = { 1, 0, 0, 0, -16 };
        double ex[2], ey[2];
        int kinds[2], n;
        if (eq_linear(2, aug, x) == EQ_UNIQUE) { check_num("2x+3y=8: x", x[0], 1, 1e-12); check_num("y", x[1], 2, 1e-12); }
        else { failed++; puts("FAIL  linear 2x2"); }
        {
            double a3[CW_MAT_MAX][CW_MAT_MAX + 1] = { { 1, 1, 1, 6 }, { 0, 2, 5, -4 }, { 2, 5, -1, 27 } };
            if (eq_linear(3, a3, x) == EQ_UNIQUE) {
                check_num("3x3 x", x[0], 5, 1e-12); check_num("3x3 y", x[1], 3, 1e-12); check_num("3x3 z", x[2], -2, 1e-12);
            } else { failed++; puts("FAIL  linear 3x3"); }
        }
        {
            double same[CW_MAT_MAX][CW_MAT_MAX + 1] = { { 1, 1, 2 }, { 2, 2, 4 } };
            double none[CW_MAT_MAX][CW_MAT_MAX + 1] = { { 1, 1, 2 }, { 1, 1, 3 } };
            if (eq_linear(2, same, x) == EQ_INFINITE) passed++; else { failed++; puts("FAIL  infinite solutions"); }
            if (eq_linear(2, none, x) == EQ_NONE) passed++; else { failed++; puts("FAIL  no solution"); }
        }
        eq_poly(2, c2, r);
        check_num("x²-5x+6 x1", r[0].re, 3, 1e-12); check_num("x2", r[1].re, 2, 1e-12);
        eq_poly(2, c2b, r);
        check_num("x²+2x+5 re", r[0].re, -1, 1e-12); check_num("im", r[0].im, 2, 1e-12);
        n = eq_poly_extrema(2, c2, ex, ey, kinds);
        check_num("vertex x", ex[0], 2.5, 1e-12); check_num("vertex y", ey[0], -0.25, 1e-12);
        (void)n;
        eq_poly(3, c3, r);
        check_num("cubic x1", r[0].re, 3, 1e-10); check_num("cubic x2", r[1].re, 2, 1e-10); check_num("cubic x3", r[2].re, 1, 1e-10);
        eq_poly(4, c4, r);
        check_num("x⁴-16 x1", r[0].re, 2, 1e-10); check_num("x2", r[1].re, -2, 1e-10);
        check_num("x3 im", fabs(r[2].im), 2, 1e-10);
    }

    puts("-- statistics");
    {
        double x[] = { 1, 2, 3, 4, 5, 6, 7, 8 }, y[] = { 2, 4.1, 5.9, 8.2, 9.9, 12.1, 14, 15.8 };
        double f1[] = { 1, 1, 1, 1, 1, 1, 1, 1 };
        StatResult s;
        CwStatus st = { ERR_NONE, -1 };
        double ex[2];
        stats_compute(8, x, NULL, NULL, 0, REG_LINEAR, &s, &st);
        check_num("mean", s.mean_x, 4.5, 1e-12);
        check_num("σx", s.sd_pop_x, 2.291287847, 1e-9);
        check_num("sx", s.sd_samp_x, 2.449489743, 1e-9);
        check_num("Q1", s.q1, 2.5, 1e-12);
        check_num("median", s.median, 4.5, 1e-12);
        check_num("Q3", s.q3, 6.5, 1e-12);
        {
            double odd[] = { 7, 1, 3, 9, 5 };
            stats_compute(5, odd, NULL, NULL, 0, REG_LINEAR, &s, &st);
            check_num("odd median", s.median, 5, 0); check_num("odd Q1", s.q1, 2, 0); check_num("odd Q3", s.q3, 8, 0);
        }
        {
            double v[] = { 10, 20, 30 }, fr[] = { 2, 1, 3 };
            stats_compute(3, v, NULL, fr, 0, REG_LINEAR, &s, &st);
            check_num("freq n", s.n, 6, 0); check_num("freq mean", s.mean_x, 130.0 / 6, 1e-12);
            check_num("freq median", s.median, 25, 0);
        }
        stats_compute(8, x, y, f1, 1, REG_LINEAR, &s, &st);
        check_num("linear a", s.a, 0.08571428571, 1e-9);
        check_num("linear b", s.b, 1.980952381, 1e-9);
        check_num("linear r", s.r, 0.9996823352, 1e-9);
        check_num("ŷ(10)", stats_estimate_y(&s, 10, &st), 19.8952381, 1e-8);
        stats_estimate_x(&s, 10, ex, &st);
        check_num("x̂(10)", ex[0], 5.004807692, 1e-8);
        {
            double qx[] = { 0, 1, 2, 3 }, qy[] = { 1, 2, 5, 10 };      /* y = x² + 1 */
            stats_compute(4, qx, qy, NULL, 1, REG_QUADRATIC, &s, &st);
            check_num("quad a", s.a, 1, 1e-10); check_num("quad b", s.b, 0, 1e-10); check_num("quad c", s.c, 1, 1e-10);
        }
        {
            double px[] = { 1, 2, 3, 4 }, py[] = { 3, 12, 27, 48 };      /* y = 3x² */
            stats_compute(4, px, py, NULL, 1, REG_POWER, &s, &st);
            check_num("power a", s.a, 3, 1e-10); check_num("power b", s.b, 2, 1e-10);
        }
        {
            double ex_x[] = { 0, 1, 2, 3 }, ex_y[] = { 2, 6, 18, 54 };   /* y = 2·3^x */
            stats_compute(4, ex_x, ex_y, NULL, 1, REG_AB_EXP, &s, &st);
            check_num("ab-exp a", s.a, 2, 1e-10); check_num("ab-exp b", s.b, 3, 1e-10);
        }
    }


    puts("-- big matrices (up to 10 x 10)");
    {
        Matrix h;
        int i, j;
        double d;
        memset(&h, 0, sizeof h);
        h.rows = h.cols = 10;
        for (i = 0; i < 10; i++)              /* tridiagonal 2,-1: det = n+1 = 11 */
            for (j = 0; j < 10; j++) h.a[i][j] = (i == j) ? 2 : (abs(i - j) == 1 ? -1 : 0);
        cw_mats[3] = h;
        check_fmt("det(MatD)", APP_MATRIX, OUT_STANDARD, "11");
        check_fmt("Trace(MatD)", APP_MATRIX, OUT_STANDARD, "20");
        check_fmt("Rank(MatD)", APP_MATRIX, OUT_STANDARD, "10");
        check_fmt("det(MatD×MatD⁻¹)", APP_MATRIX, OUT_STANDARD, "1");
        check_fmt("det(Identity(10))", APP_MATRIX, OUT_STANDARD, "1");
        check_fmt("Identity(11)", APP_MATRIX, OUT_STANDARD, "Dimension ERROR");
        mat_det(&h, &d);
        check_num("det 10x10 by elimination", d, 11, 1e-9);
        {
            Matrix s = { 3, 3, { { 1, 2, 3 }, { 2, 4, 6 }, { 1, 0, 1 } } };   /* rank 2 */
            cw_mats[0] = s;
            check_fmt("Rank(MatA)", APP_MATRIX, OUT_STANDARD, "2");
            check_fmt("Rref(MatA)", APP_MATRIX, OUT_STANDARD, "[[1,0,1],[0,1,1],[0,0,0]]");
            check_fmt("det(MatA)", APP_MATRIX, OUT_STANDARD, "0");
            check_fmt("MatA⁻¹", APP_MATRIX, OUT_STANDARD, "Math ERROR");
        }
        {
            Matrix m = { 2, 3, { { 2, 4, 6 }, { 1, 3, 5 } } };
            cw_mats[1] = m;
            check_fmt("Ref(MatB)", APP_MATRIX, OUT_STANDARD, "[[1,2,3],[0,1,2]]");
            check_fmt("Abs(-MatB)", APP_MATRIX, OUT_STANDARD, "[[2,4,6],[1,3,5]]");
        }
    }

    puts("-- vectors");
    {
        Matrix a = { 1, 3, { { 1, 2, 3 } } }, b = { 1, 3, { { 4, 5, 6 } } }, c = { 1, 2, { { 3, 4 } } };
        Matrix big = { 1, 10, { { 1, 1, 1, 1, 1, 1, 1, 1, 1, 1 } } };
        cw_vcts[0] = a; cw_vcts[1] = b; cw_vcts[2] = c; cw_vcts[3] = big;
        check_fmt("VctA•VctB", APP_VECTOR, OUT_STANDARD, "32");
        check_fmt("VctA×VctB", APP_VECTOR, OUT_STANDARD, "[[-3,6,-3]]");
        check_fmt("VctA+VctB", APP_VECTOR, OUT_STANDARD, "[[5,7,9]]");
        check_fmt("2VctA-VctB", APP_VECTOR, OUT_STANDARD, "[[-2,-1,0]]");
        check_fmt("Abs(VctC)", APP_VECTOR, OUT_STANDARD, "5");
        check_fmt("UnitV(VctC)", APP_VECTOR, OUT_STANDARD, "[[3/5,4/5]]");
        check_fmt("VctA•VctC", APP_VECTOR, OUT_STANDARD, "Dimension ERROR");
        check_fmt("Abs(VctD)", APP_VECTOR, OUT_DECIMAL, "3.16227766");
        {
            Matrix x = { 1, 2, { { 1, 0 } } }, y = { 1, 2, { { 0, 1 } } };
            cw_vcts[0] = x; cw_vcts[1] = y;
            check_fmt("Angle(VctA,VctB)", APP_VECTOR, OUT_STANDARD, "90");
            check_fmt("VctA×VctB", APP_VECTOR, OUT_STANDARD, "[[0,0,1]]");
        }
        check_fmt("VctA", APP_CALCULATE, OUT_STANDARD, "Syntax ERROR");
    }

    puts("-- distributions");
    {
        CwStatus st = { ERR_NONE, -1 };
        check_num("normal pd x=0", dist_normal_pd(0, 0, 1), 0.3989422804, 1e-9);
        check_num("normal cd -1..1", dist_normal_cd(-1, 1, 0, 1), 0.6826894921, 1e-9);
        check_num("inverse normal 0.975", dist_inv_normal(0.975, 0, 1, 0, &st), 1.959963985, 1e-8);
        check_num("inverse normal right 0.025", dist_inv_normal(0.025, 0, 1, 1, &st), 1.959963985, 1e-8);
        check_num("binomial pd 3 of 5, p=0.5", dist_binomial_pd(3, 5, 0.5, &st), 0.3125, 1e-12);
        check_num("binomial cd 2 of 5, p=0.5", dist_binomial_cd(2, 5, 0.5, &st), 0.5, 1e-12);
        check_num("poisson pd 2, l=3", dist_poisson_pd(2, 3, &st), 0.2240418077, 1e-9);
        check_num("poisson cd 2, l=3", dist_poisson_cd(2, 3, &st), 0.4231900811, 1e-9);
        check_num("binomial big n", dist_binomial_pd(500, 1000, 0.5, &st), 0.02522501818, 1e-8);
        check_num("no error", st.err, 0, 0);
    }

    puts("-- inequalities");
    {
        CwStatus st = { ERR_NONE, -1 };
        Interval iv[8];
        int all, k;
        double q[] = { 1, -5, 6 };                       /* x² - 5x + 6 > 0: x < 2, x > 3 */
        k = ineq_solve(2, q, INEQ_GT, iv, 8, &all, &st);
        check_num("x²-5x+6>0 parts", k, 2, 0);
        check_num("first ends at 2", iv[0].hi, 2, 1e-12);
        check_num("second starts at 3", iv[1].lo, 3, 1e-12);
        k = ineq_solve(2, q, INEQ_LE, iv, 8, &all, &st);  /* 2 ≤ x ≤ 3 */
        check_num("x²-5x+6≤0 parts", k, 1, 0);
        check_num("closed", iv[0].lo_closed + iv[0].hi_closed, 2, 0);
        {
            double sq[] = { 1, -2, 1 };                   /* (x-1)² ≥ 0: all reals; ≤ 0: x = 1 */
            k = ineq_solve(2, sq, INEQ_GE, iv, 8, &all, &st);
            check_num("(x-1)²≥0 all reals", all, 1, 0);
            k = ineq_solve(2, sq, INEQ_LE, iv, 8, &all, &st);
            check_num("(x-1)²≤0 one point", k == 1 && iv[0].lo == 1 && iv[0].hi == 1, 1, 0);
            k = ineq_solve(2, sq, INEQ_LT, iv, 8, &all, &st);
            check_num("(x-1)²<0 no solution", k, 0, 0);
        }
        {
            double p5[] = { 1, 0, -5, 0, 4, 0 };          /* x(x²-1)(x²-4) > 0, degree 5 */
            k = ineq_solve(5, p5, INEQ_GT, iv, 8, &all, &st);
            check_num("degree 5 parts", k, 3, 0);
            check_num("-2<x<-1", iv[0].lo == -2 && iv[0].hi == -1, 1, 0);
            check_num("x>2", iv[2].lo == 2 && iv[2].hi_inf, 1, 0);
        }
    }

    puts("-- bigger equations");
    {
        double aug[CW_MAT_MAX][CW_MAT_MAX + 1], x[CW_MAT_MAX];
        Cplx r[CW_POLY_MAX];
        int i, j, n;
        double p6[] = { 1, -21, 175, -735, 1624, -1764, 720 };   /* (x-1)(x-2)...(x-6) */
        /* 10 unknowns: x_i = i+1, with a tridiagonal system */
        memset(aug, 0, sizeof aug);
        for (i = 0; i < 10; i++) {
            double s = 0;
            for (j = 0; j < 10; j++) {
                aug[i][j] = (i == j) ? 4 : (abs(i - j) == 1 ? 1 : 0);
                s += aug[i][j] * (j + 1);
            }
            aug[i][10] = s;
        }
        if (eq_linear(10, aug, x) == EQ_UNIQUE) { check_num("10 unknowns x1", x[0], 1, 1e-10); check_num("x10", x[9], 10, 1e-10); }
        else { failed++; puts("FAIL  linear 10x10"); }
        n = eq_poly(6, p6, r);
        check_num("degree 6 roots", n, 6, 0);
        check_num("largest root 6", r[0].re, 6, 1e-8);
        check_num("smallest root 1", r[5].re, 1, 1e-8);
    }

    puts("-- ratio, units, constants");
    {
        CwStatus st = { ERR_NONE, -1 };
        check_num("3:8 = x:12", ratio_solve(3, 8, 12, 0, &st), 4.5, 1e-12);
        check_num("3:8 = 12:x", ratio_solve(3, 8, 12, 1, &st), 32, 1e-12);
        check("5in▶cm", "127/10");
        check("100km/h▶m/s", "250/9");
        check("212°F▶°C", "100");
        check("0°C▶K", "5463/20");
        check("1acre▶m²", "4046.856422");
        check("1bigha▶katha", "20");
        check("1GB▶MB", "1024");
        check("5kg▶m", "Syntax ERROR");
        check("{c1}", "3.741771852×10⁻¹⁶");
        check("{sigma}", "5.670374419×10⁻⁸");
        check("{t}", "5463/20");
    }

    puts("-- number formats");
    {
        cw_settings.numfmt = FMT_NORM2;
        check_fmt("1÷200", APP_CALCULATE, OUT_DECIMAL, "0.005");
        cw_settings.numfmt = FMT_NORM;
        check_fmt("1÷200", APP_CALCULATE, OUT_DECIMAL, "5×10⁻³");
        cw_settings.eng_symbol = 1;
        check_fmt("12500", APP_CALCULATE, OUT_ENG, "12.5k");
        check_fmt("0.0000047", APP_CALCULATE, OUT_ENG, "4.7μ");
        cw_settings.eng_symbol = 0;
        check_fmt("12500", APP_CALCULATE, OUT_ENG, "12.5×10³");
    }


    puts("-- spreadsheet (A-J, 100 rows)");
    {
        CwStatus st = { ERR_NONE, -1 };
        char buf[SS_TEXT];
        ss_clear();
        ss_set(0, 0, "5", &st);             /* A1 = 5   */
        ss_set(1, 0, "7", &st);             /* A2 = 7   */
        ss_set(2, 0, "1/2", &st);           /* A3 = 0.5 */
        ss_set(0, 1, "=A1×2", &st);         /* B1 = 10  */
        ss_set(0, 9, "=Sum(A1:A3)+B1", &st);/* J1 = 22.5 */
        ss_set(99, 9, "=Mean(A1:A3)", &st); /* J100 */
        ss_set(1, 1, "=Max(A1:A3)-Min(A1:A3)", &st);
        ss_set(2, 1, "=A1×A2÷A3", &st);      /* × and ÷ before a cell name */
        ss_recalc();
        check_num("B1 = A1×2", ss_cells[0][1].value, 10, 1e-12);
        check_num("J1 = Sum + B1", ss_cells[0][9].value, 22.5, 1e-12);
        check_num("J100 = Mean", ss_cells[99][9].value, 12.5 / 3, 1e-12);
        check_num("B2 = Max - Min", ss_cells[1][1].value, 6.5, 1e-12);
        check_num("B3 = A1×A2÷A3", ss_cells[2][1].value, 70, 1e-12);
        ss_set(0, 0, "8", &st);             /* change A1: B1 follows */
        ss_recalc();
        check_num("recalculate", ss_cells[0][1].value, 16, 1e-12);
        ss_set(4, 0, "=A6+1", &st);         /* A5 = A6 + 1, A6 = A5: a circle */
        ss_set(5, 0, "=A5", &st);
        ss_recalc();
        check_num("circular", ss_cells[4][0].err, ERR_CIRCULAR, 0);
        ss_set(6, 0, "=1÷0", &st);
        ss_recalc();
        check_num("math error in a cell", ss_cells[6][0].err, ERR_MATH, 0);
        ss_shift_refs("=A1+$B2+C$3+$D$4", 2, 1, buf, sizeof buf, &st);
        if (strcmp(buf, "=B3+$B4+D$3+$D$4") == 0) passed++; else { failed++; printf("FAIL  shift refs: %s\n", buf); }
        ss_clear();
        ss_fill("1", 0, 0, 9, 0, &st);      /* A1:A10 = 1 */
        ss_set(0, 1, "1", &st);
        ss_fill("=B1+A2", 1, 1, 9, 1, &st);  /* B2:B10 = running total */
        ss_recalc();
        check_num("fill formula B10", ss_cells[9][1].value, 10, 1e-12);
        check_num("fill beyond row 100", ss_fill("1", 95, 0, 100, 0, &st), 0, 0);
        ss_copy(9, 1, 9, 2, 0, &st);         /* B10 copied to C10 -> =C9+B10 */
        if (strcmp(ss_cells[9][2].text, "=C9+B10") == 0) passed++; else { failed++; printf("FAIL  copy: %s\n", ss_cells[9][2].text); }
    }

    puts("-- table");
    {
        CwStatus st = { ERR_NONE, -1 };
        double xs[TABLE_MAX], fx[TABLE_MAX], gx[TABLE_MAX];
        int fo[TABLE_MAX], go[TABLE_MAX], n;
        n = table_make("x²+1", "1÷x", -1, 1, 0.5, xs, fx, gx, fo, go, &st);
        check_num("table rows", n, 5, 0);
        check_num("f(-0.5)", fx[1], 1.25, 1e-12);
        check_num("g(0) is an error", go[2], 0, 0);
        check_num("g(1)", gx[4], 1, 1e-12);
        n = table_make("x", "", 1, 300, 1, xs, fx, gx, fo, go, &st);
        check_num("too many rows", st.err, ERR_RANGE, 0);
        n = table_make("x", "", 1, 200, 1, xs, fx, gx, fo, go, &st);
        check_num("200 rows", n, 200, 0);
    }

    puts("-- multi-variable statistics");
    {
        CwStatus st = { ERR_NONE, -1 };
        static MultiStat m;
        /* y = 1 + 2·x1 + 3·x2 - x3 exactly, 6 rows */
        double d[6][4] = { { 1, 0, 2, 0 }, { 2, 1, 0, 7 }, { 0, 3, 1, 9 }, { 4, 2, 5, 10 }, { 3, 3, 3, 13 }, { 5, 0, 1, 10 } };
        double x[3] = { 2, 2, 2 };
        int i;
        for (i = 0; i < 6; i++) d[i][3] = 1 + 2 * d[i][0] + 3 * d[i][1] - d[i][2];
        stats_multi(6, 4, &d[0][0], &m, &st);
        check_num("multi a", m.coef[0], 1, 1e-9);
        check_num("multi b1", m.coef[1], 2, 1e-9);
        check_num("multi b2", m.coef[2], 3, 1e-9);
        check_num("multi b3", m.coef[3], -1, 1e-9);
        check_num("R² = 1", m.r2, 1, 1e-12);
        check_num("mean x1", m.mean[0], 2.5, 1e-12);
        check_num("r(x,x) = 1", m.corr[1][1], 1, 0);
        check_num("predict", stats_multi_predict(&m, x, &st), 9, 1e-9);
        {
            double e[10][10];
            int r, c;
            for (r = 0; r < 10; r++) for (c = 0; c < 10; c++) e[r][c] = (c + 1) * r + (c == 3 ? r * r : 0);
            stats_multi(10, 10, &e[0][0], &m, &st);
            check_num("10 variables: r(x1,x2) = 1", m.corr[0][1], 1, 1e-12);
            check_num("10 variables: mean x10", m.mean[9], 45, 1e-12);
        }
        check_num("one row is not enough", stats_multi(1, 3, &d[0][0], &m, &st), 0, 0);
    }

    puts("-- history (linked list)");
    {
        int i;
        char e[16];
        hist_clear();
        for (i = 1; i <= 35; i++) { snprintf(e, sizeof e, "%d+0", i); hist_add(e, "x"); }
        check_num("history keeps 30", hist_count(), 30, 0);
        if (strcmp(hist_first()->expr, "35+0") == 0) passed++; else { failed++; puts("FAIL  newest first"); }
    }

    printf("\n%d passed, %d failed\n", passed, failed);
    return failed ? 1 : 0;
}
