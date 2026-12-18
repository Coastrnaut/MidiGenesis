// Round 7 stats parity checks (MG-898..MG-902), Qt-free (mg_core_tests program r7_stats_check). Expected values come
// only from oracle pins (tests/r6/stats/r7/pins, written by make_pins.py from scripts/experiments/stats.py) and from
// the MG-721 reference files (tests/r6/stats/reference); nothing is computed by the code under test (T1).
//   r7_stats_check python_math <pins dir> [--crt RUNTIME] [--plant erfc5]   core.r7_stats_python_math (+ planted)
//   r7_stats_check python_math_dump <out.json>   C++ exp/erfc/lgamma of the pin arguments (governance.r6_stats_parity)
//   r7_stats_check python_rng <pins dir>      core.r7_stats_python_rng
//   r7_stats_check draw_order <pins dir>      core.r7_stats_draw_order
//   r7_stats_check paired <reference dir>     core.r7_stats_paired (MG-899)
//   r7_stats_check proportion <reference dir> core.r7_stats_proportion (MG-900; plus Python-integer rounding cases)
//   r7_stats_check power <pins dir> <power_reference.json>   core.r7_stats_power (MG-903)
//   r7_stats_check multiverse <pins dir> <multiverse_reference.json> <data dir>   core.r7_stats_multiverse (MG-904)
//   r7_stats_check validate <reference dir> <coverage record> <work dir>   core.r7_stats_validate (MG-905)
//   r7_stats_check runtime_pins <repo root>   core.r7_stats_runtime_pins (chore C48-2: decisions under each runtime pin
//                                             set equal the Windows pins)
//   r7_stats_check math_runtime                prints mg::platform::mathRuntime() (the runtime pin set key)
#include "mg_test_main.h"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <functional>
#include <initializer_list>
#include <limits>
#include <optional>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>

#include "midigenesis/analysis/experiment_stats.h"
#include "midigenesis/core/json.h"
#include "midigenesis/core/platform.h"
#include "midigenesis/core/project.h"
#include "midigenesis/core/python_math.h"
#include "midigenesis/core/random.h"
#include "runtime_pins.h"

