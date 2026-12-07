#pragma once
// C++ port of scripts/experiments/stats.py (Round 7 group G7a/G7b, MG-898..MG-905). stats.py stays the parity oracle
// (governance.r6_stats_parity) and keeps its method bindings until MG-905 re-binds them; every function here returns
// exactly what its stats.py namesake returns (same keys, same int/float types, same bits on the primary platform).
//
// Determinism (round7-plan.md section 3, criteria 1-3): elementary functions only through midigenesis/core/python_math.h;
// sums as CPython 3.12 `sum()` (pySum) or as stats.py's hand loops (plainSum); draws only from mg::RandomStream
// (xoshiro256**, the bootstrap) and PyRandom (the random.Random port: power, permutation, multiverse); never a standard
// library distribution or engine (governance.r7_stats_no_std_distributions). Qt-free, network-free, part of mg_core.
#include <cstddef>
#include <cstdint>
#include <functional>
#include <string>
#include <utility>
#include <vector>

#include "midigenesis/core/json.h"
#include "midigenesis/core/random.h"

namespace mg::xstats {

// ---------------------------------------------------------------- registered constants (stats.py names; MG-898 B1)
inline constexpr int kExactLimit = 300;
inline constexpr int kBootstrapResamples = 10000;
inline constexpr std::uint64_t kBootstrapSeed = 20261203;
inline constexpr double kAlphaTost = 0.05;
inline constexpr std::uint64_t kPowerSeed = 20261203;
inline constexpr int kPowerReps = 10000;
inline constexpr double kPowerTarget = 0.8;
inline constexpr double kDefaultIcc = 0.3;
inline constexpr std::uint64_t kMultiverseSeed = 20261203;
inline constexpr int kMultiverseLimit = 512;
inline constexpr int kMultiverseResamples = 1999;
inline constexpr int kPermutationExactMax = 16;
inline constexpr int kPermutationFlips = 9999;
inline constexpr double kMaxUnknownShare = 0.2;
inline constexpr double kRedundantRho = 0.8;
inline constexpr double kDeadZoneTol = 1e-12;
inline constexpr double kCoverageTarget = 0.93;
inline constexpr double kToleranceClosed = 1e-6;
inline constexpr double kToleranceResampled = 0.01;
inline constexpr double kWilsonZ = 1.959963984540054;

// {"NAME": value} of every registered constant, values as stats.py has them (ints stay ints).
Json registeredConstants();
// [(validated method id, stats.py function)] in stats.py VALIDATED_METHODS order.
const std::vector<std::pair<std::string, std::string>>& validatedMethods();

// ---------------------------------------------------------------- numbers as Python computes and prints them
// CPython 3.12 sum() over floats: Neumaier compensation, final correction only when it is non-zero and finite.
double pySum(const std::vector<double>& v);
// stats.py's explicit loops (`for x in v: total += x`): plain left to right.
double plainSum(const std::vector<double>& v);
// Python repr(float) and format(x, "g").
std::string pyRepr(double x);
std::string pyFormatG(double x);
// True when a JSON value counts as a number for stats.py's `isinstance(x, (int, float))` (bools included).
bool isPyNumber(const Json& v);
double pyNumber(const Json& v);  // float(x) of such a value

// ---------------------------------------------------------------- random.Random port (CPython 3.12, MT19937)
class PyRandom {
public:
    explicit PyRandom(std::uint64_t seed = 0) { seed_(seed); }
    void seed(std::uint64_t s) { seed_(s); }
    std::uint32_t genrand();                 // one 32-bit MT output
    double random();                         // [0, 1), 53 bits
    std::uint64_t getrandbits(int k);        // 0 < k <= 64
    std::uint64_t randbelow(std::uint64_t n);  // _randbelow_with_getrandbits, n > 0
    std::uint64_t randrange(std::uint64_t start, std::uint64_t stop);  // start + randbelow(stop - start)
    double gauss(double mu = 0.0, double sigma = 1.0);
    // random.sample(range(n), k): the chosen indices in draw order (k <= n).
    std::vector<std::size_t> sampleIndices(std::size_t n, std::size_t k);

private:
    void seed_(std::uint64_t s);
    void initGenrand(std::uint32_t s);
    std::uint32_t mt_[624];
    int mti_ = 625;
    bool hasGauss_ = false;
    double gaussNext_ = 0.0;
};

// ---------------------------------------------------------------- resampling draws (stats.py `_draw`, `_resample`)
// A recorder sees every index a resampling routine draws: level 0 = unit or cluster index of the first stage, 1 = unit
// index inside a drawn cluster, 2 = a permutation flip (index 1 = flipped). Set it with DrawRecordScope (tests only).
using DrawRecorder = std::function<void(int level, std::size_t index)>;
class DrawRecordScope {
public:
    explicit DrawRecordScope(DrawRecorder r);
    ~DrawRecordScope();
    DrawRecordScope(const DrawRecordScope&) = delete;
    DrawRecordScope& operator=(const DrawRecordScope&) = delete;

private:
    DrawRecorder previous_;
};
void recordDraw(int level, std::size_t index);

// `_draw(rng, items)`: n indices drawn with replacement; one item takes no random number; `level` goes to the recorder.
std::vector<std::size_t> drawIndices(RandomStream& rng, std::size_t n, int level = 0);
// Two-stage cluster draw: cluster indices, then for each drawn cluster in order its unit indices; returns
// (cluster, unit) pairs in the order the units enter the resample.
std::vector<std::pair<std::size_t, std::size_t>> drawClusterUnits(RandomStream& rng, const std::vector<std::size_t>& clusterSizes);
// One sign-flip arrangement of the permutation test: flipped[i] = !(rng.random() < 0.5).
std::vector<bool> drawFlips(PyRandom& rng, std::size_t n);

}  // namespace mg::xstats
