/*
 * extra.c - the smaller apps.
 *
 *   Inequality : a·xⁿ + ... + k  > 0 (or <, ≥, ≤) for degree 1 to 6
 *                (the real calculator: 2 to 4). The real roots split the
 *                number line into pieces; the sign inside each piece is
 *                tested at its middle point.
 *   Ratio      : A:B = X:D  and  A:B = C:X
 *   Table      : f(x) and g(x) for x = start, start+step, ... end
 *   Units      : unit conversions, written 5in▶cm in an expression
 */
#include "internal.h"
#include <math.h>
#include <string.h>

/* ================================================================ inequality */

static double poly_real(int degree, const double c[], double x)
{
    double r = c[0];
    int i;
    for (i = 1; i <= degree; i++) r = r * x + c[i];
    return r;
}

static int holds(double v, IneqType t)
{
    switch (t) {
    case INEQ_GT: return v > 0;
    case INEQ_LT: return v < 0;
    case INEQ_GE: return v >= 0;
    case INEQ_LE: return v <= 0;
    }
    return 0;
}

/* coef[] highest power first. Returns how many intervals were written. */
int ineq_solve(int degree, const double coef[], IneqType type,
               Interval out[], int max, int *all_real, CwStatus *st)
{
    Cplx roots[CW_POLY_MAX];
    double r[CW_POLY_MAX] = { 0 };
    int nr = 0, n, i, k = 0, closed = (type == INEQ_GE || type == INEQ_LE);
    double scale = 0;

    *all_real = 0;
    if (degree < 1 || degree > CW_POLY_MAX || coef[0] == 0) { st->err = ERR_MATH; return 0; }
    for (i = 0; i <= degree; i++) scale = fmax(scale, fabs(coef[i]));

    n = eq_poly(degree, coef, roots);
    if (n < 0) { st->err = ERR_MATH; return 0; }

    /* keep the real roots, sorted from small to big, without repeats */
    for (i = 0; i < n; i++) {
        int j;
        if (fabs(roots[i].im) > 1e-9 * fmax(1.0, fabs(roots[i].re))) continue;
        for (j = 0; j < nr; j++) if (fabs(r[j] - roots[i].re) < 1e-9 * fmax(1.0, fabs(r[j]))) break;
        if (j < nr) continue;
        r[nr++] = roots[i].re;
    }
    for (i = 1; i < nr; i++) {                    /* insertion sort */
        double key = r[i];
        int j = i - 1;
        while (j >= 0 && r[j] > key) { r[j + 1] = r[j]; j--; }
        r[j + 1] = key;
    }

    /* walk the pieces (-∞, r0), (r0, r1), ..., (r_last, +∞) and the roots */
    for (i = 0; i <= nr; i++) {
        double lo = i ? r[i - 1] : -INFINITY, hi = i < nr ? r[i] : INFINITY;
        double mid = (i == 0)   ? (nr ? r[0] - 1 : 0)
                   : (i == nr)  ? r[nr - 1] + 1
                   : (lo + hi) / 2;
        int in = holds(poly_real(degree, coef, mid), type);
        if (in) {
            /* join with the previous piece when the root between them also counts */
            if (k > 0 && out[k - 1].hi_inf == 0 && out[k - 1].hi == lo && closed) {
                out[k - 1].hi = hi;
                out[k - 1].hi_inf = (i == nr);
                out[k - 1].hi_closed = closed;
                continue;
            }
            if (k >= max) { st->err = ERR_RANGE; return k; }
            out[k].lo = lo; out[k].hi = hi;
            out[k].lo_inf = (i == 0); out[k].hi_inf = (i == nr);
            out[k].lo_closed = closed; out[k].hi_closed = closed;
            k++;
        } else if (closed && i < nr) {
            /* the root itself: a single point where the polynomial touches 0 */
            double next_mid = (i + 1 == nr) ? r[i] + 1 : (r[i] + r[i + 1]) / 2;
            int next_in = holds(poly_real(degree, coef, next_mid), type);
            if (!next_in) {
                if (k >= max) { st->err = ERR_RANGE; return k; }
                out[k].lo = out[k].hi = r[i];
                out[k].lo_inf = out[k].hi_inf = 0;
                out[k].lo_closed = out[k].hi_closed = 1;
                k++;
            }
        }
    }
    if (k == 1 && out[0].lo_inf && out[0].hi_inf) { *all_real = 1; }
    (void)scale;
    return k;
}