namespace {

int failures = 0;
int checked = 0;
void expect(bool ok, const std::string& what) {
    ++checked;
    if (!ok) {
        ++failures;
        if (failures <= 20) std::fprintf(stderr, "MISMATCH %s\n", what.c_str());
    }
}

bool loadJson(const std::string& path, mg::Json& out) {
    std::ifstream in(path, std::ios::binary);
    if (!in) return false;
    std::ostringstream ss;
    ss << in.rdbuf();
    auto p = mg::Json::parse(ss.str());
    if (!p) return false;
    out = p.value();
    return true;
}

std::uint64_t bitsOf(double x) {
    std::uint64_t b;
    std::memcpy(&b, &x, 8);
    return b;
}
double fromHex(const std::string& h) {
    std::uint64_t b = std::stoull(h, nullptr, 16);
    double x;
    std::memcpy(&x, &b, 8);
    return x;
}
std::string hex(double x) {
    char buf[32];
    std::snprintf(buf, sizeof buf, "%016llx", static_cast<unsigned long long>(bitsOf(x)));
    return buf;
}

// ---------------------------------------------------------------- chore C42: the math runtime of the pins
// erfc and exp come from the C runtime, as in CPython (MG-898 D1), so the pins hold one runtime's rounding. pins/crt.json
// records the runtime and Python they were made with (machine of record: ucrtbase 10.0.26100.9711, Python 3.12.10).
// Same runtime: bit-exact, as before. Another runtime (docs/lab/paper/v2/reproduction-rules.md section 2a): erfc, exp,
// log and lgamma within 4 ULP of the pins, derived values within 1e-12 relative (or 4 ULP), every decision (integer,
// string, boolean, category) identical; a decision that differs is a mismatch with cause float_order. Never the
// absolute 1e-7 Track B tolerance. The C++-against-live-Python equality on one machine is checked by
// governance.r6_stats_parity.
bool gCrossCrt = false;
std::string gNoOracle;  // chore C48-2: set by resolvePins when the runtime's pin set holds no stats.py oracle pins
// Prints "<test>: Not Run (<reason>)" (CTest SKIP_REGULAR_EXPRESSION) when the oracle pins of this runtime are absent.
bool oracleNotRun(const char* test) {
    if (gNoOracle.empty()) return false;
    std::printf("%s: Not Run (%s)\n", test, gNoOracle.c_str());
    return true;
}
constexpr std::int64_t kMaxUlps = 4;
constexpr double kMaxRelative = 1e-12;

// Distance in units in the last place between two finite doubles (ordered integer mapping; -0 and +0 are 0 apart).
std::int64_t ulpDistance(double a, double b) {
    auto ordered = [](double x) {
        const auto v = static_cast<std::int64_t>(bitsOf(x));
        return v < 0 ? std::numeric_limits<std::int64_t>::min() - v : v;
    };
    if (std::isnan(a) || std::isnan(b)) return std::isnan(a) && std::isnan(b) ? 0 : std::numeric_limits<std::int64_t>::max();
    const std::int64_t d = ordered(a) - ordered(b);
    return d < 0 ? -d : d;
}
bool withinUlps(double got, double want) { return bitsOf(got) == bitsOf(want) || ulpDistance(got, want) <= kMaxUlps; }
bool withinDerived(double got, double want) {
    if (withinUlps(got, want)) return true;
    if (!std::isfinite(got) || !std::isfinite(want)) return false;
    return std::fabs(got - want) <= kMaxRelative * std::fabs(want);
}

// Reads pins/crt.json, picks the pin folder and decides the comparison rule; returns the folder to read the pins from.
// Chore C48-2: on a runtime other than the one of pins/crt.json that has a runtime pin set
// (tests/fixtures/runtime-pins/<label>, tests/support/runtime_pins.h), the set's stats-pins folder is read and compared
// exactly. The set is chosen by the runtime that computes the values; `forced` only replaces the runtime name that is
// compared (planted cases), so a forged name always takes the cross-runtime path against the chosen pins.
std::string resolvePins(const std::string& dir, const std::string& forced, std::string& running, std::string& pinned) {
    mg::Json c;
    pinned = loadJson(dir + "/crt.json", c) && c["math_runtime"].isString() ? c["math_runtime"].asString() : "unrecorded";
    const std::string actual = mg::platform::mathRuntime();
    std::string use = dir;
    std::vector<std::string> listed{pinned};
    if (actual != pinned) {
        const auto set = mg::testfx::runtimePinSetFor(mg::testfx::repoRootAbove(dir), actual);
        if (!set.empty() && !std::filesystem::is_directory(set / "stats-pins")) {
            // a set recorded without the pins' CPython (record.cmake without -DPYTHON) has no stats.py oracle pins for
            // this runtime: the oracle comparison is Not Run, never compared with the Windows pins or passed
            mg::Json wc;
            const std::string py = loadJson(dir + "/crt.json", wc) && wc["python"].isString() ? wc["python"].asString().substr(0, 4) : "3.12";
            gNoOracle = "runtime pin set " + set.filename().string() + " for " + actual + " was recorded without CPython " + py + ": no stats.py oracle pins";
            running = forced.empty() ? actual : forced;
            return {};
        }
        if (!set.empty()) {
            use = (set / "stats-pins").string();
            listed = mg::testfx::runtimePinSetRuntimes(set);
            mg::Json sc;
            pinned = loadJson(use + "/crt.json", sc) && sc["math_runtime"].isString() ? sc["math_runtime"].asString() : actual;
            std::printf("math runtime %s: runtime pin set %s (chore C48-2)\n", actual.c_str(), set.filename().string().c_str());
        }
    }
    running = forced.empty() ? actual : forced;
    gCrossCrt = std::find(listed.begin(), listed.end(), running) == listed.end();
    if (gCrossCrt) std::printf("CRT differs from pins: %s vs %s\n", running.c_str(), pinned.c_str());
    return use;
}

// Same arithmetic as make_pins.py argument().
double argument(const std::string& name, int i, double u) {
    if (name == "exp") return i % 2 == 0 ? -745.0 + u * 1455.0 : -10.0 + u * 20.0;
    if (name == "erfc") return i % 2 == 0 ? -6.0 + u * 34.0 : -3.0 + u * 6.0;
    switch (i % 4) {
        case 0: return u * 300.0;
        case 1: return 1.0 + std::floor(u * 170.0);
        case 2: return -50.0 + u * 50.0;
        default: return u * 0.001;
    }
}

// The function-table rule: bit-exact on the pinned runtime, within 4 ULP on another one.
bool sameFunctionValue(double got, double want) { return gCrossCrt ? withinUlps(got, want) : bitsOf(got) == bitsOf(want); }

double mathCall(const std::string& name, double x) {
    return name == "exp" ? mg::pymath::exp(x) : name == "erfc" ? mg::pymath::erfc(x) : mg::pymath::lgamma(x);
}

int pythonMath(const std::string& pinsDir, const std::string& forced, const std::string& plant) {
    std::string running, pinned;
    const std::string dir = resolvePins(pinsDir, forced, running, pinned);
    if (oracleNotRun("r7_stats_python_math")) return 0;
    mg::Json m, s, r;
    if (!loadJson(dir + "/math.json", m) || !loadJson(dir + "/sum.json", s) || !loadJson(dir + "/repr.json", r)) {
        std::fprintf(stderr, "cannot read pins in %s\n", dir.c_str());
        return 3;
    }
    int lastBit = 0;
    for (const char* name : {"exp", "erfc", "lgamma"}) {
        const auto& f = m["functions"][name];
        mg::RandomStream rng(static_cast<std::uint64_t>(f["seed"].asInt()));
        const auto& res = f["results"].asArray();
        for (int i = 0; i < static_cast<int>(res.size()); ++i) {
            const double x = argument(name, i, rng.uniform());
            const double got = mathCall(name, x);
            const std::string want = res[static_cast<std::size_t>(i)].asString();
            if (want == "pole") {
                expect(std::isinf(got) && got > 0, std::string(name) + " pole at " + mg::xstats::pyRepr(x));
                continue;
            }
            const double w = fromHex(want);
            if (bitsOf(got) != bitsOf(w)) ++lastBit;
            expect(sameFunctionValue(got, w), std::string(name) + "(" + mg::xstats::pyRepr(x) + ") = " + hex(got) + ", pin " + want + " (" +
                                                  std::to_string(ulpDistance(got, w)) + " ULP)");
        }
    }
    // Planted (core.r7_stats_python_math_planted_5ulp): a pin of the large-x erfc 5 ULP away must fail on any runtime.
    if (plant == "erfc5") {
        const double x = 17.33, got = mathCall("erfc", x);
        const double want = std::nextafter(std::nextafter(std::nextafter(std::nextafter(std::nextafter(got, 1.0), 1.0), 1.0), 1.0), 1.0);
        expect(sameFunctionValue(got, want), "erfc(17.33) = " + hex(got) + ", pin " + hex(want) + " (" + std::to_string(ulpDistance(got, want)) + " ULP)");
    }
    // The comparator itself: erfc(17.33) is about 1.6e-132, so the absolute 1e-7 tolerance would accept any value there;
    // 4 ULP passes and 5 ULP fails.
    {
        const double e = mathCall("erfc", 17.33);
        double four = e, five;
        for (int k = 0; k < 4; ++k) four = std::nextafter(four, 1.0);
        five = std::nextafter(four, 1.0);
        expect(withinUlps(four, e) && !withinUlps(five, e) && ulpDistance(five, e) == 5, "ULP comparator: 4 ULP passes, 5 ULP fails at erfc(17.33)");
        expect(std::fabs(five - e) <= 1e-7, "the absolute 1e-7 tolerance cannot see a 5 ULP error at erfc(17.33) (why it is never used)");
    }
    for (const auto& c : s["cases"].asArray()) {
        std::vector<double> items;
        for (const auto& h : c["items"].asArray()) items.push_back(fromHex(h.asString()));
        expect(hex(mg::xstats::pySum(items)) == c["python_sum"].asString(), "pySum " + c["name"].asString());
        expect(hex(mg::xstats::plainSum(items)) == c["plain_sum"].asString(), "plainSum " + c["name"].asString());
    }
    for (const auto& c : r["cases"].asArray()) {
        const auto& a = c.asArray();
        const double x = fromHex(a[0].asString());
        expect(mg::xstats::pyRepr(x) == a[1].asString(), "repr " + a[1].asString() + " got " + mg::xstats::pyRepr(x));
        expect(mg::xstats::pyFormatG(x) == a[2].asString(), "format g " + a[2].asString() + " got " + mg::xstats::pyFormatG(x));
    }
    if (failures) {
        std::fprintf(stderr, "r7_stats_python_math: %d of %d checks failed\n", failures, checked);
        return 1;
    }
    std::printf("r7_stats_python_math: OK (%d checks, math runtime %s, %s)\n", checked, running.c_str(),
                gCrossCrt ? (std::to_string(lastBit) + " values differ from the pins within 4 ULP").c_str() : "bit-identical to the pins");
    return 0;
}

// The C++ values of the pin arguments, for governance.r6_stats_parity's same-machine comparison with live Python.
int pythonMathDump(const std::string& pinsDir, const std::string& out) {
    mg::Json m;
    if (!loadJson(pinsDir + "/math.json", m)) return 3;
    mg::Json doc = mg::Json::object(), funcs = mg::Json::object();
    for (const char* name : {"exp", "erfc", "lgamma"}) {
        const auto& f = m["functions"][name];
        mg::RandomStream rng(static_cast<std::uint64_t>(f["seed"].asInt()));
        mg::Json res = mg::Json::array();
        for (int i = 0; i < static_cast<int>(f["results"].size()); ++i) {
            const double got = mathCall(name, argument(name, i, rng.uniform()));
            res.push(std::isinf(got) && got > 0 && std::string(name) == "lgamma" && f["results"].asArray()[static_cast<std::size_t>(i)].asString() == "pole"
                         ? mg::Json("pole")
                         : mg::Json(hex(got)));
        }
        mg::Json one = mg::Json::object();
        one["results"] = res;
        funcs[name] = one;
    }
    doc["math_runtime"] = mg::platform::mathRuntime();
    doc["functions"] = funcs;
    std::ofstream o(out, std::ios::binary | std::ios::trunc);
    o << doc.dump();
    std::printf("r7_stats_python_math_dump: wrote %s\n", out.c_str());
    return o ? 0 : 1;
}

std::string digest(const std::vector<std::string>& lines) {
    std::string joined;
    for (std::size_t i = 0; i < lines.size(); ++i) {
        if (i) joined += "\n";
        joined += lines[i];
    }
    return mg::sha256Hex(joined);
}

int pythonRng(const std::string& pinsDir) {
    std::string running, pinned;
    const std::string dir = resolvePins(pinsDir, "", running, pinned);
    if (oracleNotRun("r7_stats_python_rng")) return 0;
    mg::Json p;
    if (!loadJson(dir + "/rng.json", p)) return 3;
    int hashesNotComparable = 0;
    // Another runtime: a draw computed through log/cos/sin/exp is compared at 4 ULP; its sequence hash cannot be
    // compared and is reported as not comparable (the first draws are the pinned evidence).
    auto drawMatches = [](const std::string& got, const std::string& want) {
        if (got == want) return true;
        return gCrossCrt && withinUlps(std::stod(got), std::stod(want));
    };
    const int draws = static_cast<int>(p["draws"].asInt());
    for (const auto& sj : p["seeds"].asArray()) {
        const auto seed = static_cast<std::uint64_t>(sj.asInt());
        const auto& kinds = p["sequences"][std::to_string(seed)];
        for (const char* kind : {"random", "getrandbits32", "randbelow1000", "gauss"}) {
            mg::xstats::PyRandom r(seed);
            std::vector<std::string> lines;
            for (int i = 0; i < draws; ++i) {
                const std::string k = kind;
                if (k == "random") lines.push_back(mg::xstats::pyRepr(r.random()));
                else if (k == "getrandbits32") lines.push_back(std::to_string(r.getrandbits(32)));
                else if (k == "randbelow1000") lines.push_back(std::to_string(r.randbelow(1000)));
                else lines.push_back(mg::xstats::pyRepr(r.gauss(0.0, 1.0)));
            }
            const auto& want = kinds[kind];
            const bool crtMath = std::string(kind) == "gauss";
            for (std::size_t i = 0; i < want["first"].size(); ++i)
                expect(crtMath ? drawMatches(lines[i], want["first"].asArray()[i].asString()) : lines[i] == want["first"].asArray()[i].asString(),
                       std::string(kind) + " seed " + std::to_string(seed) + " draw " + std::to_string(i) + ": " + lines[i]);
            if (crtMath && gCrossCrt && digest(lines) != want["sha256"].asString()) ++hashesNotComparable;
            else expect(digest(lines) == want["sha256"].asString(), std::string(kind) + " seed " + std::to_string(seed) + " sha256 of 10,000 draws");
        }
    }
    for (const auto& c : p["betavariate"].asArray()) {  // MG-905: both gammavariate branches
        mg::xstats::PyRandom r(static_cast<std::uint64_t>(c["seed"].asInt()));
        std::vector<std::string> lines;
        for (int i = 0; i < static_cast<int>(c["draws"].asInt()); ++i)
            lines.push_back(mg::xstats::pyRepr(r.betavariate(c["alpha"].asDouble(), c["beta"].asDouble())));
        const std::string what = "betavariate(" + mg::xstats::pyRepr(c["alpha"].asDouble()) + ", " + mg::xstats::pyRepr(c["beta"].asDouble()) + ")";
        for (std::size_t i = 0; i < c["first"].size(); ++i)
            expect(drawMatches(lines[i], c["first"].asArray()[i].asString()), what + " draw " + std::to_string(i) + ": " + lines[i]);
        if (gCrossCrt && digest(lines) != c["sha256"].asString()) ++hashesNotComparable;
        else expect(digest(lines) == c["sha256"].asString(), what + " sha256 of 1,000 draws");
    }
    for (const auto& c : p["sample"].asArray()) {
        mg::xstats::PyRandom r(static_cast<std::uint64_t>(c["seed"].asInt()));
        const auto got = r.sampleIndices(static_cast<std::size_t>(c["n"].asInt()), static_cast<std::size_t>(c["k"].asInt()));
        const auto& want = c["result"].asArray();
        bool same = got.size() == want.size();
        for (std::size_t i = 0; same && i < got.size(); ++i) same = got[i] == static_cast<std::size_t>(want[i].asInt());
        expect(same, "sample n=" + std::to_string(c["n"].asInt()) + " k=" + std::to_string(c["k"].asInt()));
    }
    if (failures) {
        std::fprintf(stderr, "r7_stats_python_rng: %d of %d checks failed\n", failures, checked);
        return 1;
    }
    if (hashesNotComparable)
        std::printf("r7_stats_python_rng: %d sequence hashes not comparable on runtime %s (first draws within 4 ULP)\n", hashesNotComparable, running.c_str());
    std::printf("r7_stats_python_rng: OK (%d checks, 12 sequences of %d draws equal to random.Random)\n", checked, draws);
    return 0;
}

std::vector<double> numbers(const mg::Json& a);

int drawOrder(const std::string& dir) {
    mg::Json p;
    if (!loadJson(dir + "/draw_order.json", p)) return 3;
    const auto seed = static_cast<std::uint64_t>(p["seed"].asInt());
    {  // percentile: repeated `_draw` over the units
        const auto& want = p["percentile"]["indices"].asArray();
        const std::size_t n = p["percentile"]["units"].size();
        std::vector<std::size_t> got;
        mg::RandomStream rng(seed);
        while (got.size() < want.size())
            for (auto i : mg::xstats::drawIndices(rng, n)) got.push_back(i);
        int bad = 0;
        for (std::size_t i = 0; i < want.size(); ++i) bad += got[i] != static_cast<std::size_t>(want[i].asInt());
        expect(bad == 0 && want.size() == 1000, "percentile draw order: " + std::to_string(bad) + " of " + std::to_string(want.size()) + " differ");
    }
    {  // cluster: two-stage, through the recorder
        const auto& want = p["cluster"]["draws"].asArray();
        std::vector<std::size_t> sizes;
        for (const auto& c : p["cluster"]["clusters"].asArray()) sizes.push_back(c.size());
        std::vector<std::pair<int, std::size_t>> got;
        mg::xstats::DrawRecordScope scope([&](int level, std::size_t idx) { got.emplace_back(level, idx); });
        mg::RandomStream rng(seed);
        while (got.size() < want.size()) mg::xstats::drawClusterUnits(rng, sizes);
        int bad = 0;
        for (std::size_t i = 0; i < want.size(); ++i)
            bad += got[i].first != want[i].asArray()[0].asInt() || got[i].second != static_cast<std::size_t>(want[i].asArray()[1].asInt());
        expect(bad == 0 && want.size() == 1000, "cluster draw order: " + std::to_string(bad) + " differ");
    }
    {  // permutation flips over the non-zero differences
        const auto& want = p["permutation"]["flips"].asArray();
        const std::size_t n = p["permutation"]["diffs"].size();
        mg::xstats::PyRandom rng(static_cast<std::uint64_t>(p["permutation"]["seed"].asInt()));
        std::vector<int> got;
        while (got.size() < want.size())
            for (bool f : mg::xstats::drawFlips(rng, n)) got.push_back(f ? 1 : 0);
        int bad = 0;
        for (std::size_t i = 0; i < want.size(); ++i) bad += got[i] != want[i].asInt();
        expect(bad == 0 && want.size() == 1000, "permutation flip order: " + std::to_string(bad) + " differ");
    }
    {  // MG-902: the same indices drawn inside the bootstrap functions themselves, and the BCa pin
        using namespace mg::xstats;
        const Statistic m = [](const std::vector<double>& v) { return mean(v); };
        const auto units = numbers(p["percentile"]["units"]);
        std::vector<std::vector<double>> clusters;
        for (const auto& c : p["cluster"]["clusters"].asArray()) clusters.push_back(numbers(c));
        const auto record = [&](const std::function<void()>& call) {
            std::vector<std::pair<int, std::size_t>> got;
            DrawRecordScope scope([&](int level, std::size_t idx) { got.emplace_back(level, idx); });
            call();
            return got;
        };
        const auto compareFlat = [&](const std::vector<std::pair<int, std::size_t>>& got, const mg::Json& want, const std::string& what) {
            int bad = got.size() < want.size() ? 1 : 0;
            for (std::size_t i = 0; !bad && i < want.size(); ++i) bad += got[i].second != static_cast<std::size_t>(want.asArray()[i].asInt());
            expect(bad == 0 && want.size() == 1000, what + " draw order inside the function differs from the stats.py pin");
        };
        compareFlat(record([&] { percentileBootstrapCi(units, m, 1000, seed, 0.95, "statistic"); }), p["percentile"]["indices"], "percentile_bootstrap_ci");
        compareFlat(record([&] { bcaCi(units, m, 1000, seed, 0.95, nullptr); }), p["bca"]["indices"], "bca_ci");
        const auto got = record([&] { clusterBootstrapCi(clusters, m, 1000, seed, 0.95, "statistic"); });
        const auto& want = p["cluster"]["draws"].asArray();
        int bad = got.size() < want.size() ? 1 : 0;
        for (std::size_t i = 0; !bad && i < want.size(); ++i)
            bad += got[i].first != want[i].asArray()[0].asInt() || got[i].second != static_cast<std::size_t>(want[i].asArray()[1].asInt());
        expect(bad == 0 && want.size() == 1000, "cluster_bootstrap_ci draw order inside the function differs from the stats.py pin");
    }
    if (failures) {
        std::fprintf(stderr, "r7_stats_draw_order: %d of %d checks failed\n", failures, checked);
        return 1;
    }
    std::printf("r7_stats_draw_order: OK (%d records of 1000 draws equal to stats.py)\n", checked);
    return 0;
}

// ---------------------------------------------------------------- MG-721 reference files (stats.py check_reference rule)
std::vector<double> numbers(const mg::Json& a) {
    std::vector<double> v;
    if (a.isArray())
        for (const auto& x : a.asArray()) v.push_back(mg::xstats::isPyNumber(x) ? mg::xstats::pyNumber(x) : std::nan(""));
    return v;
}

// stats.py `_close`: lists element-wise, null expected means undefined (NaN or null), otherwise |got - want| <= tol.
bool closeTo(const mg::Json& got, const mg::Json& want, double tol) {
    if (want.isArray()) {
        if (!got.isArray() || got.size() != want.size()) return false;
        for (std::size_t i = 0; i < want.size(); ++i)
            if (!closeTo(got.asArray()[i], want.asArray()[i], tol)) return false;
        return true;
    }
    const bool gotUndefined = got.isNull() || (got.isNumber() && std::isnan(got.asDouble()));
    if (want.isNull()) return gotUndefined;
    return !gotUndefined && (got.isNumber() || got.isBool()) && std::fabs(got.asDouble() - want.asDouble()) <= tol;
}

// The REFERENCE_CALLS (MG-905 moved them into the library: experiment_stats_validate.cpp).
mg::Json referenceCall(const std::string& id, const mg::Json& a) { return mg::xstats::referenceCall(id, a); }

// Python-integer conversions against values fixed by IEEE 754 and exact arithmetic (not by the code under test).
// MG-1048 PD-01, PD-01b and PD-02 (research rulings 2026-12-10 section 21): planted boundary cases. The Wilson limits at
// k = 0 and k = n are exact contract values (0 and 1, compared exactly; before the fix k = 0, n = 300 gave 2^-60 and
// k = n = 10 gave 0.9999999999999999); exact_binomial at n = 0 is null with reason "no trials".
void boundaryCases() {
    using namespace mg::xstats;
    for (const std::int64_t n : {10, 100, 300, 1000}) {
        expect(wilson(0, n).first == 0.0, "wilson(0, " + std::to_string(n) + ") low is exactly 0");
        expect(wilson(n, n).second == 1.0, "wilson(" + std::to_string(n) + ", " + std::to_string(n) + ") high is exactly 1");
        expect(wilson(0, n).second > 0.0 && wilson(n, n).first < 1.0, "wilson boundary: the other limit is interior");
    }
    expect(std::isnan(wilson(0, 0).first) && std::isnan(wilson(0, 0).second), "wilson(0, 0) is undefined");
    expect(wilsonHalfwidth(300, 0.0) == wilson(0, 300).second / 2, "wilson_halfwidth(300, 0) uses the exact 0 low");
    const mg::Json b = binomialExact(0, 0);
    for (const char* key : {"p_two_sided", "p_greater", "p_less"})
        expect(b[key].isNull() || (b[key].isNumber() && std::isnan(b[key].asDouble())), std::string("binomial n = 0: ") + key + " is null");
    expect(b["reason"].asString() == "no trials", "binomial n = 0: reason 'no trials'");
}

void pyIntCases() {
    using mg::xstats::PyInt;
    expect(PyInt::comb(100, 50).toString() == "100891344545564193334812497256", "comb(100, 50) = " + PyInt::comb(100, 50).toString());
    expect(PyInt::comb(5, 7).isZero(), "comb(5, 7) = 0");
    PyInt t = PyInt::pow2(53);
    t += PyInt(1);
    expect(t.toDouble() == 9007199254740992.0, "float(2**53 + 1) rounds half to even");
    PyInt u = PyInt::pow2(53);
    u += PyInt(3);
    expect(u.toDouble() == 9007199254740996.0, "float(2**53 + 3) rounds half to even (up)");
    const PyInt big = PyInt::pow2(100);
    PyInt three = PyInt::pow2(100);
    three.mulSmall(3);
    expect(PyInt::trueDivide(big, three) == 1.0 / 3.0, "2**100 / (3 * 2**100) correctly rounded");
    PyInt seven = PyInt::pow2(90);
    seven.mulSmall(7);
    expect(PyInt::trueDivide(seven, three) == 7.0 / 3.0 / 1024.0, "7 * 2**90 / (3 * 2**100) correctly rounded");
    expect(PyInt::trueDivide(PyInt(1), PyInt::pow2(1074)) == std::ldexp(1.0, -1074), "1 / 2**1074 is the smallest subnormal");
    expect(PyInt::trueDivide(PyInt(1), PyInt::pow2(1075)) == 0.0, "1 / 2**1075 ties to even (0)");
    expect(PyInt::trueDivide(PyInt(3), PyInt::pow2(1076)) == std::ldexp(1.0, -1074), "3 / 2**1076 rounds up to the smallest subnormal");
    PyInt maxish = PyInt::pow2(1024);
    maxish -= PyInt::pow2(970);
    PyInt below = maxish;
    below -= PyInt(1);
    expect(below.toDouble() == std::ldexp(9007199254740991.0, 971), "float(2**1024 - 2**970 - 1) is the largest double");
    bool raised = false;
    try {
        (void)maxish.toDouble();
    } catch (const std::overflow_error&) {
        raised = true;
    }
    expect(raised, "float(2**1024 - 2**970) raises OverflowError (rounds to 2**1024)");
    raised = false;
    try {
        (void)PyInt::comb(1100, 550).toDouble();
    } catch (const std::overflow_error& e) {
        raised = std::string(e.what()) == "int too large to convert to float";
    }
    expect(raised, "float(comb(1100, 550)) raises 'int too large to convert to float'");
    // round(x, 6) values as CPython 3.12 prints them (the binary value decides, not the decimal literal)
    expect(mg::xstats::pyRound6(0.1234565) == 0.123456, "round(0.1234565, 6) = 0.123456");
    expect(mg::xstats::pyRound6(2.675e-6) == 3e-06, "round(2.675e-06, 6) = 3e-06");
    expect(mg::xstats::pyRound6(5e-07) == 0.0, "round(5e-07, 6) = 0.0 (5e-07 lies below the decimal tie in binary)");
}

int referenceFiles(const std::string& dir, std::initializer_list<const char*> ids, const char* label) {
    int cases = 0;
    for (const char* id : ids) {
        mg::Json doc;
        if (!loadJson(dir + "/" + id + ".json", doc)) {
            expect(false, std::string("cannot read reference ") + id);
            continue;
        }
        std::string fn;
        for (const auto& [mid, f] : mg::xstats::validatedMethods())
            if (mid == id) fn = f;
        expect(doc["id"].asString() == id && !fn.empty() && doc["function"].asString() == fn, std::string(id) + ": id or function differs from VALIDATED_METHODS");
        for (const auto& c : doc["cases"].asArray()) {
            ++cases;
            const std::string name = std::string(id) + "/" + c["name"].asString();
            mg::Json got;
            try {
                got = referenceCall(id, c["args"]);
            } catch (const std::exception& e) {
                expect(false, name + ": " + e.what());
                continue;
            }
            const double tol = c.contains("tolerance") ? c["tolerance"].asDouble() : mg::xstats::kToleranceClosed;
            for (const auto& [key, want] : c["expect"].asObject())
                expect(closeTo(got[key], want, tol), name + ": " + key + " = " + got[key].dump() + ", expected " + want.dump());
        }
    }
    if (failures) return 1;
    std::printf("%s: OK (%d reference cases, %d checks)\n", label, cases, checked);
    return 0;
}

// ---------------------------------------------------------------- MG-903 power, MDE and entry sizing
// Exact JSON equality with the stats.py pin: same keys, same int/float types, same float bits; "nan"/"inf"/"-inf"
// strings in the pin stand for the non-finite floats the C++ side returns.
bool sameJson(const mg::Json& got, const mg::Json& want, std::string& where, const std::string& path = "") {
    if (want.isString() && (want.asString() == "nan" || want.asString() == "inf" || want.asString() == "-inf") && got.isNumber() && !got.isInt()) {
        const double g = got.asDouble();
        const bool ok = want.asString() == "nan" ? std::isnan(g) : (std::isinf(g) && ((g > 0) == (want.asString() == "inf")));
        if (!ok) where = path + ": " + got.dump() + " vs " + want.asString();
        return ok;
    }
    if (want.isObject()) {
        if (!got.isObject() || got.size() != want.size()) {
            where = path + ": keys " + got.dump() + " vs " + want.dump();
            return false;
        }
        for (const auto& [k, v] : want.asObject()) {
            if (!got.contains(k)) {
                where = path + "." + k + ": missing";
                return false;
            }
            if (!sameJson(got[k], v, where, path + "." + k)) return false;
        }
        return true;
    }
    if (want.isArray()) {
        if (!got.isArray() || got.size() != want.size()) {
            where = path + ": length";
            return false;
        }
        for (std::size_t i = 0; i < want.size(); ++i)
            if (!sameJson(got.asArray()[i], want.asArray()[i], where, path + "[" + std::to_string(i) + "]")) return false;
        return true;
    }
    bool ok;
    if (want.isInt()) ok = got.isInt() && got.asInt() == want.asInt();
    else if (want.type() == mg::Json::Type::Double)
        ok = got.type() == mg::Json::Type::Double &&
             (bitsOf(got.asDouble()) == bitsOf(want.asDouble()) || (gCrossCrt && withinDerived(got.asDouble(), want.asDouble())));
    else ok = got.dump() == want.dump();
    if (!ok) where = path + ": C++ " + got.dump() + " vs stats.py " + want.dump() + (gCrossCrt && want.type() != mg::Json::Type::Double ? " (decision differs, cause float_order)" : "");
    return ok;
}

mg::Json powerCall(const std::string& fn, const mg::Json& a) {
    using namespace mg::xstats;
    const auto& v = a.asArray();
    auto d = [&](std::size_t i, double def) { return i < v.size() ? pyNumber(v[i]) : def; };
    auto value = [](double x) { return mg::Json(x); };
    if (fn == "retrodesign") {  // the row echoes its inputs with their Python types (an int stays an int), as the command does
        mg::Json r = retrodesign(d(0, 0), d(1, 0), d(2, 0.05));
        const char* keys[] = {"true_effect", "se", "alpha"};
        for (std::size_t i = 0; i < v.size() && i < 3; ++i) r[keys[i]] = v[i];
        return r;
    }
    if (fn == "power_tost") return powerTost(v[0].asInt(), d(1, 0), d(2, 0.0), d(3, 1.0), d(4, 0.05));
    if (fn == "wilson_halfwidth") return value(wilsonHalfwidth(v[0].asInt(), d(1, 0), d(2, kWilsonZ)));
    if (fn == "newcombe_halfwidth") return value(newcombeHalfwidth(v[0].asInt(), d(1, 0), v[2].asInt(), d(3, 0), d(4, kWilsonZ)));
    if (fn == "spearman_halfwidth") return value(spearmanHalfwidth(v[0].asInt(), d(1, 0), d(2, 0.95)));
    if (fn == "design_effect") return value(designEffect(d(0, 0), d(1, kDefaultIcc)));
    if (fn == "effective_n") return value(effectiveN(d(0, 0), d(1, 1), d(2, kDefaultIcc)));
    if (fn == "power_binomial_less") return value(powerBinomialLess(v[0].asInt(), d(1, 0), d(2, 0), d(3, 0.05)));
    if (fn == "binomial_mde") {
        const double x = binomialMde(v[0].asInt(), d(1, 0), d(2, 0.05), d(3, kPowerTarget));
        return std::isnan(x) ? mg::Json() : mg::Json(x);
    }
    if (fn == "power_mcnemar") return powerMcnemar(v[0].asInt(), d(1, 0), d(2, 0), d(3, 0.05), v.size() > 4 ? v[4].asString() : "greater");
    if (fn == "_wilcoxon_critical") {
        const auto c = wilcoxonCritical(v[0].asInt(), d(1, 0.05));
        return c < 0 ? mg::Json() : mg::Json(c);
    }
    auto reps = [&](std::size_t i) { return i < v.size() ? static_cast<int>(v[i].asInt()) : kPowerReps; };
    auto seed = [&](std::size_t i) { return i < v.size() ? static_cast<std::uint64_t>(v[i].asInt()) : kPowerSeed; };
    if (fn == "power_wilcoxon") return powerWilcoxon(v[0].asInt(), d(1, 0), d(2, 0.05), reps(3), seed(4));
    if (fn == "power_sign") return powerSign(v[0].asInt(), d(1, 0), d(2, 0.05), reps(3), seed(4));
    if (fn == "size_entry") {
        mg::Json o = mg::Json::object();
        o["sizing"] = sizeEntry(v[0].asString(), reps(1), seed(2), v.size() > 3 ? v[3].asBool() : true);
        const auto problem = freezeProblem(o["sizing"]);
        o["freeze_problem"] = problem ? mg::Json(*problem) : mg::Json();
        return o;
    }
    throw std::logic_error("no C++ port bound for " + fn);
}

// CPython 3.12 says "float division by zero" for a float ZeroDivisionError, later versions "division by zero"; a pin
// in either wording is the same exception (chore C48-2).
bool sameErrorText(const std::string& pin, const std::string& got) {
    auto one = [](const std::string& t) { return t == "float division by zero" ? std::string("division by zero") : t; };
    return one(pin) == one(got);
}

int powerChecks(const std::string& basePins, const std::string& referencePath) {
    std::string running, pinned;
    const std::string pinsDir = resolvePins(basePins, "", running, pinned);
    if (oracleNotRun("r7_stats_power")) return 0;
    mg::Json pins, ref;
    if (!loadJson(pinsDir + "/power.json", pins) || !loadJson(referencePath, ref)) {
        std::fprintf(stderr, "r7_stats_power: cannot read %s/power.json or %s\n", pinsDir.c_str(), referencePath.c_str());
        return 1;
    }
    int calls = 0;
    for (const auto& c : pins["calls"].asArray()) {
        ++calls;
        const std::string fn = c["function"].asString();
        const std::string what = fn + c["args"].dump();
        try {
            const mg::Json got = powerCall(fn, c["args"]);
            std::string where;
            expect(!c.contains("error") && sameJson(got, c["result"], where), what + (c.contains("error") ? ": expected " + c["error"].asString() : where));
        } catch (const std::domain_error& e) {  // pyDiv: Python's ZeroDivisionError
            expect(c.contains("error") && sameErrorText(c["error"].asString(), e.what()), what + ": raised " + e.what());
        } catch (const std::logic_error& e) {
            expect(false, what + ": " + e.what());
        } catch (const std::exception& e) {
            expect(c.contains("error") && sameErrorText(c["error"].asString(), e.what()), what + ": raised " + e.what());
        }
    }
    // power_reference.json (test_power.py rules): exact cases within 0.01 or their own tolerance, simulated cases within
    // three combined Monte Carlo SEs, and the critical W+ of every Wilcoxon case
    int cases = 0;
    for (const auto& c : ref["cases"].asArray()) {
        ++cases;
        using namespace mg::xstats;
        const std::string k = c["kind"].asString();
        const double tol = c.contains("tolerance") ? c["tolerance"].asDouble() : 0.01;
        const std::string what = "power_reference " + c.dump();
        if (k == "wilcoxon") {
            const mg::Json r = powerWilcoxon(c["n"].asInt(), c["effect"].asDouble(), c["alpha"].asDouble());
            const double t = 3 * std::sqrt(std::pow(r["mc_se"].asDouble(), 2) + std::pow(c["mc_se"].asDouble(), 2));
            expect(std::fabs(r["power"].asDouble() - c["power"].asDouble()) <= t, what + ": power " + r["power"].dump());
            expect(wilcoxonCritical(c["n"].asInt(), c["alpha"].asDouble()) == c["critical"].asInt(), what + ": critical W+");
        } else if (k == "sign") {
            const mg::Json r = powerSign(c["n"].asInt(), c["effect"].asDouble(), c["alpha"].asDouble());
            expect(std::fabs(r["power"].asDouble() - c["power"].asDouble()) <= std::max(0.01, 3 * r["mc_se"].asDouble()), what + ": power " + r["power"].dump());
        } else if (k == "mcnemar") {
            const double g = powerMcnemar(c["n"].asInt(), c["p_b"].asDouble(), c["p_c"].asDouble(), c["alpha"].asDouble())["power"].asDouble();
            expect(std::fabs(g - c["power"].asDouble()) <= tol, what);
        } else if (k == "wilson_halfwidth") {
            expect(std::fabs(wilsonHalfwidth(c["n"].asInt(), c["p"].asDouble()) - c["value"].asDouble()) <= tol, what);
        } else if (k == "tost") {
            const double g = powerTost(c["n"].asInt(), c["margin"].asDouble(), c["effect"].asDouble(), 1.0, c["alpha"].asDouble())["power"].asDouble();
            expect(std::fabs(g - c["power"].asDouble()) <= tol, what);
        } else if (k == "retrodesign") {
            const mg::Json r = retrodesign(c["true_effect"].asDouble(), c["se"].asDouble(), c["alpha"].asDouble());
            for (const char* f : {"power", "type_s", "type_m"}) expect(std::fabs(r[f].asDouble() - c[f].asDouble()) <= tol, what + ": " + f);
        } else {
            expect(false, what + ": unknown kind");
        }
    }
    // entry ids and the entry text reader (stats.py main and freeze.py entry_texts)
    using mg::xstats::normalizeEntryId;
    expect(normalizeEntryId("E2").value_or("") == "E02" && normalizeEntryId("e-02").value_or("") == "E02" &&
               normalizeEntryId("EE--007").value_or("") == "E07" && normalizeEntryId("E123").value_or("") == "E123",
           "entry id normalization");
    expect(!normalizeEntryId("E-x") && !normalizeEntryId("E") && !normalizeEntryId("2a"), "entry id refusals");
    const std::string file = "# t\r\n## E02\r\n- **Units, sample size and power or precision**: n = 9, d 0.4 \r\n- **Other**: x\r\n## E03 \nno fields\n## E02x\n- **Units, sample size and power or precision**: wrong\n";
    expect(mg::xstats::entryField(file, "E02").value_or("?") == "n = 9, d 0.4", "entry field read with CRLF and strip");
    expect(mg::xstats::entryField(file, "E03").value_or("?").empty(), "entry without the field reads as empty");
    expect(!mg::xstats::entryField(file, "E04"), "missing entry");
    expect(mg::xstats::pyReprString("E-x") == "'E-x'" && mg::xstats::pyReprString("it's") == "\"it's\"", "Python repr of the id");
    if (failures) {
        std::fprintf(stderr, "r7_stats_power: %d of %d checks failed\n", failures, checked);
        return 1;
    }
    std::printf("r7_stats_power: OK (%d stats.py pins, %d power_reference cases, %d checks)\n", calls, cases, checked);
    return 0;
}

// ---------------------------------------------------------------- MG-904 multiverse / specification curve
// The curve's indent-2 json.dumps bytes and the SVG bytes hash to the stats.py pins (same keys, types and float bits);
// planted labels from multiverse_reference.json; baseline identity on the hand-built tables (FR-008).
int multiverseChecks(const std::string& basePins, const std::string& referencePath, const std::string& dataDir) {
    using namespace mg::xstats;
    std::string running, pinned;
    const std::string pinsDir = resolvePins(basePins, "", running, pinned);
    if (oracleNotRun("r7_stats_multiverse")) return 0;
    mg::Json pins, ref;
    if (!loadJson(pinsDir + "/multiverse.json", pins) || !loadJson(referencePath, ref)) {
        std::fprintf(stderr, "r7_stats_multiverse: cannot read %s/multiverse.json or %s\n", pinsDir.c_str(), referencePath.c_str());
        return 1;
    }
    int cases = 0;
    for (const auto& c : pins["cases"].asArray()) {
        ++cases;
        const std::string name = c["name"].asString();
        const bool inline_ = c.contains("declaration");
        const mg::Json decl = inline_ ? c["declaration"] : ref["cases"][name]["declaration"];
        const mg::Json rows = inline_ ? c["rows"] : ref["cases"][name]["raw"]["rows"];
        try {
            const auto problems = validateMultiverse(decl, rows);
            mg::Json got = mg::Json::array();
            for (const auto& x : problems) got.push(mg::Json(x));
            expect(got == c["problems"], name + ": validate_multiverse " + got.dump() + " vs " + c["problems"].dump());
            const mg::Json curve = specificationCurve(decl, rows, c["frozen_estimate"]);
            expect(mg::sha256Hex(pyJsonDumps(curve, 2)) == c["curve_sha256"].asString(), name + ": curve differs from stats.py:\n" + pyJsonDumps(curve, 2).substr(0, 3000));
            expect(mg::sha256Hex(curveSvg(curve)) == c["svg_sha256"].asString(), name + ": svg differs from stats.py:\n" + curveSvg(curve).substr(0, 1500));
            if (!inline_) {
                const mg::Json& rc = ref["cases"][name];
                const mg::Json& s = curve["summary"];
                if (rc.contains("expected_label")) expect(s["label"].asString() == rc["expected_label"].asString(), name + ": label from construction");
                if (rc.contains("expected_same_sign_share"))
                    expect(std::fabs(s["same_sign_share"].asDouble() - rc["expected_same_sign_share"].asDouble()) < 1e-12, name + ": same-sign share");
                expect(s["n"].asInt() == rc["expected_n"].asInt(), name + ": n");
                if (rc.contains("expected_n_full")) expect(curve["n_full"].asInt() == rc["expected_n_full"].asInt() && curve["sampled"].asBool(), name + ": sample");
            }
        } catch (const std::exception& e) {
            expect(false, name + ": raised " + e.what());
        }
    }
    for (const char* file : {"multiverse-baseline-hl.json", "multiverse-baseline-mean.json"}) {
        mg::Json doc;
        expect(loadJson(dataDir + "/" + file, doc), std::string(file) + " readable");
        const mg::Json curve = specificationCurve(doc["declaration"], doc["raw"]["rows"], doc["declaration"]["frozen_estimate"]);
        int prereg = 0;
        for (const auto& sp : curve["specifications"].asArray())
            if (sp["preregistered"].asBool()) {
                ++prereg;
                expect(sp["estimate"].type() == mg::Json::Type::Double && sp["estimate"].asDouble() == doc["declaration"]["frozen_estimate"].asDouble(),
                       std::string(file) + ": preregistered estimate " + sp["estimate"].dump() + " != frozen " + doc["declaration"]["frozen_estimate"].dump());
            }
        expect(prereg == 1, std::string(file) + ": one preregistered specification");
    }
    // formatting helpers (Python format specs and html.escape)
    expect(pyFormatG(0.000123456, 3) == "0.000123" && pyFormatG(12345.0, 3) == "1.23e+04" && pyFormatG(-0.0, 3) == "-0" && pyFormatG(100.0, 3) == "100" &&
               pyFormatG(1000.0, 3) == "1e+03" && pyFormatG(0.00001234, 3) == "1.23e-05",
           "format .3g");
    expect(pyFormatFixed(2.675, 2) == "2.67" && pyFormatFixed(-0.0001, 2) == "-0.00" && pyFormatFixed(720.0, 0) == "720", "format .2f/.0f");
    expect(htmlEscape("a<b>&\"'") == "a&lt;b&gt;&amp;&quot;&#x27;", "html.escape");
    expect(pyJsonDumps(mg::Json::parse(R"({"b": [1, 2.0, "\u00e9\ud83c\udfb5"], "a": {}, "c": []})").value(), -1) ==
               R"({"a":{},"b":[1,2.0,"\u00e9\ud83c\udfb5"],"c":[]})",
           "json.dumps compact with ensure_ascii");
    if (failures) {
        std::fprintf(stderr, "r7_stats_multiverse: %d of %d checks failed\n", failures, checked);
        return 1;
    }
    std::printf("r7_stats_multiverse: OK (%d curves and SVGs equal to stats.py, 2 baseline tables, %d checks)\n", cases, checked);
    return 0;
}

// ---------------------------------------------------------------- MG-905 validation and the coverage simulation
// Expected values: the reference files, the committed coverage record (written by stats.py validate --simulate) and
// planted edits of a copy of the reference folder.
std::string readAll(const std::string& path) {
    std::ifstream in(path, std::ios::binary);
    std::ostringstream ss;
    ss << in.rdbuf();
    std::string t = ss.str(), out;
    for (char ch : t)
        if (ch != '\r') out += ch;  // the committed files may be checked out with CRLF
    return out;
}

int validateChecks(const std::string& refDir, const std::string& recordPath, const std::string& workDir) {
    namespace fs = std::filesystem;
    using namespace mg::xstats;
    mg::Json record;
    if (!loadJson(recordPath, record)) {
        std::fprintf(stderr, "r7_stats_validate: cannot read %s\n", recordPath.c_str());
        return 3;
    }
    // 1. every id validated with its reference case count, bound to a C++ function, one deviation per id
    const mg::Json doc = validatedMethodsDocument(refDir, record);
    int ids = 0;
    for (const auto& b : methodBindings()) {
        ++ids;
        mg::Json ref;
        expect(loadJson(refDir + "/" + b.id + ".json", ref), b.id + ": reference readable");
        const mg::Json row = doc["methods"][b.id];
        expect(row["status"].asString() == "validated", b.id + ": validated (" + row["failures"].dump() + ")");
        expect(row["cases"].asInt() == static_cast<std::int64_t>(ref["cases"].size()) && row["cases"].asInt() > 0, b.id + ": case count");
        expect(row["oracle"].asString() == ref["function"].asString(), b.id + ": oracle is the reference file's stats.py function");
        expect(row["function"].asString().rfind("mg::xstats::", 0) == 0 && row["command"].asString().rfind("studio stats ", 0) == 0,
               b.id + ": bound to a C++ function and a command");
        int dev = 0;
        for (const auto& d : doc["deviations"].asArray())
            if (d["id"].asString() == b.id) {
                ++dev;
                expect(d["old"].asString() == "stats.py:" + ref["function"].asString() && d["new"].asString() == row["function"].asString() &&
                           d["date"].asString() == "2026-12-07",
                       b.id + ": deviation old/new/date");
            }
        expect(dev == 1, b.id + ": exactly one deviation");
    }
    expect(ids == 20 && doc["methods"].size() == 20 && doc["deviations"].size() == 20, "20 ids");
    expect(doc["methods"]["cluster_bootstrap_ci"]["min_clusters"] == record["min_clusters"], "min_clusters from the record");
    // 2. no record: the cluster bootstrap fails with the stats.py text
    const mg::Json noRecord = validatedMethodsDocument(refDir, mg::Json());
    const mg::Json cb = noRecord["methods"]["cluster_bootstrap_ci"];
    expect(cb["status"].asString() == "failed" && cb["failures"].size() >= 1 &&
               cb["failures"].asArray().back().asString() == "no simulated cluster count reaches coverage 0.93",
           "no record: cluster_bootstrap_ci failed");
    expect(noRecord["notes"]["wilson_ci_clustered"].asString().find("coverage nan, not simulated") != std::string::npos, "no record: Wilson note");
    // 3. planted: fisher_exact expectation + 1e-4 fails with the stats.py text; a missing file is unreadable
    std::error_code ec;
    const fs::path work = fs::path(workDir) / "r7_stats_validate";
    fs::remove_all(work, ec);
    fs::create_directories(work, ec);
    fs::copy(refDir, work, fs::copy_options::recursive | fs::copy_options::overwrite_existing, ec);
    mg::Json fisher;
    loadJson((work / "fisher_exact.json").string(), fisher);
    mg::Json cases = fisher["cases"];
    mg::Json first = cases.asArray()[0];
    std::string key;
    double want = 0.0;
    for (const auto& [k, v] : first["expect"].asObject())
        if (key.empty() && v.isNumber()) {
            key = k;
            want = v.asDouble() + 1e-4;
        }
    mg::Json ex = first["expect"];
    ex[key] = want;
    first["expect"] = ex;
    mg::JsonArray arr = cases.asArray();
    arr[0] = first;
    fisher["cases"] = mg::Json(arr);
    {
        std::ofstream out(work / "fisher_exact.json", std::ios::binary | std::ios::trunc);
        out << fisher.dump();
    }
    fs::remove(work / "holm.json", ec);
    const mg::Json planted = validatedMethodsDocument(work.string(), record);
    const mg::Json pf = planted["methods"]["fisher_exact"];
    const std::string prefix = first["name"].asString() + ": " + key + " = ";
    const double tol = first.contains("tolerance") ? first["tolerance"].asDouble() : kToleranceClosed;
    const std::string suffix = ", expected " + pyRepr(want) + " (tolerance " + pyFormatG(tol) + ")";
    const std::string text = pf["failures"].size() ? pf["failures"].asArray()[0].asString() : "";
    expect(pf["status"].asString() == "failed" && pf["failures"].size() == 1 && text.rfind(prefix, 0) == 0 && text.size() > suffix.size() &&
               text.compare(text.size() - suffix.size(), suffix.size(), suffix) == 0,
           "planted fisher_exact + 1e-4 fails: " + text);
    const mg::Json ph = planted["methods"]["holm"];
    expect(ph["status"].asString() == "failed" && ph["cases"].asInt() == 0 && ph["failures"].size() == 1 &&
               ph["failures"].asArray()[0].asString() == "reference file unreadable: FileNotFoundError",
           "missing holm.json is unreadable");
    int stillValid = 0;
    for (const auto& [id, row] : planted["methods"].asObject()) stillValid += row["status"].asString() == "validated";
    expect(stillValid == 18, "the other 18 ids stay validated");
    fs::remove_all(work, ec);
    // 4. the full coverage simulation equals the committed record byte for byte
    const mg::Json sim = runSimulation();
    const std::string bytes = pyJsonDumps(sim, 1) + "\n";
    expect(bytes == readAll(recordPath), "simulated record equals " + fs::path(recordPath).filename().string() + " byte for byte");
    if (failures) {
        std::fprintf(stderr, "r7_stats_validate: %d of %d checks failed\n", failures, checked);
        return 1;
    }
    std::printf("r7_stats_validate: OK (20/20 ids validated, planted failures detected, simulation record identical, %d checks)\n", checked);
    return 0;
}

// ---------------------------------------------------------------- chore C48-2: decisions under each runtime pin set
// Every runtime pin set (tests/fixtures/runtime-pins/<label>) is compared with the Windows pins and expected files it
// stands in for: stats-pins/*.json with tests/r6/stats/r7/pins, stats-captures/*.json with tests/r6/stats/r7/captures,
// metrics/baseline_v1.txt with tests/fixtures/metrics/baseline_v1.txt, power_reference.json with
// tests/r6/stats/power_reference.json and goldens/<path> with the repository file <path>. Every decision must be identical: integers, booleans, nulls, keys, lengths,
// strings (labels, categories, verdicts, the per-specification codes of multiverse_decisions.json, refusal texts; the
// two CPython wordings of a float ZeroDivisionError count as one). Floating values (doubles, 16-digit hex bits and
// decimal strings) may differ, within 4 ULP or 1e-12 relative (the section 2a bound for derived values); the largest
// ULP distance is reported. A sha256 may differ only where the pinned content is not a decision and its decisions are
// compared elsewhere: curve_sha256 and svg_sha256 (multiverse_decisions.json), the sequence hashes of gauss and
// betavariate draws (their first draws) and a report's content_hash (the report itself). Committed files only, so it runs on every platform. Planted: a flipped
// boolean, a changed specification code and a changed integer must be reported; a 1 ULP change must pass.
struct PinCompare {
    long long leaves = 0, floats = 0, hashes = 0;
    std::int64_t maxUlps = 0;
    double maxRelative = 0;
    std::vector<std::string> problems;
};

bool isHexText(const std::string& t, std::size_t n) {
    return t.size() == n && std::all_of(t.begin(), t.end(), [](char ch) { return (ch >= '0' && ch <= '9') || (ch >= 'a' && ch <= 'f'); });
}
bool decimalText(const std::string& t, double& out) {
    if (t.empty() || t.find_first_of("0123456789") == std::string::npos || t.find_first_not_of("0123456789+-.eE") != std::string::npos) return false;
    char* end = nullptr;
    out = std::strtod(t.c_str(), &end);
    return end == t.c_str() + t.size();
}
bool hashMayDiffer(const std::string& path) {
    auto ends = [&](const char* suf) { const std::string x(suf); return path.size() >= x.size() && path.compare(path.size() - x.size(), x.size(), x) == 0; };
    return ends(".curve_sha256") || ends(".svg_sha256") || ends(".content_hash") || ((path.find(".gauss.") != std::string::npos || path.find("betavariate[") != std::string::npos) && ends(".sha256"));
}
void compareFloat(double got, double want, const std::string& path, PinCompare& r) {
    ++r.leaves;
    if (bitsOf(got) == bitsOf(want)) return;
    ++r.floats;
    const std::int64_t u = ulpDistance(got, want);
    const double rel = want != 0.0 ? std::fabs(got - want) / std::fabs(want) : std::fabs(got - want);
    r.maxUlps = std::max(r.maxUlps, u);
    r.maxRelative = std::max(r.maxRelative, rel);
    if (!withinDerived(got, want)) r.problems.push_back(path + ": " + mg::xstats::pyRepr(got) + " vs Windows " + mg::xstats::pyRepr(want) + " (" + std::to_string(u) + " ULP, beyond 1e-12 relative)");
}
void comparePinJson(const mg::Json& got, const mg::Json& want, const std::string& path, PinCompare& r) {
    using T = mg::Json::Type;
    if (want.isObject() && got.isObject()) {
        for (const auto& [k, v] : want.asObject())
            if (!got.contains(k)) r.problems.push_back(path + "." + k + ": missing (decision differs)");
        for (const auto& [k, v] : got.asObject()) {
            if (!want.contains(k)) r.problems.push_back(path + "." + k + ": extra key (decision differs)");
            else comparePinJson(v, want[k], path + "." + k, r);
        }
        return;
    }
    if (want.isArray() && got.isArray()) {
        if (want.size() != got.size()) {
            r.problems.push_back(path + ": length " + std::to_string(got.size()) + " vs Windows " + std::to_string(want.size()) + " (decision differs)");
            return;
        }
        for (std::size_t i = 0; i < want.size(); ++i) comparePinJson(got.asArray()[i], want.asArray()[i], path + "[" + std::to_string(i) + "]", r);
        return;
    }
    if (want.type() == T::Double && got.type() == T::Double) {
        compareFloat(got.asDouble(), want.asDouble(), path, r);
        return;
    }
    ++r.leaves;
    if (want.isString() && got.isString()) {
        const std::string g = got.asString(), w = want.asString();
        if (g == w || sameErrorText(w, g)) return;
        double gd = 0, wd = 0;
        if (isHexText(g, 16) && isHexText(w, 16)) {
            --r.leaves;
            compareFloat(fromHex(g), fromHex(w), path, r);
            return;
        }
        if (isHexText(g, 64) && isHexText(w, 64) && hashMayDiffer(path)) {
            ++r.hashes;
            return;
        }
        if (decimalText(g, gd) && decimalText(w, wd)) {
            --r.leaves;
            compareFloat(gd, wd, path, r);
            return;
        }
        r.problems.push_back(path + ": '" + g.substr(0, 120) + "' vs Windows '" + w.substr(0, 120) + "' (decision differs)");
        return;
    }
    if (!(got == want) || got.type() != want.type()) r.problems.push_back(path + ": " + got.dump().substr(0, 120) + " vs Windows " + want.dump().substr(0, 120) + " (decision differs)");
}
// metric baseline lines: "fixture=.. id=.. unknown=.. value=.. confidence=..", value and confidence are floats
void compareBaseline(const std::string& got, const std::string& want, const std::string& path, PinCompare& r) {
    auto lines = [](const std::string& t) {
        std::vector<std::string> out;
        std::istringstream in(t);
        for (std::string l; std::getline(in, l);) {
            if (!l.empty() && l.back() == '\r') l.pop_back();
            out.push_back(l);
        }
        return out;
    };
    const auto g = lines(got), w = lines(want);
    if (g.size() != w.size()) {
        r.problems.push_back(path + ": " + std::to_string(g.size()) + " lines vs Windows " + std::to_string(w.size()));
        return;
    }
    for (std::size_t i = 0; i < w.size(); ++i) {
        std::istringstream gs(g[i]), ws(w[i]);
        std::vector<std::string> gt, wt;
        for (std::string t; gs >> t;) gt.push_back(t);
        for (std::string t; ws >> t;) wt.push_back(t);
        const std::string where = path + " line " + std::to_string(i + 1);
        if (gt.size() != wt.size()) { r.problems.push_back(where + ": field count (decision differs)"); continue; }
        for (std::size_t k = 0; k < wt.size(); ++k) {
            ++r.leaves;
            if (gt[k] == wt[k]) continue;
            const auto eq = wt[k].find('=');
            const std::string key = wt[k].substr(0, eq == std::string::npos ? 0 : eq);
            double gd = 0, wd = 0;
            if ((key == "value" || key == "confidence") && gt[k].compare(0, eq + 1, wt[k], 0, eq + 1) == 0 && decimalText(gt[k].substr(eq + 1), gd) &&
                decimalText(wt[k].substr(eq + 1), wd)) {
                --r.leaves;
                compareFloat(gd, wd, where + " " + key, r);
            } else {
                r.problems.push_back(where + ": " + gt[k] + " vs Windows " + wt[k] + " (decision differs)");
            }
        }
    }
}

int runtimePinsCheck(const std::string& rootArg) {
    namespace fs = std::filesystem;
    const fs::path root = rootArg;
    const fs::path basePins = root / "tests" / "r6" / "stats" / "r7" / "pins", baseCaptures = root / "tests" / "r6" / "stats" / "r7" / "captures";
    const fs::path baseBaseline = root / "tests" / "fixtures" / "metrics" / "baseline_v1.txt", basePower = root / "tests" / "r6" / "stats" / "power_reference.json";
    mg::Json crt;
    const std::string windows = loadJson((basePins / "crt.json").string(), crt) ? crt["math_runtime"].asString() : "unrecorded";
    std::vector<std::string> pinNames;
    std::error_code ec;
    for (const auto& e : fs::directory_iterator(basePins, ec))
        if (e.path().extension() == ".json" && e.path().filename() != "crt.json") pinNames.push_back(e.path().filename().string());
    std::sort(pinNames.begin(), pinNames.end());
    int sets = 0;
    for (const auto& set : mg::testfx::runtimePinSets(root)) {
        ++sets;
        const std::string label = set.filename().string();
        PinCompare r;
        const auto runtimes = mg::testfx::runtimePinSetRuntimes(set);
        expect(!runtimes.empty(), label + ": runtime.json lists no math runtime");
        for (const auto& rt : runtimes) expect(rt != windows, label + ": lists the Windows pins' runtime " + rt);
        int files = 0;
        // A set recorded without the pins' CPython (record.cmake without -DPYTHON) holds only C++ values: no stats-pins
        // folder and no power_reference.json, and runtime.json says so in "python"; the oracle checks are then Not Run on
        // its runtime. A set with Python files must not claim otherwise, so a missing folder is never mistaken for one.
        mg::Json rj;
        loadJson((set / "runtime.json").string(), rj);
        const bool pythonFree = rj["python"].isString() && rj["python"].asString().rfind("not recorded", 0) == 0;
        const bool hasOracle = fs::is_directory(set / "stats-pins", ec);
        expect(pythonFree != hasOracle, label + (hasOracle ? ": runtime.json says python not recorded but stats-pins exists"
                                                           : ": no stats-pins folder and runtime.json \"python\" does not say \"not recorded\""));
        expect(!(pythonFree && fs::is_regular_file(set / "power_reference.json", ec)), label + ": power_reference.json in a set recorded without Python");
        if (pythonFree) std::printf("runtime pin set %s: recorded without CPython (%s); its stats.py oracle checks are Not Run\n", label.c_str(), rj["python"].asString().c_str());
        for (const auto& name : pinNames) {  // the full stats pin set
            if (!hasOracle) break;
            mg::Json got, want;
            if (!loadJson((set / "stats-pins" / name).string(), got)) { r.problems.push_back("stats-pins/" + name + " missing"); continue; }
            loadJson((basePins / name).string(), want);
            comparePinJson(got, want, "stats-pins/" + name, r);
            ++files;
        }
        for (const auto& e : fs::directory_iterator(set / "stats-captures", ec)) {  // only the captures that differ
            mg::Json got, want;
            const std::string name = e.path().filename().string();
            if (!loadJson(e.path().string(), got) || !loadJson((baseCaptures / name).string(), want)) { r.problems.push_back("stats-captures/" + name + ": no Windows capture of that name"); continue; }
            comparePinJson(got, want, "stats-captures/" + name, r);
            ++files;
        }
        if (fs::is_regular_file(set / "metrics" / "baseline_v1.txt")) {
            compareBaseline(readAll((set / "metrics" / "baseline_v1.txt").string()), readAll(baseBaseline.string()), "metrics/baseline_v1.txt", r);
            ++files;
        }
        // MG-3527: the v2 metric baseline is recorded on each runtime itself (never derived from v1); until it is, the
        // set's v2 comparison is pending and core.metric_baseline reports skipped on that runtime.
        if (fs::is_regular_file(set / "metrics" / "baseline_v2.txt")) {
            compareBaseline(readAll((set / "metrics" / "baseline_v2.txt").string()), readAll((baseBaseline.parent_path() / "baseline_v2.txt").string()),
                            "metrics/baseline_v2.txt", r);
            ++files;
        } else if (fs::is_regular_file(set / "metrics" / "baseline_v1.txt")) {
            std::printf("runtime pin set %s: metrics/baseline_v2.txt pending (record it on that runtime)\n", label.c_str());
        }
        if (fs::is_directory(set / "goldens", ec)) {  // goldens/<repository-relative path>: JSON expected files of cmake tests
            for (const auto& e : fs::recursive_directory_iterator(set / "goldens", ec)) {
                if (!e.is_regular_file()) continue;
                const std::string rel = fs::relative(e.path(), set / "goldens").generic_string();
                mg::Json got, want;
                if (!loadJson(e.path().string(), got) || !loadJson((root / rel).string(), want)) {
                    r.problems.push_back("goldens/" + rel + ": not JSON or no Windows file at " + rel);
                    continue;
                }
                comparePinJson(got, want, "goldens/" + rel, r);
                ++files;
            }
        }
        if (fs::is_regular_file(set / "power_reference.json")) {
            mg::Json got, want;
            loadJson((set / "power_reference.json").string(), got);
            loadJson(basePower.string(), want);
            comparePinJson(got, want, "power_reference.json", r);
            ++files;
        }
        for (const auto& p : r.problems) expect(false, label + ": " + p);
        std::string names;
        for (const auto& rt : runtimes) names += (names.empty() ? "" : ", ") + rt;
        std::printf("runtime pin set %s (%s): %d files, %lld values compared, every decision identical to the Windows pins%s; %lld floating values differ "
                    "(largest %lld ULP, relative %.3g); %lld hashes differ with their decisions compared\n",
                    label.c_str(), names.c_str(), files, r.leaves, r.problems.empty() ? "" : " NOT", r.floats, static_cast<long long>(r.maxUlps), r.maxRelative,
                    r.hashes);
    }
    // planted (always, on the Windows files): a flipped boolean, a changed specification code and a changed integer are
    // decisions that must be reported; a 1 ULP change is not
    {
        mg::Json power, decisions;
        loadJson((basePins / "power.json").string(), power);
        loadJson((basePins / "multiverse_decisions.json").string(), decisions);
        auto planted = [&](const mg::Json& want, const std::function<bool(mg::Json&)>& edit, const std::string& what, bool mustReport) {
            mg::Json got = mg::Json::parse(want.dump()).value();
            const bool edited = edit(got);
            PinCompare r;
            comparePinJson(got, want, "planted", r);
            expect(edited && (mustReport ? !r.problems.empty() : r.problems.empty() && r.floats == 1), "planted " + what + (mustReport ? " not reported" : " reported or not counted"));
        };
        std::function<bool(mg::Json&, mg::Json::Type)> first = [&](mg::Json& j, mg::Json::Type t) -> bool {
            if (j.type() == t) {
                if (t == mg::Json::Type::Bool) j = mg::Json(!j.asBool());
                else if (t == mg::Json::Type::Int) j = mg::Json(j.asInt() + 1);
                else j = mg::Json(std::nextafter(j.asDouble(), 2.0));
                return true;
            }
            if (j.isArray()) { for (auto& x : j.mutArray()) if (first(x, t)) return true; }
            if (j.isObject()) { for (auto& [k, x] : j.mutObject()) if (first(x, t)) return true; }
            return false;
        };
        planted(power, [&](mg::Json& j) { return first(j, mg::Json::Type::Bool); }, "flipped boolean in power.json", true);
        planted(power, [&](mg::Json& j) { return first(j, mg::Json::Type::Int); }, "changed integer in power.json", true);
        planted(power, [&](mg::Json& j) { return first(j, mg::Json::Type::Double); }, "1 ULP change in power.json", false);
        planted(decisions, [&](mg::Json& j) {
            auto& codes = j.mutObject()["cases"].mutArray()[0].mutObject()["specifications"];
            std::string c = codes.asString();
            if (c.empty()) return false;
            c[0] = c[0] == 'T' ? 'F' : 'T';
            codes = mg::Json(c);
            return true;
        }, "changed specification code in multiverse_decisions.json", true);
    }
    if (failures) {
        std::fprintf(stderr, "r7_stats_runtime_pins: %d of %d checks failed\n", failures, checked);
        return 1;
    }
    std::printf("r7_stats_runtime_pins: OK (%d runtime pin sets, every decision identical to the Windows pins (%s); planted decision changes reported)\n", sets,
                windows.c_str());
    return 0;
}

}  // namespace

