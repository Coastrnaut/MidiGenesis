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
#include <limits>
#include <map>
#include <optional>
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
std::string pyFormatG(double x, int precision);  // format(x, ".<precision>g") (MG-904)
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
    double gammavariate(double alpha, double beta);  // MG-905: CPython 3.12 (Cheng; alpha == 1; Ahrens-Dieter GS)
    double betavariate(double alpha, double beta);   // MG-905: CPython 3.12 (0.0 when the first gamma draw is 0)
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

// ---------------------------------------------------------------- shared numerics (stats.py names; MG-899)
inline constexpr double kNaN = std::numeric_limits<double>::quiet_NaN();
double quantile7(std::vector<double> values, double p);   // Hyndman-Fan type 7; NaN without values
double mean(const std::vector<double>& v);                // stats.mean: plain loop; NaN without values
double median(const std::vector<double>& v);
std::vector<double> finite(const std::vector<double>& v); // `_finite`: the finite values as floats
double phi(double x);                                     // `_phi`
double phiInv(double p);                                  // `_phi_inv` (bisection, 200 steps)
double zOf(double level);                                 // `_z`
double binomCdf(std::int64_t k, std::int64_t n, double p);  // `_binom_cdf` (log space, CPython sum)
// "difference" / "equivalent within +/-m" / "difference but within margin" / "inconclusive"
std::string equivalenceOutcome(bool different, bool equivalent, double margin);
// `effect_row`: {effect, estimate, interval, level, method, n_units, n_clusters, zeros} plus `extra` keys.
Json effectRow(const std::string& effect, double estimate, double low, double high, const std::string& method,
               std::int64_t nUnits, std::int64_t nClusters, std::int64_t zeros, double level, const Json& extra = Json::object());

// ---------------------------------------------------------------- bootstrap engine (stats.py `_boot_values`; MG-899)
using Statistic = std::function<double(const std::vector<double>&)>;
struct BootValues {
    std::vector<double> values;   // statistics of the resamples that are defined
    std::int64_t undefined = 0;   // resamples whose statistic is NaN
};
BootValues bootValues(const Statistic& stat, int resamples, std::uint64_t seed, const std::vector<double>* units,
                      const std::vector<std::vector<double>>* clusters);
std::pair<double, double> limits(const std::vector<double>& vals, double level);  // `_limits`
Json percentileBootstrapCi(const std::vector<double>& units, const Statistic& stat, int resamples, std::uint64_t seed,
                           double level, const std::string& effect, std::int64_t zeros = 0);
Json clusterBootstrapCi(const std::vector<std::vector<double>>& clusters, const Statistic& stat, int resamples,
                        std::uint64_t seed, double level, const std::string& effect, std::int64_t zeros = 0);

// ---------------------------------------------------------------- paired tests and effects (MG-899)
// `_signed_ranks` + `wilcoxon_signed_rank`: keys pairs, zeros, n, w_plus, w_minus, p_two_sided, p_greater, p_less,
// exact, ties, min_attainable_p. zeroMethod "wilcox" or "pratt" (std::invalid_argument otherwise).
struct SignedRanks {
    std::vector<std::int64_t> doubled;
    double wPlus = 0.0, wMinus = 0.0;
    std::int64_t pairs = 0, zeros = 0;
    double tieCorrection = 0.0;
    bool ties = false, pratt = false;
};
SignedRanks signedRanks(const std::vector<double>& diffs, const std::string& zeroMethod = "wilcox");
Json wilcoxonSignedRank(const std::vector<double>& diffs, const std::string& zeroMethod = "wilcox");
double rankBiserial(const SignedRanks& r);
Json signTest(const std::vector<double>& diffs, const std::string& zeroMethod = "drop");  // keys n, positive, negative, zeros, p_*
// Sign-flip permutation test (keys n, mean, p_two_sided, exact, and flips and seed when sampled).
Json permutationTest(const std::vector<double>& diffs, std::uint64_t seed = kMultiverseSeed, int flips = kPermutationFlips);
double walshMedian(const std::vector<double>& d);
// `hodges_lehmann`: percentile (or, with clusters, cluster) bootstrap row of the Walsh median, zeros counted.
Json hodgesLehmann(const std::vector<double>& diffs, int resamples = kBootstrapResamples, std::uint64_t seed = kBootstrapSeed,
                   double level = 0.95);
