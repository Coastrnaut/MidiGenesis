#pragma once
// MG-237 integer sequence research: six bounded strategies driven by classical integer sequences, each computed here
// from its mathematical definition (no OEIS table is bundled; A-numbers are cited for identification only, see the
// spec research.md): prime gaps (OEIS A001223), Golomb's sequence (A001462), van der Corput radical inverse (base 2:
// A030101/A030102 numerators/denominators), Beatty sequences floor(n sqrt 2) (A001951) and floor(n phi) (A000201),
// Stern's diatomic / Calkin-Wilf pairs (A002487) and the Rudin-Shapiro sequence (A020985). Pure C++20,
// deterministic, bounded; no Qt.
#include <cstdint>
#include <string>
#include <utility>
#include <vector>

#include "midigenesis/generators/math.h"

namespace mg::gen::intseq {

inline constexpr int kMinBars = 2;
inline constexpr int kMinSpan = 12;  // high - low

// ---- sequences (definitions only) ----
std::vector<int> primeGaps(int count);                                        // p(k+1) - p(k), k = 1.. (2, 3, 5, ...)
int golomb(int n);                                                            // n >= 1; a(1) = 1, a(n) = 1 + a(n - a(a(n - 1)))
std::pair<std::int64_t, std::int64_t> vanDerCorput(std::int64_t n, int base);  // radical inverse as numerator / base^digits
std::int64_t beattySqrt2(std::int64_t n);                                     // floor(n * sqrt(2)), exact integer arithmetic
std::int64_t beattyPhi(std::int64_t n);                                       // floor(n * (1 + sqrt(5)) / 2), exact
std::int64_t sternDiatomic(std::int64_t n);                                   // a(0) = 0, a(1) = 1, a(2n) = a(n), a(2n+1) = a(n) + a(n+1)
int rudinShapiro(std::int64_t n);                                             // (-1)^(number of overlapping "11" in binary n)

// The notes strategy `id` renders from the same stream the registered strategy receives.
Result<std::vector<Note>> integerSequenceStrategy(const std::string& id, const StrategyInput& in, RandomStream& rng);

// Appends the six MG-237 strategies (is_*). Called at the end of registerBuiltinStrategies.
void registerIntegerSequenceStrategies(GeneratorRegistry& r);

}  // namespace mg::gen::intseq
