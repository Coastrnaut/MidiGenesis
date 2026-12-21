// Portable, bit-reproducible sin, cos, log (RP-179, claim C20), exp, exp2 and pow (MG-3786); see include/midigenesis/core/portable_math.h.
// Algorithms and coefficients follow fdlibm 5.3 (Sun Microsystems, freely redistributable) as kept in musl libc
// (__rem_pio2 medium-size Cody-Waite reduction, __sin, __cos, log, exp); this is an original transcription restricted to
// IEEE basic operations, std::frexp, std::ldexp, std::fmod and std::floor, all of which are exact or correctly rounded.
#include "midigenesis/core/portable_math.h"

#include <cfloat>
#include <cmath>
#include <cstdint>
#include <limits>

// Chore C18: src/CMakeLists.txt compiles this file with precise floating point in every configuration (/fp:precise;
// -fno-fast-math -ffp-contract=off). The pragmas below keep it precise even if it is built with fast-math anyway:
// float_control(precise) restores value-safe semantics (no reassociation, no contraction) up to the matching pop at
// the end of the file.
#if defined(_MSC_VER) || defined(__clang__)
#pragma float_control(precise, on, push)
#endif
#if defined(_MSC_VER) && !defined(__clang__)
#pragma fp_contract(off)
#elif defined(__clang__)
#pragma STDC FP_CONTRACT OFF
#endif

static_assert(std::numeric_limits<double>::is_iec559, "portable_math needs IEEE 754 binary64 doubles");
#if defined(_MSC_VER) && !defined(__clang__) && FLT_EVAL_METHOD == -1 && (defined(_M_X64) || defined(_M_ARM64))
// /fp:fast reached this file despite the per-file /fp:precise: FLT_EVAL_METHOD is then -1 (indeterminate), but x64
// and ARM64 have no x87 unit and float_control(precise) above forbids wider or reassociated evaluation.
#else
static_assert(FLT_EVAL_METHOD == 0, "portable_math needs binary64 evaluation (no x87 extended precision)");
#endif

