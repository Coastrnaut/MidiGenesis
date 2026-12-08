#pragma once
// Python-equal elementary functions (MG-898, Round 7 stats parity): the values CPython 3.12's `math` module returns, so
// the C++ port of scripts/experiments/stats.py can be compared with the Python oracle bit for bit.
//
// CPython computes exp, erfc, log, log1p, sqrt, pow, atanh, tanh, sin and cos by calling the C runtime, and lgamma with
// its own Lanczos routine (Modules/mathmodule.c m_lgamma). These functions make the same calls (one entry point, so no
// other stats code calls <cmath> transcendental functions directly) and port m_lgamma exactly.
//
// Platform note (measured 2026-12-07, specs/898-*/research.md D1): on Windows x64 with the dynamic C runtime (ucrtbase,
// the project default) every value equals Python's; the C runtime exp is not correctly rounded (82 of 20,000 values
// differ from the correctly rounded result), so no C-runtime-independent implementation could equal Python there. On
// another platform, or another ucrtbase version, the same calls reach that C library, so the values are not portable:
// the pins record the runtime they were made with (tests/r6/stats/r7/pins/crt.json, read through
// mg::platform::mathRuntime()); on another runtime core.r7_stats_python_math compares within 4 ULP and every decision
// identical (docs/lab/paper/v2/reproduction-rules.md section 2a, chore C42), never as bit equality and never with the
// absolute 1e-7 tolerance. Qt-free, part of mg_core.
namespace mg::pymath {

double exp(double x);
double erfc(double x);
double lgamma(double x);  // CPython m_lgamma: +inf at the poles (non-positive integers), 0 at 1 and 2
double log(double x);
double log1p(double x);
double sqrt(double x);
double pow(double x, double y);  // float ** float as CPython computes it for finite operands
double atanh(double x);
double tanh(double x);
double sin(double x);
double cos(double x);

}  // namespace mg::pymath