/* ================================================================ table */

int table_make(const char *f, const char *g, double start, double end, double step,
               double xs[], double fx[], double gx[], int fx_ok[], int gx_ok[], CwStatus *st)
{
    int n, i, has_g = g && g[0];
    st->err = ERR_NONE;
    if (step == 0 || (end - start) / step < 0) { st->err = ERR_RANGE; return 0; }
    n = (int)floor((end - start) / step + 1e-9) + 1;
    if (n > TABLE_MAX) { st->err = ERR_RANGE; return 0; }
    for (i = 0; i < n; i++) {
        CwStatus s1 = { ERR_NONE, -1 };
        Value v;
        xs[i] = start + i * step;
        if (fabs(xs[i]) < 1e-12 * fabs(step)) xs[i] = 0;
        fx_ok[i] = gx_ok[i] = 0;
        if (f && f[0]) {
            v = eval_with_var(f, VAR_X, xs[i], &s1);
            if (s1.err == ERR_SYNTAX || s1.err == ERR_STACK) { *st = s1; return 0; }
            if (s1.err == ERR_NONE && val_is_real(&v)) { fx[i] = val_to_double(&v); fx_ok[i] = 1; }
        }
        if (has_g) {
            CwStatus s2 = { ERR_NONE, -1 };
            v = eval_with_var(g, VAR_X, xs[i], &s2);
            if (s2.err == ERR_SYNTAX || s2.err == ERR_STACK) { *st = s2; return 0; }
            if (s2.err == ERR_NONE && val_is_real(&v)) { gx[i] = val_to_double(&v); gx_ok[i] = 1; }
        }
    }
    return n;
}

/* ================================================================ ratio */

/* A:B = X:D  ->  X = A·D / B        A:B = C:X  ->  X = B·C / A */
double ratio_solve(double a, double b, double cd, int unknown, CwStatus *st)
{
    if (a == 0 || b == 0 || cd == 0) { st->err = ERR_MATH; return 0; }
    return unknown == 0 ? a * cd / b : b * cd / a;
}

/* ================================================================ units
 * value in the base unit = value × factor + offset
 * (base units: m, m², L, kg, m/s, Pa, J, W, °C, s, rad, B) */