namespace mg::pmath {
namespace {

// pi/2 split into 33-bit pieces (pio2_k) with tails (pio2_kt); k * pio2_k is exact for |k| <= 2^20 (fdlibm).
constexpr double kInvPio2 = 6.36619772367581382433e-01;
constexpr double kPio2_1 = 1.57079632673412561417e+00;
constexpr double kPio2_2 = 6.07710050630396597660e-11;
constexpr double kPio2_2t = 2.02226624879595063154e-21;
constexpr double kPio2_3 = 2.02226624871116645580e-21;
constexpr double kPio2_3t = 8.47842766036889956997e-32;

constexpr double kS1 = -1.66666666666666324348e-01;
constexpr double kS2 = 8.33333333332248946124e-03;
constexpr double kS3 = -1.98412698298579493134e-04;
constexpr double kS4 = 2.75573137070700676789e-06;
constexpr double kS5 = -2.50507602534068634195e-08;
constexpr double kS6 = 1.58969099521155010221e-10;

constexpr double kC1 = 4.16666666666666019037e-02;
constexpr double kC2 = -1.38888888888741095749e-03;
constexpr double kC3 = 2.48015872894767294178e-05;
constexpr double kC4 = -2.75573143513906633035e-07;
constexpr double kC5 = 2.08757232129817482790e-09;
constexpr double kC6 = -1.13596475577881948265e-11;

constexpr double kLn2Hi = 6.93147180369123816490e-01;
constexpr double kLn2Lo = 1.90821492927058770002e-10;
constexpr double kLg1 = 6.666666666666735130e-01;
constexpr double kLg2 = 3.999999999940941908e-01;
constexpr double kLg3 = 2.857142874366239149e-01;
constexpr double kLg4 = 2.222219843214978396e-01;
constexpr double kLg5 = 1.818357216161805012e-01;
constexpr double kLg6 = 1.531383769920937332e-01;
constexpr double kLg7 = 1.479819860511658591e-01;
// exp (fdlibm e_exp.c)
constexpr double kP1 = 1.66666666666666019037e-01;
constexpr double kP2 = -2.77777777770155933842e-03;
constexpr double kP3 = 6.61375632143793436117e-05;
constexpr double kP4 = -1.65339022054652515390e-06;
constexpr double kP5 = 4.13813679705723846039e-08;
constexpr double kSqrtHalf = 7.07106781186547524401e-01;

constexpr double kTwoPi = 6.283185307179586476925286766559;

// sin on [-pi/4, pi/4] of the reduced argument x + y (y the tail).
double kernelSin(double x, double y) {
    const double z = x * x;
    const double w = z * z;
    const double r = kS2 + z * (kS3 + z * kS4) + z * w * (kS5 + z * kS6);
    const double v = z * x;
    return x - ((z * (0.5 * y - v * r) - y) - v * kS1);
}

// cos on [-pi/4, pi/4] of the reduced argument x + y.
double kernelCos(double x, double y) {
    const double z = x * x;
    double w = z * z;
    const double r = z * (kC1 + z * (kC2 + z * kC3)) + w * w * (kC4 + z * (kC5 + z * kC6));
    const double hz = 0.5 * z;
    w = 1.0 - hz;
    return w + (((1.0 - w) - hz) + (z * r - x * y));
}

// x = n * pi/2 + (y0 + y1), |y0 + y1| <= pi/4 (about); returns n mod 4. Three Cody-Waite steps (about 151 bits of pi/2)
// for |x| <= kTrigExactRange; beyond it the same steps run and the result stays deterministic but loses accuracy.
int reduce(double x, double& y0, double& y1) {
    const double fn = std::floor(x * kInvPio2 + 0.5);
    // kPio2_1t is not used: kPio2_2 + kPio2_2t carry the same bits further (fdlibm's second and third rounds).
    double r = x - fn * kPio2_1;
    double t = r;
    double w = fn * kPio2_2;
    r = t - w;
    w = fn * kPio2_2t - ((t - r) - w);
    t = r;
    w = fn * kPio2_3;
    r = t - w;
    w = fn * kPio2_3t - ((t - r) - w);
    y0 = r - w;
    y1 = (r - y0) - w;
    // fn is an exact integer; its low two bits give the quadrant (fmod of an exact integer by 4 is exact).
    const double q = std::fmod(fn, 4.0);
    return static_cast<int>(q < 0 ? q + 4.0 : q);
}

}  // namespace

double sin(double x) {
    if (!std::isfinite(x)) return x - x;
    double y0 = 0, y1 = 0;
    switch (reduce(x, y0, y1)) {
        case 0: return kernelSin(y0, y1);
        case 1: return kernelCos(y0, y1);
        case 2: return -kernelSin(y0, y1);
        default: return -kernelCos(y0, y1);
    }
}

double cos(double x) {
    if (!std::isfinite(x)) return x - x;
    double y0 = 0, y1 = 0;
    switch (reduce(x, y0, y1)) {
        case 0: return kernelCos(y0, y1);
        case 1: return -kernelSin(y0, y1);
        case 2: return -kernelCos(y0, y1);
        default: return kernelSin(y0, y1);
    }
}

double log(double x) {
    if (std::isnan(x)) return x;
    if (x < 0) return std::numeric_limits<double>::quiet_NaN();
    if (x == 0) return -std::numeric_limits<double>::infinity();
    if (std::isinf(x)) return x;
    int e = 0;
    double m = std::frexp(x, &e);  // exact: x = m * 2^e, m in [0.5, 1)
    if (m < kSqrtHalf) {
        m = m + m;  // exact
        e -= 1;
    }
    const double f = m - 1.0;  // exact (Sterbenz), m in [sqrt(1/2), sqrt(2))
    const double hfsq = 0.5 * f * f;
    const double s = f / (2.0 + f);
    const double z = s * s;
    const double w = z * z;
    const double t1 = w * (kLg2 + w * (kLg4 + w * kLg6));
    const double t2 = z * (kLg1 + w * (kLg3 + w * (kLg5 + w * kLg7)));
    const double rr = t2 + t1;
    const double dk = static_cast<double>(e);
    return s * (hfsq + rr) + dk * kLn2Lo - hfsq + f + dk * kLn2Hi;
}

double log2(double x) {
    if (std::isnan(x) || x <= 0 || std::isinf(x)) return log(x);
    int e = 0;
    const double m = std::frexp(x, &e);  // exact: x = m * 2^e, m in [0.5, 1)
    if (m == 0.5) return static_cast<double>(e - 1);  // a power of two: exact integer
    return log(x) * 1.4426950408889634;               // 1 / ln 2, correctly rounded
}

double sqrt(double x) { return std::sqrt(x); }

double exp(double x) {
    if (std::isnan(x)) return x;
    if (x > 7.09782712893383973096e+02) return std::numeric_limits<double>::infinity();
    if (x < -7.45133219101941108420e+02) return 0.0;
    // x = k ln 2 + (hi - lo), |hi - lo| <= ln 2 / 2; k * kLn2Hi is exact.
    const double k = std::floor(x * 1.44269504088896338700e+00 + 0.5);
    const double hi = x - k * kLn2Hi, lo = k * kLn2Lo;
    const double r = hi - lo, z = r * r;
    const double c = r - z * (kP1 + z * (kP2 + z * (kP3 + z * (kP4 + z * kP5))));
    const double y = 1.0 + (r * c / (2.0 - c) - lo + hi);
    return std::ldexp(y, static_cast<int>(k));  // exact, or rounded once below the normal range
}

double exp2(double x) {
    if (std::isnan(x)) return x;
    if (x > 1100) return std::numeric_limits<double>::infinity();
    if (x < -1100) return 0.0;
    const double n = std::floor(x + 0.5);
    return std::ldexp(exp((x - n) * 6.93147180559945286227e-01), static_cast<int>(n));  // x - n is exact
}

double pow(double x, double y) {
    if (y == 0 || x == 1) return 1.0;
    if (std::isnan(x) || std::isnan(y)) return x + y;
    const bool whole = std::floor(y) == y;
    if (whole && std::fabs(y) <= 64) {
        double r = 1.0, b = x;
        for (int n = static_cast<int>(std::fabs(y)); n > 0; n >>= 1) {
            if (n & 1) r = r * b;
            if (n > 1) b = b * b;
        }
        return y < 0 ? 1.0 / r : r;
    }
    if (x < 0 && !whole) return std::numeric_limits<double>::quiet_NaN();
    if (x == -1) return std::fmod(y, 2.0) == 0 ? 1.0 : -1.0;
    if (x == 0) return y < 0 ? std::numeric_limits<double>::infinity() : 0.0;
    const double r = exp(y * log(std::fabs(x)));
    return x < 0 && std::fmod(y, 2.0) != 0 ? -r : r;
}

double boxMuller(double u1, double u2) {
    return std::sqrt(-2.0 * log(u1)) * cos(kTwoPi * u2);
}

}  // namespace mg::pmath

#if defined(_MSC_VER) || defined(__clang__)
#pragma float_control(pop)
#endif