Json hodgesLehmannClustered(const std::vector<std::vector<double>>& clusters, int resamples = kBootstrapResamples,
                            std::uint64_t seed = kBootstrapSeed, double level = 0.95);
// `hl_exact_interval`: ((low, high), C); (-inf, inf) and 0 when n is too small.
std::pair<std::pair<double, double>, std::int64_t> hlExactInterval(const std::vector<double>& diffs, double level = 0.90);
// `tost_paired` (margin must be a positive finite number: std::invalid_argument otherwise).
Json tostPaired(const std::vector<double>& diffs, double margin, bool marginIsInt = false);
// `power_wilcoxon` and `mde` over it (`mde` returns NaN where stats.py returns None).
Json powerWilcoxon(std::int64_t n, double effect, double alpha = 0.05, int reps = kPowerReps, std::uint64_t seed = kPowerSeed);
double mde(const std::function<double(double)>& powerOfEffect, double target = kPowerTarget, double lo = 0.0, double hi = 5.0,
           double tol = 0.005);

// ---------------------------------------------------------------- Python integers (MG-900)
// The exact non-negative integers stats.py gets from math.comb, integer sums and 2 ** n, with CPython's conversions:
// toDouble rounds half to even (PyLong_AsDouble) and raises std::overflow_error "int too large to convert to float"
// when the rounded value reaches 2^1024; trueDivide is `a / b` correctly rounded (long_true_divide, subnormals
// included; std::overflow_error "integer division result too large for a float", std::domain_error for b = 0).
class PyInt {
public:
    PyInt() = default;
    explicit PyInt(std::uint64_t v);
    static PyInt comb(std::uint32_t n, std::uint32_t k);  // math.comb (0 when k > n)
    static PyInt pow2(std::uint32_t n);                   // 2 ** n
    bool isZero() const { return limbs_.empty(); }
    std::size_t bitLength() const;
    int compare(const PyInt& o) const;                    // -1, 0, 1
    PyInt& operator+=(const PyInt& o);
    PyInt& operator-=(const PyInt& o);                    // requires *this >= o
    PyInt& mulSmall(std::uint32_t m);
    std::uint32_t divSmall(std::uint32_t d);              // in place; returns the remainder
    PyInt operator*(const PyInt& o) const;
    PyInt shiftedLeft(std::size_t bits) const;
    bool lowBitsNonZero(std::size_t bits) const;          // any of the lowest `bits` bits set
    std::uint64_t topBits(std::size_t shift) const;       // (value >> shift) when it fits in 64 bits
    double toDouble() const;
    static double trueDivide(const PyInt& a, const PyInt& b);
    std::string toString() const;                         // decimal
private:
    void trim();
    std::vector<std::uint32_t> limbs_;                    // little-endian base 2^32, no leading zero limb
};

