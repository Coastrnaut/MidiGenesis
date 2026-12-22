// RP-179 (claim C20) portable math check (Qt-free): mg::pmath sin, cos and log against committed correctly rounded
// reference values within the documented bounds (include/midigenesis/core/portable_math.h), special values, bit-exact
// goldens of the functions and of RandomStream::gaussian, and the output fingerprints of the five strategies that use
// them (gaussian_brownian_melody and the four transcendental ds_* engines) at the catalog fixture input and seed.
// The goldens are platform-independent by construction: any conforming binary64 build must print the same values.
#include "mg_test_main.h"

#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <limits>
#include <map>
#include <sstream>
#include <string>
#include <vector>

#include "midigenesis/core/portable_math.h"
#include "midigenesis/core/random.h"
#include "midigenesis/generators/math.h"

using namespace mg;

namespace {

int failures = 0;
void check(bool ok, const std::string& what) {
    if (!ok) {
        ++failures;
        std::printf("FAIL: %s\n", what.c_str());
    }
}

std::uint64_t bitsOf(double v) {
    std::uint64_t b = 0;
    std::memcpy(&b, &v, sizeof b);
    return b;
}

// FNV-1a 64 over the little-endian bytes of each value's bit pattern.
struct Fnv {
    std::uint64_t h = 1469598103934665603ull;
    void add(double v) {
        std::uint64_t b = bitsOf(v);
        for (int i = 0; i < 8; ++i) {
            h ^= (b >> (8 * i)) & 0xFF;
            h *= 1099511628211ull;
        }
    }
    std::string hex() const {
        char buf[17];
        std::snprintf(buf, sizeof buf, "%016llx", static_cast<unsigned long long>(h));
        return buf;
    }
};

// Bit-exact goldens (determinism pins: a change means the algorithm changed; version it, never overwrite in place).
// Dense grids: sin/cos at x = -64 + k / 256 (k < 32768) and at x = (k - 16384) * 50.2655 (|x| < 823549), log at
// x = 2^((k - 32768) / 32) * (1 + k / 65536) (k < 65536), gaussian: 20000 draws of RandomStream(179).gaussian().
const char* const kGoldenSinGrid = "d4fa8cd5a6819be0";
const char* const kGoldenCosGrid = "5e944400f4e26970";
const char* const kGoldenLogGrid = "8402d96d1cd78fd6";
const char* const kGoldenGaussian = "1184a78b76c49ef2";

// catalogFingerprint of each strategy at catalogFixtureInput and kCatalogFixtureSeed with the portable functions.
const std::map<std::string, std::string> kStrategyGoldens = {
    {"gaussian_brownian_melody", "a13f48a388ac7f26024d3622c51c4026521b27bf1cfaf079b0fd385551397801"},
    {"ds_thomas_rotation", "6751c08fe8583ae246d54dcac6251d714030c8f957521f737d9f60273a082fab"},
    {"ds_ikeda_dynamics", "81053f18092299abbbba440112b7b5ee9bf5a3e635b7fbe6a821e8be6d25c879"},
    {"ds_circle_map_lock", "8d64026f16b411fd85c889cc26e77b191e79f7a6eaf2c945ac0262b9e88ce8f4"},
    {"ds_standard_map_two_voice", "511ca4eca439a8907b1f541dabb9effc4f7c3543495f36e26b9b24870b0261dc"},
};

void referenceChecks(const std::string& fixtureDir) {
    const std::string path = fixtureDir + "/portable_math/reference.txt";
    std::ifstream f(path, std::ios::binary);
    check(f.good(), "reference file readable: " + path);
    if (!f.good()) return;
    std::string line;
    int n = 0;
    double maxTrig = 0, maxLogRel = 0;
    while (std::getline(f, line)) {
        if (!line.empty() && line.back() == '\r') line.pop_back();
        if (line.empty() || line[0] == '#') continue;
        std::istringstream in(line);
        std::string fn, xs, ys;
        in >> fn >> xs >> ys;
        const double x = std::strtod(xs.c_str(), nullptr), ref = std::strtod(ys.c_str(), nullptr);
        ++n;
        if (fn == "sin" || fn == "cos") {
            const double got = fn == "sin" ? pmath::sin(x) : pmath::cos(x);
            const double err = std::abs(got - ref);
            if (err > maxTrig) maxTrig = err;
            check(std::abs(x) <= pmath::kTrigExactRange, fn + " reference input inside the exact range: " + xs);
            check(err <= pmath::kTrigMaxAbsError, fn + "(" + xs + ") error " + std::to_string(err));
        } else if (fn == "log") {
            const double got = pmath::log(x);
            const double rel = ref == 0 ? std::abs(got) : std::abs(got - ref) / std::abs(ref);
            if (rel > maxLogRel) maxLogRel = rel;
            check(rel <= pmath::kLogMaxRelError, "log(" + xs + ") relative error " + std::to_string(rel));
        } else {
            check(false, "unknown reference line: " + line);
        }
    }
    check(n == 600, "600 reference values (got " + std::to_string(n) + ")");
    std::printf("reference: %d values, max |sin/cos error| %.3g (bound %.3g), max log relative error %.3g (bound %.3g)\n", n,
                maxTrig, pmath::kTrigMaxAbsError, maxLogRel, pmath::kLogMaxRelError);
}

// MG-3786: exp, exp2 and pow against reference_exp.txt, special values, exact cases and a pinned grid.
const char* const kGoldenExpGrid = "5df5e460bc6a86e3";
const char* const kGoldenPowGrid = "88d3893b14da2fcb";
void exponentials(const std::string& fixtureDir) {
    std::ifstream f(fixtureDir + "/portable_math/reference_exp.txt", std::ios::binary);
    std::string line;
    int n = 0;
    double worstExp = 0, worstPow = 0;
    while (std::getline(f, line)) {
        if (line.empty() || line[0] == '#') continue;
        std::istringstream in(line);
        std::string fn, word;
        in >> fn;
        std::vector<double> v;
        while (in >> word) v.push_back(std::strtod(word.c_str(), nullptr));
        ++n;
        const double got = fn == "exp" ? pmath::exp(v[0]) : fn == "exp2" ? pmath::exp2(v[0]) : pmath::pow(v[0], v[1]);
        const double rel = std::abs(got - v.back()) / std::abs(v.back());
        (fn == "exp" ? worstExp : worstPow) = std::max(fn == "exp" ? worstExp : worstPow, rel);
        check(rel <= (fn == "exp" ? pmath::kExpMaxRelError : pmath::kPowMaxRelError), line + ": relative error " + std::to_string(rel * 1e16) + "e-16");
    }
    check(n == 60, "60 reference values (got " + std::to_string(n) + ")");
    std::printf("reference: max exp relative error %.3g (bound %.3g), max exp2/pow relative error %.3g (bound %.3g)\n", worstExp,
                pmath::kExpMaxRelError, worstPow, pmath::kPowMaxRelError);
    const double inf = std::numeric_limits<double>::infinity(), nan = std::numeric_limits<double>::quiet_NaN();
    check(pmath::exp(0.0) == 1.0 && pmath::exp(inf) == inf && pmath::exp(-inf) == 0.0 && std::isnan(pmath::exp(nan)) && pmath::exp(710.0) == inf &&
              pmath::exp(-746.0) == 0.0 && pmath::exp(-745.0) > 0.0, "exp special values");
    bool whole = true;
    for (int e = -1074; e <= 1023; ++e) whole = whole && pmath::exp2(e) == std::ldexp(1.0, e);
    check(whole && pmath::exp2(1024.0) == inf && pmath::exp2(-1e9) == 0.0 && std::isnan(pmath::exp2(nan)), "exp2 of whole numbers is exact");
    check(pmath::pow(-3.0, 3.0) == -27.0 && pmath::pow(1.1, 2.0) == 1.1 * 1.1 && pmath::pow(2.0, -2.0) == 0.25 && pmath::pow(nan, 0.0) == 1.0 &&
              pmath::pow(0.0, 0.5) == 0.0 && pmath::pow(0.0, -0.5) == inf && pmath::pow(0.0, -2.0) == inf && std::isnan(pmath::pow(-2.0, 0.5)) &&
              pmath::pow(-1.0, 1001.0) == -1.0 && pmath::pow(-1.0, 1e300) == 1.0 && pmath::pow(-1.01, 101.0) < 0 && std::isnan(pmath::pow(2.0, nan)),
          "pow special and exact values");
    Fnv e, p;
    for (int k = -32768; k < 32768; ++k) e.add(pmath::exp(k / 64.0)), e.add(pmath::exp2(k / 512.0));
    for (int k = 1; k <= 32768; ++k) p.add(pmath::pow(k / 32768.0, -1.0 / 1.5)), p.add(pmath::pow(k / 100.0, (k % 129) - 64));
    std::printf("golden exp grid: %s\ngolden pow grid: %s\n", e.hex().c_str(), p.hex().c_str());
    check(e.hex() == kGoldenExpGrid && p.hex() == kGoldenPowGrid, "exp and pow grids");
}

void specialValues() {
    const double inf = std::numeric_limits<double>::infinity(), nan = std::numeric_limits<double>::quiet_NaN();
    check(std::isnan(pmath::sin(inf)) && std::isnan(pmath::cos(-inf)) && std::isnan(pmath::sin(nan)), "sin/cos of inf/NaN is NaN");
    check(pmath::sin(0.0) == 0.0 && pmath::cos(0.0) == 1.0, "sin(0) = 0, cos(0) = 1");
    check(pmath::log(1.0) == 0.0, "log(1) = 0");
    check(pmath::log(0.0) == -inf && std::isnan(pmath::log(-1.0)) && pmath::log(inf) == inf && std::isnan(pmath::log(nan)),
          "log special values");
    check(std::isfinite(pmath::log(std::numeric_limits<double>::denorm_min())), "log of the smallest subnormal is finite");
    // MG-1246: log2 exact at powers of two, within 4e-16 relative elsewhere; sqrt correctly rounded (as std::sqrt).
    bool l2 = true;
    for (int e = -1074; e <= 1023; ++e) l2 = l2 && pmath::log2(std::ldexp(1.0, e)) == static_cast<double>(e);
    check(l2, "log2 of every power of two is the exact exponent");
    check(pmath::log2(0.0) == -inf && std::isnan(pmath::log2(-1.0)) && pmath::log2(inf) == inf && std::isnan(pmath::log2(nan)),
          "log2 special values");
    const double l2cases[][2] = {{3.0, 1.5849625007211562}, {10.0, 3.3219280948873622}, {0.1, -3.3219280948873622},
                                 {12345.678, 13.59171844813855}, {1.5, 0.5849625007211562}};
    for (const auto& lc : l2cases)
        check(std::abs(pmath::log2(lc[0]) - lc[1]) <= 4e-16 * std::abs(lc[1]), "log2(" + std::to_string(lc[0]) + ")");
    bool sq = true;
    for (int k = 0; k < 4096; ++k) {
        const double x = k * 0.37 + 1e-3;
        sq = sq && pmath::sqrt(x) == std::sqrt(x);
    }
    check(sq && pmath::sqrt(4.0) == 2.0 && pmath::sqrt(0.0) == 0.0 && std::isnan(pmath::sqrt(-1.0)), "sqrt correctly rounded");
    // Symmetry holds exactly (the reduction and kernels are odd/even in their arguments).
    bool sym = true;
    for (int k = 1; k < 2000; ++k) {
        const double x = k * 0.0137;
        sym = sym && pmath::sin(-x) == -pmath::sin(x) && pmath::cos(-x) == pmath::cos(x);
    }
    check(sym, "sin odd and cos even, bit for bit");
}

void goldens() {
    Fnv s, c, l, g;
    for (int k = 0; k < 32768; ++k) {
        const double x = -64.0 + k / 256.0;
        s.add(pmath::sin(x));
        c.add(pmath::cos(x));
        const double y = (k - 16384) * 50.2655;
        s.add(pmath::sin(y));
        c.add(pmath::cos(y));
    }
    for (int k = 0; k < 65536; ++k) l.add(pmath::log(std::ldexp(1.0 + k / 65536.0, (k - 32768) / 32)));
    RandomStream r(179);
    double sum = 0, sq = 0;
    for (int i = 0; i < 20000; ++i) {
        const double v = r.gaussian();
        g.add(v);
        sum += v;
        sq += v * v;
    }
    const double mean = sum / 20000, var = sq / 20000 - mean * mean;
    check(std::abs(mean) < 0.03 && std::abs(var - 1.0) < 0.04, "gaussian moments (mean " + std::to_string(mean) + ", var " + std::to_string(var) + ")");
    const std::pair<const char*, std::pair<std::string, const char*>> rows[] = {
        {"sin grid", {s.hex(), kGoldenSinGrid}},
        {"cos grid", {c.hex(), kGoldenCosGrid}},
        {"log grid", {l.hex(), kGoldenLogGrid}},
        {"gaussian(179)", {g.hex(), kGoldenGaussian}},
    };
    for (const auto& [name, v] : rows) {
        std::printf("golden %s: %s\n", name, v.first.c_str());
        check(v.first == v.second, std::string("golden ") + name + " " + v.first + " expected " + v.second);
    }
}

void strategyGoldens() {
    const auto& reg = gen::GeneratorRegistry::builtin();
    for (const auto& [id, want] : kStrategyGoldens) {
        auto info = reg.info(id);
        check(info.ok(), id + ": registered");
        if (!info.ok()) continue;
        auto a = reg.run(id, gen::catalogFixtureInput(info.value()), RandomStream(gen::kCatalogFixtureSeed));
        auto b = reg.run(id, gen::catalogFixtureInput(info.value()), RandomStream(gen::kCatalogFixtureSeed));
        check(a.ok() && b.ok(), id + ": runs");
        if (!a.ok() || !b.ok()) continue;
        const std::string fp = gen::catalogFingerprint(a.value());
        std::printf("strategy %s: %zu notes, fingerprint %s\n", id.c_str(), a.value().size(), fp.c_str());
        check(!a.value().empty(), id + ": produces notes");
        check(fp == gen::catalogFingerprint(b.value()), id + ": repeat run identical");
        check(fp == want, id + ": fingerprint " + fp + " expected " + want);
    }
}

}  // namespace

MG_TEST_MAIN_ARGS(portable_math_check, int argc, char** argv) {
    if (argc < 2) {
        std::printf("usage: portable_math_check FIXTURE_DIR\n");
        return 2;
    }
    referenceChecks(argv[1]);
    exponentials(argv[1]);
    specialValues();
    goldens();
    strategyGoldens();
    if (failures) {
        std::printf("portable_math_check: %d failure(s)\n", failures);
        return 1;
    }
    std::printf("portable_math_check: OK\n");
    return 0;
}
