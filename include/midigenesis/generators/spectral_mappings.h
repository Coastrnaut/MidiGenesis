#pragma once
// MG-242 spectral and acoustic mappings: five seeded, bounded strategies built on exact, idealised physics with
// controlled pitch quantization: equal temperament (A4 = 440 Hz), nearest-note quantization with the error in cents
// (partials admitted only within 30 cents), harmonic and stiff-string partials (f_n = n f0 sqrt(1 + B n^2)), ideal
// fixed-fixed string mode shapes and the beat of two close tones. No audio is analysed. Pure C++20, no Qt.
// See specs/242-mg-242-spectral-and-acoustic-mappings.
#include <string>
#include <utility>
#include <vector>

#include "midigenesis/generators/math.h"

namespace mg::gen::sac {

inline constexpr int kMinBars = 2;
inline constexpr int kMinSpan = 12;       // high - low
inline constexpr int kMaxSteps = 8192;    // half-beat steps per run
inline constexpr int kMaxPartial = 64;    // partials examined per bar
inline constexpr double kToleranceCents = 30.0;

// 440 * 2^((note - 69) / 12) Hz.
double noteFrequency(double note);
// Nearest equal-tempered note of hz (exact halves round up) and the error 100 (m - note) cents, m the real note number.
struct Quantized { int note; double cents; };
Quantized quantize(double hz);
// Stiff-string partial n of fundamental f0: n f0 sqrt(1 + B n^2); B = 0 gives the harmonic series.
double partialFrequency(double f0, int n, double B);
// Partials 1..64 whose nearest note lies in [low, high] within 30 cents, keeping the lowest n per note, ordered by n.
struct Partial { int n; double hz; int note; double cents; };
std::vector<Partial> admissiblePartials(double f0, double B, int low, int high);
// Largest note <= low - 24 with pitch class rootPc, or -1 when none exists.
int virtualFundamental(int rootPc, int low);
// Ideal fixed-fixed string mode shape sin(n pi x), x in [0, 1].
double modeShape(int n, double x);
// Beat frequency of two tones: |f1 - f2|.
double beatFrequency(double f1, double f2);

// Original fixtures.
const std::vector<double>& stiffnessFixture();               // {0.0004, 0.0008, 0.0016}
const std::vector<std::pair<int, int>>& periodPairs();       // {(2,3), (3,4), (3,5), (2,5), (4,5)} half beats
const std::vector<int>& detuningCents();                     // {3, 5, 8}
const std::vector<double>& initialPhases();                  // {0, 1/4, 1/2, 3/4} beat cycles

// The notes strategy `id` renders from the same stream the registered strategy receives.
Result<std::vector<Note>> spectralMappingStrategy(const std::string& id, const StrategyInput& in, RandomStream& rng);

// Appends the five MG-242 strategies (sa_*). Called at the end of registerBuiltinStrategies.
void registerSpectralMappingStrategies(GeneratorRegistry& r);

}  // namespace mg::gen::sac