// ---------------------------------------------------------------- proportions (stats.py names; MG-900)
// Python round(x, 6) of a finite float (correctly rounded decimal, half to even, parsed back); other values unchanged.
double pyRound6(double x);
std::pair<double, double> wilson(std::int64_t k, std::int64_t n, double z = kWilsonZ);  // (nan, nan) for n == 0
std::pair<double, double> clopperPearson(std::int64_t k, std::int64_t n, double level = 0.95);
// `binomial_exact`: {k, n, p0, p_two_sided, p_greater, p_less} or, without trials, NaN p values and reason "no trials".
Json binomialExact(std::int64_t k, std::int64_t n, double p0 = 0.5);
Json ruleOfThree(std::int64_t events, std::int64_t n);                   // {upper, n[, reason]}
double mcnemarExact(std::int64_t b, std::int64_t c, const std::string& alternative = "two-sided");
Json fisherExact(std::int64_t a, std::int64_t b, std::int64_t c, std::int64_t d);  // {table, p_two_sided, p_greater, p_less}
Json riskDifference(std::int64_t k1, std::int64_t n1, std::int64_t k2, std::int64_t n2, double level = 0.95);
// Newcombe 1998 paired score interval: method 8 (plain phi, id newcombe_paired_score) and method 10 (corrected phi
// numerator max(ad - bc - n/2, 0) when ad > bc, id newcombe_paired_score_m10; MG-1129).
Json pairedRiskDifference(std::int64_t a, std::int64_t b, std::int64_t c, std::int64_t d, double level = 0.95);
Json pairedRiskDifferenceM10(std::int64_t a, std::int64_t b, std::int64_t c, std::int64_t d, double level = 0.95);
Json mcnemarOddsRatio(std::int64_t b, std::int64_t c, double level = 0.95);
double powerBinomialLess(std::int64_t n, double p1, double p0, double alpha = 0.05);
double binomialMde(std::int64_t n, double p0, double alpha = 0.05, double power = kPowerTarget);  // NaN where stats.py gives None

// ---------------------------------------------------------------- association (stats.py names; MG-901)
// `_boot_values` over arbitrary units by index: each resample draws indices with drawIndices (units) or
// drawClusterUnits (clusters, as `_resample`), the statistic sees the drawn index list; NaN statistics are counted.
using IndexStatistic = std::function<double(const std::vector<std::size_t>&)>;
using ClusterIndexStatistic = std::function<double(const std::vector<std::pair<std::size_t, std::size_t>>&)>;
BootValues bootIndexed(const IndexStatistic& stat, int resamples, std::uint64_t seed, std::size_t units);
BootValues bootClusterIndexed(const ClusterIndexStatistic& stat, int resamples, std::uint64_t seed,
                              const std::vector<std::size_t>& clusterSizes);
std::vector<double> ranks(const std::vector<double>& xs);                      // `_ranks` (mid-ranks)
double spearman(const std::vector<double>& x, const std::vector<double>& y);   // NaN when undefined
double kendallTauB(const std::vector<double>& x, const std::vector<double>& y);
double pearsonR(const std::vector<double>& x, const std::vector<double>& y);
// spearman_row / kendall_row: pairs (x[i], y[i]) or clusters of pairs.
Json correlationRow(bool kendall, const std::vector<double>& x, const std::vector<double>& y,
                    const std::vector<std::vector<std::pair<double, double>>>* clusters, int resamples, std::uint64_t seed,
                    double level);
Json icc1(const std::vector<std::vector<double>>& groups, int resamples = kBootstrapResamples, std::uint64_t seed = kBootstrapSeed,
          double level = 0.95);
double aucMannWhitney(const std::vector<double>& high, const std::vector<double>& low);
double cliffsDelta(const std::vector<double>& high, const std::vector<double>& low);
// known_groups: per song (high values, low values), already `_finite`-filtered or raw (filtered here).
Json knownGroups(const std::vector<std::pair<std::vector<double>, std::vector<double>>>& songs, int resamples = kBootstrapResamples,
                 std::uint64_t seed = kBootstrapSeed, double level = 0.95);
