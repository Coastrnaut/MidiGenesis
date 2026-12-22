#pragma once
// Portable, bit-reproducible transcendental functions (RP-179, claim C20: cross-platform determinism).
//
// IEEE 754 fixes the results of + - * / and sqrt (correctly rounded) but not of sin, cos or log, so the C math library
// may return different last bits on another compiler, CPU or runtime-library version (the Windows UCRT is serviced
// with the operating system). Seeded generation paths that feed such values into thresholds or iterated chaotic maps
// therefore promised "same seed, same song" only for one toolchain. These functions are built from IEEE basic
// operations, exponent extraction with std::frexp (exact), floor and fmod (exact), with fixed fdlibm/musl
// polynomial coefficients evaluated in a fixed order, so every conforming binary64 platform returns the same bits.
//
// Requirements on the build: binary64 evaluation (FLT_EVAL_METHOD == 0, checked at compile time) and no contraction
// of a*b+c into fused multiply-add inside src/core/portable_math.cpp (MSVC /fp:precise does not contract; the source
// sets the contraction pragmas and mg_core passes -ffp-contract=off to GCC/Clang).
//
// Accuracy (documented bound, checked by tests/core_standalone/portable_math_check.cpp against committed reference
// values):
//   sin, cos: |x| <= kTrigExactRange: absolute error <= kTrigMaxAbsError (2.3e-16, about 1 ulp of 1.0) against the
//             true value. Beyond that range the result is still deterministic but the Cody-Waite reduction loses
//             accuracy; NaN or infinite input gives NaN.
//   log:      x > 0 finite (subnormals included): relative error <= kLogMaxRelError (2.3e-16, about 1 ulp);
//             log(0) = -inf, log(x < 0) = NaN, log(+inf) = +inf, log(NaN) = NaN.
// Musical use: these values become MIDI ticks (480 per beat), velocities (1..127), scale ranks and probabilities, all
// rounded or compared with thresholds at least 1e-3 apart in scale, so an error of 1e-16 relative only matters at an
// exact tie, and a tie is now resolved identically everywhere.
namespace mg::pmath {

inline constexpr double kTrigExactRange = 524288.0 * 1.5707963267948966;  // 2^19 * pi / 2 (fdlibm medium range)
inline constexpr double kTrigMaxAbsError = 2.3e-16;
inline constexpr double kLogMaxRelError = 2.3e-16;

double sin(double x);
double cos(double x);
double log(double x);
// MG-1246: base-2 logarithm, exact (an integer) for powers of two via frexp, otherwise log(x) * (1 / ln 2), so it is
// deterministic everywhere (error within about 2 ulp); special values as log.
double log2(double x);
// MG-1246: square root. IEEE 754 requires sqrt to be correctly rounded, so std::sqrt is already identical on every
// conforming platform; this wrapper exists so generator code has one portable math entry point.
double sqrt(double x);

// MG-3786. exp: relative error at most kExpMaxRelError; infinity above 709.78, 0 below -745.14, NaN stays.
inline constexpr double kExpMaxRelError = 2.3e-16;
double exp(double x);
// Exact for whole numbers; otherwise relative error at most kPowMaxRelError for |x| <= 60.
inline constexpr double kPowMaxRelError = 1e-14;
double exp2(double x);
// pow(x, 0) = 1. Whole y with |y| <= 64: repeated multiplication (a square is x * x). x < 0 with a broken y: NaN. x = 0: 0 for
// y > 0, infinity for y < 0. Otherwise exp(y * log |x|): relative error at most kPowMaxRelError for |y * log x| <= 40.
double pow(double x, double y);

// Standard normal sample from two uniforms by Box-Muller: sqrt(-2 log u1) cos(2 pi u2), u1 in (0, 1].
double boxMuller(double u1, double u2);

}  // namespace mg::pmath
