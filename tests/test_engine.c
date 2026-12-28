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