// cohen_kappa over integer or string ratings (Json values, all of one kind; categories ordered by str()).
Json cohenKappa(const std::vector<Json>& rater1, const std::vector<Json>& rater2);
double tSf(double t, double df);
Json clusterMeanT(const std::vector<std::vector<double>>& clusters, double mu = 0.0);
// table: metric -> song -> value (NaN for None / unknown); std::map keeps Python's sorted order.
using MetricTable = std::map<std::string, std::map<std::string, double>>;
Json correlationMatrix(const MetricTable& table, double maxUnknown = kMaxUnknownShare, bool withPearson = false);
std::vector<double> jacobiEigenvalues(const std::vector<std::vector<double>>& matrix, double tol = 1e-14, int maxSweeps = 100);
Json averageLinkage(const std::vector<std::string>& names, const std::vector<std::vector<double>>& rho);  // [[a, b, h], ...]
Json clustersAt(const std::vector<std::string>& names, const std::vector<std::vector<double>>& rho, double minAbsRho = kRedundantRho);
Json effectiveNumber(const std::vector<std::string>& names, const std::vector<std::vector<double>>& rho);
Json effectiveNumberCi(const MetricTable& table, int resamples = kBootstrapResamples, std::uint64_t seed = kBootstrapSeed,
                       double level = 0.95);
// song_means: rows {song, metric, value}; returns the table and which (metric, song) cells are None.
MetricTable songMeans(const Json& records);
Json mtmm(const MetricTable& table, const std::map<std::string, std::string>& traits, const std::map<std::string, std::string>& methods);

// ---------------------------------------------------------------- multiplicity and BCa (MG-902)
// A Holm/BH cell: id (JSON integer index or string) and p (nullopt = not run, enters as p = 1).
using PCell = std::pair<Json, std::optional<double>>;
Json holm(const std::vector<PCell>& cells, double alpha = 0.05);  // stats.py `holm`: [{id, p, run, adjusted_p, rejected}]
Json bh(const std::vector<PCell>& cells, double q = 0.05);        // stats.py `bh`
// stats.py `adjust_families(reg, raw)`; reg and raw validated by the caller.
Json adjustFamilies(const Json& registry, const Json& raw);
// stats.py `bca_ci` (sensitivity only); clusters == nullptr means independent units.
Json bcaCi(const std::vector<double>& units, const Statistic& stat, int resamples, std::uint64_t seed, double level,
           const std::vector<std::vector<double>>* clusters, const std::string& effect = "statistic");

// ---------------------------------------------------------------- power, MDE and entry sizing (MG-903)
// stats.py power section (lines "Power and minimum detectable effect" to freeze_problem). Python exceptions surface as
// std::overflow_error ("int too large to convert to float", math.comb times a float) and std::domain_error ("float
// division by zero"); callers report them as the oracle error.
std::int64_t wilcoxonCritical(std::int64_t n, double alpha);  // `_wilcoxon_critical`; -1 where stats.py gives None
Json powerSign(std::int64_t n, double effect, double alpha = 0.05, int reps = kPowerReps, std::uint64_t seed = kPowerSeed);
Json powerMcnemar(std::int64_t n, double pB, double pC, double alpha = 0.05, const std::string& alternative = "greater");
Json powerTost(std::int64_t n, double margin, double effect = 0.0, double sd = 1.0, double alpha = 0.05);
Json retrodesign(double trueEffect, double se, double alpha = 0.05);  // type_m inf when trueEffect == 0
double wilsonHalfwidth(std::int64_t n, double p, double z = kWilsonZ);
double newcombeHalfwidth(std::int64_t n1, double p1, std::int64_t n2, double p2, double z = kWilsonZ);
double spearmanHalfwidth(std::int64_t n, double rho, double level = 0.95);  // NaN for n <= 3
double designEffect(double clusterSize, double icc = kDefaultIcc);
double effectiveN(double units, double clusterSize = 1, double icc = kDefaultIcc);
// `n_for_power`: smallest n in 2..nMax with power >= target (bisection); nullopt where stats.py gives None.
std::optional<std::int64_t> nForPower(const std::function<double(std::int64_t)>& powerOfN, double target = kPowerTarget,
                                      std::int64_t nMax = 5000);
