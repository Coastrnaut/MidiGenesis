// MG-898: base of the stats.py C++ port (include/midigenesis/analysis/experiment_stats.h): registered constants,
// CPython sum and float printing, the random.Random port and the stats.py draw routines.
#include "midigenesis/analysis/experiment_stats.h"

#include <charconv>
#include <cmath>
#include <cstdlib>
#include <stdexcept>
#include <string>
#include <unordered_set>

#include "midigenesis/core/python_math.h"

namespace mg::xstats {

// ---------------------------------------------------------------- constants
Json registeredConstants() {
    Json c = Json::object();
    c["EXACT_LIMIT"] = kExactLimit;
    c["BOOTSTRAP_RESAMPLES"] = kBootstrapResamples;
    c["BOOTSTRAP_SEED"] = static_cast<std::int64_t>(kBootstrapSeed);
    c["ALPHA_TOST"] = kAlphaTost;
    c["POWER_SEED"] = static_cast<std::int64_t>(kPowerSeed);
    c["POWER_REPS"] = kPowerReps;
    c["POWER_TARGET"] = kPowerTarget;
    c["DEFAULT_ICC"] = kDefaultIcc;
    c["MULTIVERSE_SEED"] = static_cast<std::int64_t>(kMultiverseSeed);
    c["MULTIVERSE_LIMIT"] = kMultiverseLimit;
    c["MULTIVERSE_RESAMPLES"] = kMultiverseResamples;
    c["PERMUTATION_EXACT_MAX"] = kPermutationExactMax;
    c["PERMUTATION_FLIPS"] = kPermutationFlips;
    c["MAX_UNKNOWN_SHARE"] = kMaxUnknownShare;
    c["REDUNDANT_RHO"] = kRedundantRho;
    c["DEAD_ZONE_TOL"] = kDeadZoneTol;
    c["COVERAGE_TARGET"] = kCoverageTarget;
    c["SIM_SEED"] = 20261203;
    c["SIM_REPS"] = 1000;
    c["SIM_RESAMPLES"] = 999;
    c["SIM_CLUSTER_SIZE"] = 10;
    return c;
}

const std::vector<std::pair<std::string, std::string>>& validatedMethods() {
    static const std::vector<std::pair<std::string, std::string>> m = {
        {"exact_mcnemar", "mcnemar_exact"},
        {"exact_binomial", "binomial_exact"},
        {"sign_test", "sign_test"},
        {"wilcoxon_signed_rank_exact", "wilcoxon_signed_rank"},
        {"hodges_lehmann", "hodges_lehmann"},
        {"percentile_bootstrap_ci", "percentile_bootstrap_ci"},
        {"cluster_bootstrap_ci", "cluster_bootstrap_ci"},
        {"cluster_mean_t", "cluster_mean_t"},
        {"holm", "holm"},
        {"bh_fdr", "bh"},
        {"wilson_ci", "wilson"},
        {"rule_of_three", "rule_of_three"},
        {"spearman", "spearman"},
        {"kendall_tau_b", "kendall_tau_b"},
        {"tost", "tost_paired"},
        {"mann_whitney_auc", "auc_mann_whitney"},
        {"permutation_test", "permutation_test"},
        {"fisher_exact", "fisher_exact"},
        {"icc_oneway", "icc1"},
        {"cohen_kappa", "cohen_kappa"},
    };
    return m;
}

// ---------------------------------------------------------------- numbers
double pySum(const std::vector<double>& v) {
    // sum() starts from the integer 0: the first float is added to it plainly (0 + x), compensation starts after it.
    if (v.empty()) return 0.0;
    double f = 0.0 + v[0], c = 0.0;
    for (std::size_t i = 1; i < v.size(); ++i) {
        const double x = v[i];
        const double t = f + x;
        if (std::fabs(f) >= std::fabs(x)) {
            c += (f - t) + x;
        } else {
            c += (x - t) + f;
        }
        f = t;
    }
    if (c != 0.0 && std::isfinite(c)) f += c;
    return f;
}

double plainSum(const std::vector<double>& v) {
    double total = 0.0;
    for (double x : v) total += x;
    return total;
}

namespace {

// Shortest round-trip digits and the decimal exponent e (value = d.ddd x 10^e) of a finite non-zero |x|.
void shortestDigits(double x, std::string& digits, int& exp10) {
    char buf[64];
    auto res = std::to_chars(buf, buf + sizeof buf, std::fabs(x), std::chars_format::scientific);
    std::string s(buf, res.ptr);
    const auto e = s.find('e');
    std::string mant = s.substr(0, e);
    exp10 = std::atoi(s.c_str() + e + 1);
    digits.clear();
    for (char ch : mant)
        if (ch != '.') digits.push_back(ch);
    while (digits.size() > 1 && digits.back() == '0') digits.pop_back();
}

std::string exponentText(int e) {
    std::string s = e < 0 ? "-" : "+";
    const int a = std::abs(e);
    if (a < 10) s += "0";
    return s + std::to_string(a);
}

// Python's float formatting from digits: fixed when -4 <= e < switchAt, else scientific with a two-digit exponent.
std::string pythonForm(bool negative, const std::string& digits, int e, int switchAt, bool addDotZero) {
    std::string out = negative ? "-" : "";
    if (e >= -4 && e < switchAt) {
        if (e < 0) {
            out += "0." + std::string(static_cast<std::size_t>(-e - 1), '0') + digits;
        } else if (static_cast<int>(digits.size()) <= e + 1) {
            out += digits + std::string(static_cast<std::size_t>(e + 1 - static_cast<int>(digits.size())), '0');
            if (addDotZero) out += ".0";
        } else {
            out += digits.substr(0, static_cast<std::size_t>(e + 1)) + "." + digits.substr(static_cast<std::size_t>(e + 1));
        }
        return out;
    }
    out += digits.substr(0, 1);
    if (digits.size() > 1) out += "." + digits.substr(1);
    return out + "e" + exponentText(e);
}

}  // namespace

std::string pyRepr(double x) {
    if (std::isnan(x)) return "nan";
    if (std::isinf(x)) return x > 0 ? "inf" : "-inf";
    if (x == 0.0) return std::signbit(x) ? "-0.0" : "0.0";
    std::string digits;
    int e = 0;
    shortestDigits(x, digits, e);
    return pythonForm(std::signbit(x), digits, e, 16, true);
}

std::string pyFormatG(double x) {
    if (std::isnan(x)) return "nan";
    if (std::isinf(x)) return x > 0 ? "inf" : "-inf";
    if (x == 0.0) return std::signbit(x) ? "-0" : "0";
    char buf[64];
    // 6 significant digits, correctly rounded, then Python's 'g' rules (trailing zeros dropped).
    auto res = std::to_chars(buf, buf + sizeof buf, std::fabs(x), std::chars_format::scientific, 5);
    std::string s(buf, res.ptr);
    const auto epos = s.find('e');
    const int e = std::atoi(s.c_str() + epos + 1);
    std::string digits;
    for (char ch : s.substr(0, epos))
        if (ch != '.') digits.push_back(ch);
    while (digits.size() > 1 && digits.back() == '0') digits.pop_back();
    return pythonForm(std::signbit(x), digits, e, 6, false);
}

std::string pyFormatG(double x, int precision) {  // MG-904: format(x, ".<precision>g")
    if (std::isnan(x)) return "nan";
    if (std::isinf(x)) return x > 0 ? "inf" : "-inf";
    if (x == 0.0) return std::signbit(x) ? "-0" : "0";
    char buf[64];
    auto res = std::to_chars(buf, buf + sizeof buf, std::fabs(x), std::chars_format::scientific, precision - 1);
    std::string s(buf, res.ptr);
    const auto epos = s.find('e');
    const int e = std::atoi(s.c_str() + epos + 1);
    std::string digits;
    for (char ch : s.substr(0, epos))
        if (ch != '.') digits.push_back(ch);
    while (digits.size() > 1 && digits.back() == '0') digits.pop_back();
    return pythonForm(std::signbit(x), digits, e, precision, false);
}

bool isPyNumber(const Json& v) { return v.isNumber() || v.type() == Json::Type::Bool; }

double pyNumber(const Json& v) {
    if (v.type() == Json::Type::Bool) return v.asBool() ? 1.0 : 0.0;
    if (v.isInt()) return static_cast<double>(v.asInt());
    return v.asDouble();
}

// ---------------------------------------------------------------- random.Random
void PyRandom::initGenrand(std::uint32_t s) {
    mt_[0] = s;
    for (mti_ = 1; mti_ < 624; mti_++)
        mt_[mti_] = 1812433253U * (mt_[mti_ - 1] ^ (mt_[mti_ - 1] >> 30)) + static_cast<std::uint32_t>(mti_);
}

void PyRandom::seed_(std::uint64_t s) {
    // CPython random_seed: the absolute value as little-endian 32-bit words (at least one), then init_by_array.
    std::uint32_t key[2] = {static_cast<std::uint32_t>(s & 0xffffffffu), static_cast<std::uint32_t>(s >> 32)};
    const int keyLength = (s >> 32) ? 2 : 1;
    initGenrand(19650218U);
    int i = 1, j = 0;
    for (int k = 624 > keyLength ? 624 : keyLength; k; k--) {
        mt_[i] = (mt_[i] ^ ((mt_[i - 1] ^ (mt_[i - 1] >> 30)) * 1664525U)) + key[j] + static_cast<std::uint32_t>(j);
        i++;
        j++;
        if (i >= 624) {
            mt_[0] = mt_[623];
            i = 1;
        }
        if (j >= keyLength) j = 0;
    }
    for (int k = 623; k; k--) {
        mt_[i] = (mt_[i] ^ ((mt_[i - 1] ^ (mt_[i - 1] >> 30)) * 1566083941U)) - static_cast<std::uint32_t>(i);
        i++;
        if (i >= 624) {
            mt_[0] = mt_[623];
            i = 1;
        }
    }
    mt_[0] = 0x80000000U;
    mti_ = 624;
    hasGauss_ = false;
    gaussNext_ = 0.0;
}

std::uint32_t PyRandom::genrand() {
    static const std::uint32_t mag01[2] = {0x0U, 0x9908b0dfU};
    std::uint32_t y;
    if (mti_ >= 624) {
        int kk;
        for (kk = 0; kk < 624 - 397; kk++) {
            y = (mt_[kk] & 0x80000000U) | (mt_[kk + 1] & 0x7fffffffU);
            mt_[kk] = mt_[kk + 397] ^ (y >> 1) ^ mag01[y & 0x1U];
        }
        for (; kk < 623; kk++) {
            y = (mt_[kk] & 0x80000000U) | (mt_[kk + 1] & 0x7fffffffU);
            mt_[kk] = mt_[kk + (397 - 624)] ^ (y >> 1) ^ mag01[y & 0x1U];
        }
        y = (mt_[623] & 0x80000000U) | (mt_[0] & 0x7fffffffU);
        mt_[623] = mt_[396] ^ (y >> 1) ^ mag01[y & 0x1U];
        mti_ = 0;
    }
    y = mt_[mti_++];
    y ^= (y >> 11);
    y ^= (y << 7) & 0x9d2c5680U;
    y ^= (y << 15) & 0xefc60000U;
    y ^= (y >> 18);
    return y;
}

double PyRandom::random() {
    const std::uint32_t a = genrand() >> 5, b = genrand() >> 6;
    return (a * 67108864.0 + b) * (1.0 / 9007199254740992.0);
}

std::uint64_t PyRandom::getrandbits(int k) {
    if (k <= 0 || k > 64) throw std::invalid_argument("PyRandom::getrandbits: 0 < k <= 64");
    if (k <= 32) return genrand() >> (32 - k);
    std::uint64_t lo = genrand();
    std::uint64_t hi = genrand() >> (64 - k);
    return lo | (hi << 32);
}

std::uint64_t PyRandom::randbelow(std::uint64_t n) {
    if (n == 0) throw std::invalid_argument("PyRandom::randbelow(0)");
    int k = 0;
    for (std::uint64_t m = n; m; m >>= 1) ++k;  // n.bit_length()
    std::uint64_t r = getrandbits(k);
    while (r >= n) r = getrandbits(k);
    return r;
}

std::uint64_t PyRandom::randrange(std::uint64_t start, std::uint64_t stop) {
    if (stop <= start) throw std::invalid_argument("PyRandom::randrange: empty range");
    return start + randbelow(stop - start);
}

double PyRandom::gauss(double mu, double sigma) {
    double z;
    if (hasGauss_) {
        z = gaussNext_;
        hasGauss_ = false;
    } else {
        const double x2pi = random() * (2.0 * 3.141592653589793);
        const double g2rad = pymath::sqrt(-2.0 * pymath::log(1.0 - random()));
        z = pymath::cos(x2pi) * g2rad;
        gaussNext_ = pymath::sin(x2pi) * g2rad;
        hasGauss_ = true;
    }
    return mu + z * sigma;
}

// MG-905: CPython 3.12 Lib/random.py gammavariate and betavariate (research D1 of specs/905-*), through pymath.
double PyRandom::gammavariate(double alpha, double beta) {
    if (alpha <= 0.0 || beta <= 0.0) throw std::invalid_argument("gammavariate: alpha and beta must be > 0.0");
    static const double LOG4 = pymath::log(4.0);
    static const double SG_MAGICCONST = 1.0 + pymath::log(4.5);
    if (alpha > 1.0) {
        const double ainv = pymath::sqrt(2.0 * alpha - 1.0);
        const double bbb = alpha - LOG4;
        const double ccc = alpha + ainv;
        while (true) {
            const double u1 = random();
            if (!(1e-7 < u1 && u1 < 0.9999999)) continue;
            const double u2 = 1.0 - random();
            const double v = pymath::log(u1 / (1.0 - u1)) / ainv;
            const double x = alpha * pymath::exp(v);
            const double z = u1 * u1 * u2;
            const double r = bbb + ccc * v - x;
            if (r + SG_MAGICCONST - 4.5 * z >= 0.0 || r >= pymath::log(z)) return x * beta;
        }
    }
    if (alpha == 1.0) return -pymath::log(1.0 - random()) * beta;
    const double e = 2.718281828459045;
    double x;
    while (true) {
        const double u = random();
        const double b = (e + alpha) / e;
        const double p = b * u;
        if (p <= 1.0)
            x = pymath::pow(p, 1.0 / alpha);
        else
            x = -pymath::log((b - p) / alpha);
        const double u1 = random();
        if (p > 1.0) {
            if (u1 <= pymath::pow(x, alpha - 1.0)) break;
        } else if (u1 <= pymath::exp(-x)) {
            break;
        }
    }
    return x * beta;
}

double PyRandom::betavariate(double alpha, double beta) {
    const double y = gammavariate(alpha, 1.0);
    if (y != 0.0) return y / (y + gammavariate(beta, 1.0));
    return 0.0;
}

std::vector<std::size_t> PyRandom::sampleIndices(std::size_t n, std::size_t k) {
    if (k > n) throw std::invalid_argument("PyRandom::sampleIndices: sample larger than population");
    std::vector<std::size_t> result(k);
    std::uint64_t setsize = 21;
    if (k > 5) {
        // 4 ** ceil(log(k * 3, 4)) with CPython's log(x, base) = log(x) / log(base)
        const double l = pymath::log(static_cast<double>(k * 3)) / pymath::log(4.0);
        const auto c = static_cast<int>(std::ceil(l));
        std::uint64_t p = 1;
        for (int i = 0; i < c; ++i) p *= 4;
        setsize += p;
    }
    if (n <= setsize) {
        std::vector<std::size_t> pool(n);
        for (std::size_t i = 0; i < n; ++i) pool[i] = i;
        for (std::size_t i = 0; i < k; ++i) {
            const auto j = static_cast<std::size_t>(randbelow(n - i));
            result[i] = pool[j];
            pool[j] = pool[n - i - 1];
        }
    } else {
        std::unordered_set<std::size_t> selected;
        for (std::size_t i = 0; i < k; ++i) {
            auto j = static_cast<std::size_t>(randbelow(n));
            while (selected.count(j)) j = static_cast<std::size_t>(randbelow(n));
            selected.insert(j);
            result[i] = j;
        }
    }
    return result;
}

// ---------------------------------------------------------------- draws
namespace {
thread_local DrawRecorder* gRecorder = nullptr;
thread_local DrawRecorder gRecorderStore;
}  // namespace

DrawRecordScope::DrawRecordScope(DrawRecorder r) : previous_(gRecorder ? *gRecorder : DrawRecorder()) {
    gRecorderStore = std::move(r);
    gRecorder = &gRecorderStore;
}

DrawRecordScope::~DrawRecordScope() {
    gRecorderStore = std::move(previous_);
    gRecorder = gRecorderStore ? &gRecorderStore : nullptr;
}

void recordDraw(int level, std::size_t index) {
    if (gRecorder && *gRecorder) (*gRecorder)(level, index);
}

std::vector<std::size_t> drawIndices(RandomStream& rng, std::size_t n, int level) {
    std::vector<std::size_t> out;
    if (n == 0) throw std::invalid_argument("drawIndices: no items");
    if (n == 1) {
        out.push_back(0);
        return out;
    }
    out.reserve(n);
    for (std::size_t i = 0; i < n; ++i) {
        const auto j = static_cast<std::size_t>(rng.range(0, static_cast<int>(n - 1)));
        recordDraw(level, j);
        out.push_back(j);
    }
    return out;
}

std::vector<std::pair<std::size_t, std::size_t>> drawClusterUnits(RandomStream& rng, const std::vector<std::size_t>& clusterSizes) {
    std::vector<std::pair<std::size_t, std::size_t>> out;
    for (std::size_t c : drawIndices(rng, clusterSizes.size(), 0))
        for (std::size_t u : drawIndices(rng, clusterSizes[c], 1)) out.emplace_back(c, u);
    return out;
}

std::vector<bool> drawFlips(PyRandom& rng, std::size_t n) {
    std::vector<bool> out(n);
    for (std::size_t i = 0; i < n; ++i) {
        out[i] = !(rng.random() < 0.5);
        recordDraw(2, out[i] ? 1 : 0);
    }
    return out;
}

}  // namespace mg::xstats