const UnitInfo cw_units[] = {
    /* length */
    { "mm", "millimetre", "Length", 1e-3, 0 },   { "cm", "centimetre", "Length", 1e-2, 0 },
    { "m", "metre", "Length", 1, 0 },             { "km", "kilometre", "Length", 1e3, 0 },
    { "in", "inch", "Length", 0.0254, 0 },        { "ft", "foot", "Length", 0.3048, 0 },
    { "yd", "yard", "Length", 0.9144, 0 },        { "mile", "mile", "Length", 1609.344, 0 },
    { "n mile", "nautical mile", "Length", 1852, 0 },
    { "pc", "parsec", "Length", 3.0856775814913673e16, 0 },
    { "ly", "light year", "Length", 9.4607304725808e15, 0 },
    /* area */
    { "cm²", "square centimetre", "Area", 1e-4, 0 }, { "m²", "square metre", "Area", 1, 0 },
    { "km²", "square kilometre", "Area", 1e6, 0 },   { "ft²", "square foot", "Area", 0.09290304, 0 },
    { "acre", "acre", "Area", 4046.8564224, 0 },     { "ha", "hectare", "Area", 1e4, 0 },
    { "katha", "katha (Bangladesh)", "Area", 66.8901888, 0 },
    { "bigha", "bigha (Bangladesh)", "Area", 1337.803776, 0 },
    { "decimal", "decimal (shotangsho)", "Area", 40.468564224, 0 },
    /* volume */
    { "mL", "millilitre", "Volume", 1e-3, 0 },    { "L", "litre", "Volume", 1, 0 },
    { "m³", "cubic metre", "Volume", 1e3, 0 },
    { "gal(US)", "US gallon", "Volume", 3.785411784, 0 },
    { "gal(UK)", "UK gallon", "Volume", 4.54609, 0 },
    { "fl oz(US)", "US fluid ounce", "Volume", 0.0295735295625, 0 },
    /* mass */
    { "mg", "milligram", "Mass", 1e-6, 0 },       { "g", "gram", "Mass", 1e-3, 0 },
    { "kg", "kilogram", "Mass", 1, 0 },           { "t", "tonne", "Mass", 1e3, 0 },
    { "oz", "ounce", "Mass", 0.028349523125, 0 }, { "lb", "pound", "Mass", 0.45359237, 0 },
    { "tola", "tola", "Mass", 0.0116638038, 0 },  { "mon", "mon (maund, Bangladesh)", "Mass", 37.3242, 0 },
    /* velocity */
    { "m/s", "metre per second", "Velocity", 1, 0 },
    { "km/h", "kilometre per hour", "Velocity", 1 / 3.6, 0 },
    { "mile/h", "mile per hour", "Velocity", 0.44704, 0 },
    { "knot", "knot", "Velocity", 1852.0 / 3600.0, 0 },
    /* pressure */
    { "Pa", "pascal", "Pressure", 1, 0 },          { "kPa", "kilopascal", "Pressure", 1e3, 0 },
    { "atm", "standard atmosphere", "Pressure", 101325, 0 },
    { "mmHg", "millimetre of mercury", "Pressure", 133.322387415, 0 },
    { "kgf/cm²", "kilogram-force per cm²", "Pressure", 98066.5, 0 },
    { "lbf/in²", "pound-force per in² (psi)", "Pressure", 6894.757293168, 0 },
    { "bar", "bar", "Pressure", 1e5, 0 },
    /* energy */
    { "J", "joule", "Energy", 1, 0 },              { "kJ", "kilojoule", "Energy", 1e3, 0 },
    { "cal", "calorie", "Energy", 4.184, 0 },      { "kcal", "kilocalorie", "Energy", 4184, 0 },
    { "kgf·m", "kilogram-force metre", "Energy", 9.80665, 0 },
    { "kWh", "kilowatt hour", "Energy", 3.6e6, 0 },
    { "eV", "electronvolt", "Energy", 1.602176634e-19, 0 },
    /* power */
    { "W", "watt", "Power", 1, 0 },                { "kW", "kilowatt", "Power", 1e3, 0 },
    { "hp", "horsepower", "Power", 745.69987158227022, 0 },
    /* temperature */
    { "°C", "degree Celsius", "Temperature", 1, 0 },
    { "°F", "degree Fahrenheit", "Temperature", 5.0 / 9.0, -32.0 * 5.0 / 9.0 },
    { "K", "kelvin", "Temperature", 1, -273.15 },
    /* time */
    { "s", "second", "Time", 1, 0 },               { "min", "minute", "Time", 60, 0 },
    { "h", "hour", "Time", 3600, 0 },              { "day", "day", "Time", 86400, 0 },
    { "week", "week", "Time", 604800, 0 },         { "year", "year (365.25 days)", "Time", 31557600, 0 },
    /* angle */
    { "rad", "radian", "Angle", 1, 0 },            { "deg", "degree", "Angle", M_PI / 180, 0 },
    { "grad", "gradian", "Angle", M_PI / 200, 0 },
    /* data */
    { "bit", "bit", "Data", 0.125, 0 },            { "B", "byte", "Data", 1, 0 },
    { "KB", "kilobyte (1024 B)", "Data", 1024, 0 }, { "MB", "megabyte", "Data", 1048576, 0 },
    { "GB", "gigabyte", "Data", 1073741824, 0 },   { "TB", "terabyte", "Data", 1099511627776.0, 0 },
};
const int cw_unit_count = (int)(sizeof cw_units / sizeof cw_units[0]);

int unit_convert(double v, int from, int to, double *out)
{
    double base;
    if (from < 0 || to < 0 || from >= cw_unit_count || to >= cw_unit_count) return 0;
    if (strcmp(cw_units[from].group, cw_units[to].group) != 0) return 0;
    base = v * cw_units[from].factor + cw_units[from].offset;
    *out = (base - cw_units[to].offset) / cw_units[to].factor;
    if (fabs(*out - round(*out)) < 1e-10 * fmax(1.0, fabs(*out))) *out = round(*out);
    return 1;
}