// `size_entry(units_text, reps, seed, searches)` over the UTF-8 field text; same keys and int/float types.
Json sizeEntry(const std::string& unitsText, int reps = kPowerReps, std::uint64_t seed = kPowerSeed, bool searches = true);
std::optional<std::string> freezeProblem(const Json& sizing);  // `freeze_problem`
// The stats.py main id rule: upper(), lstrip("E"), lstrip("-"), digits -> "E%02d"; nullopt when not E-NN.
std::optional<std::string> normalizeEntryId(const std::string& given);
// freeze.py entry_texts + Entry fields: the value of `field` in the `## <id>` section of the experiments file text
// (CRLF read as LF); nullopt when the entry is missing, "" when the field is.
std::optional<std::string> entryField(const std::string& fileText, const std::string& id,
                                      const std::string& field = "Units, sample size and power or precision");
std::string pyReprString(const std::string& s);  // Python repr() of a str (UTF-8)

// ---------------------------------------------------------------- multiverse / specification curve (MG-904)
// Python json.dumps(value, sort_keys=True, ensure_ascii=True): indent < 0 gives separators (",", ":"); indent >= 0 the
// indented form (item separator ",", key separator ": "); floats as repr, NaN/Infinity as Python writes them.
std::string pyJsonDumps(const Json& value, int indent);
std::string pyFormatFixed(double x, int digits);   // f"{x:.<digits>f}"
std::string htmlEscape(const std::string& s);      // html.escape(s, quote=True)
std::string pyStr(const Json& v);                  // str(x) of a parsed JSON value
std::string pyReprJson(const Json& v);             // repr(x) of a parsed JSON value
std::string sha256Text(const std::string& bytes);  // hashlib.sha256(bytes).hexdigest()
// stats.py `validate_multiverse(decl, rows)`: the problems, empty when valid. Throws std::runtime_error where stats.py
// would raise (a raw row that is not an object, dimensions that are not a list).
std::vector<std::string> validateMultiverse(const Json& decl, const Json& rows);
// stats.py `specification_curve(decl, rows, frozen_estimate, frozen_source)` (mg.multiverse.curve/1).
Json specificationCurve(const Json& decl, const Json& rows, const Json& frozenEstimate, const std::string& frozenSource = "declaration");
std::string curveSvg(const Json& curve);           // stats.py `curve_svg(curve)`, byte for byte
// stats.py `{name: chosen for name, (_, chosen) in multiverse_dimensions(decl, rows).items()}` (MG-942, E39's
// zero_differences) and `analyse_specification(rows, options, decl, resamples)`: the specification row.
Json multiversePreregistered(const Json& decl, const Json& rows);
Json analyseSpecificationRow(const Json& rows, const Json& options, const Json& decl, int resamples);

// ---------------------------------------------------------------- method validation and re-binding (MG-905)
// stats.py REFERENCE_CALLS, check_reference, the coverage simulation and validated_methods, with the method ids bound to
// the C++ functions (Round 7 Q1 option A). stats.py stays the parity oracle.
struct MethodBinding {
    std::string id, oracle, cppFunction, command;
};
const std::vector<MethodBinding>& methodBindings();      // VALIDATED_METHODS order
Json referenceCall(const std::string& id, const Json& args);  // REFERENCE_CALLS[id](args); null Json for an unknown id
std::vector<std::string> checkReference(const Json& doc);     // `check_reference(doc)` failure texts
struct SimCell {
    int cell;
    std::string statistic;
    double icc;
    int k;
};
std::vector<SimCell> simCells();                               // `sim_cells()`
std::pair<bool, std::optional<bool>> simReplication(const SimCell& cell, int rep, int resamples = 999);
Json runSimulation(int workers = 4, int reps = 1000);          // `run_simulation()`: the coverage record
// `validated_methods(reference_dir, record)` re-bound: function = C++ name, plus command, oracle, deviations, notes.ported.
// record: the parsed coverage record or null Json.
Json validatedMethodsDocument(const std::string& referenceDir, const Json& record);

}  // namespace mg::xstats