MG_TEST_MAIN_ARGS(r7_stats_check, int argc, char** argv) {
    if (argc == 2 && std::string(argv[1]) == "math_runtime") {  // chore C48-2: the runtime pin set key
        std::printf("%s\n", mg::platform::mathRuntime().c_str());
        return 0;
    }
    if (argc >= 3) {
        const std::string mode = argv[1];
        if (mode == "python_math") {  // chore C42 (was portable_math): [--crt RUNTIME] [--plant erfc5]
            std::string forced, plant;
            for (int k = 3; k + 1 < argc; k += 2) {
                if (std::string(argv[k]) == "--crt") forced = argv[k + 1];
                if (std::string(argv[k]) == "--plant") plant = argv[k + 1];
            }
            return pythonMath(argv[2], forced, plant);
        }
        if (mode == "python_math_dump" && argc >= 4) return pythonMathDump(argv[2], argv[3]);
        if (mode == "python_rng") return pythonRng(argv[2]);
        if (mode == "draw_order") return drawOrder(argv[2]);
        if (mode == "paired")  // MG-899
            return referenceFiles(argv[2], {"wilcoxon_signed_rank_exact", "sign_test", "permutation_test", "hodges_lehmann", "tost"}, "r7_stats_paired");
        if (mode == "proportion") {  // MG-900
            pyIntCases();
            boundaryCases();
            return referenceFiles(argv[2], {"exact_mcnemar", "exact_binomial", "fisher_exact", "rule_of_three", "wilson_ci"}, "r7_stats_proportion");
        }
        if (mode == "adjust")  // MG-902
            return referenceFiles(argv[2], {"holm", "bh_fdr"}, "r7_stats_adjust");
        if (mode == "bootstrap")  // MG-902
            return referenceFiles(argv[2], {"percentile_bootstrap_ci", "cluster_bootstrap_ci"}, "r7_stats_bootstrap");
        if (mode == "power" && argc >= 4)  // MG-903: <pins dir> <power_reference.json>
            return powerChecks(argv[2], argv[3]);
        if (mode == "multiverse" && argc >= 5)  // MG-904: <pins dir> <multiverse_reference.json> <data dir>
            return multiverseChecks(argv[2], argv[3], argv[4]);
        if (mode == "validate" && argc >= 5)  // MG-905: <reference dir> <coverage record> <work dir>
            return validateChecks(argv[2], argv[3], argv[4]);
        if (mode == "runtime_pins")  // chore C48-2: <repo root>
            return runtimePinsCheck(argv[2]);
        if (mode == "association")  // MG-901
            return referenceFiles(argv[2], {"spearman", "kendall_tau_b", "icc_oneway", "mann_whitney_auc", "cohen_kappa", "cluster_mean_t"},
                                  "r7_stats_association");
    }
    std::fprintf(stderr, "usage: r7_stats_check python_math|python_rng|draw_order <pins dir> | paired|proportion|association|adjust|bootstrap <reference dir> | power <pins dir> <power_reference.json>\n");
    return 2;
}
