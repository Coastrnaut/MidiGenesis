// MG-237 acceptance: six bounded integer-sequence strategies. Each sequence is checked twice: against a short prefix
// written here by hand from the definition (identified by its OEIS A-number; no OEIS data copied), and against an
// independent re-derivation in this file that uses a different construction from the one in the generator. Each
// strategy's mapping is then read back from its notes, must hold over seeds and metres, and must fail for the other
// strategies and for the existing sequence strategies it could be confused with. Written before the implementation.
#include "mg_test_main.h"
#include <QtTest>

#include <cmath>
#include <functional>
#include <map>
#include <numeric>
#include <set>

#include "midigenesis/generators/integer_sequences.h"
#include "strategy_test_support.h"

using namespace mg;
using namespace mg::gen;
using namespace mgtest;
namespace is = mg::gen::intseq;

namespace {

const std::vector<std::string> kIds = {"is_prime_gap_rhythm", "is_golomb_staircase", "is_vdc_fill",
                                       "is_beatty_hocket", "is_stern_brocot_polyrhythm", "is_rudin_shapiro_walk"};
const std::vector<std::string> kExisting = {"prime_degrees", "golomb_durations", "van_der_corput_melody", "stern_diatomic_melody",
                                            "rudin_shapiro_accents", "polyrhythm_layers", "hocket"};

// ---- independent constructions ----
std::vector<int> refPrimeGaps(int count) {  // trial division
    std::vector<int> p;
    for (int x = 2; static_cast<int>(p.size()) <= count; ++x) {
        bool prime = true;
        for (int d = 2; d * d <= x; ++d) if (x % d == 0) { prime = false; break; }
        if (prime) p.push_back(x);
    }
    std::vector<int> g;
    for (int k = 0; k < count; ++k) g.push_back(p[static_cast<std::size_t>(k + 1)] - p[static_cast<std::size_t>(k)]);
    return g;
}
std::vector<int> refGolomb(int count) {  // self-description: value k is written a(k) times
    std::vector<int> a = {0, 1, 2, 2};
    for (int k = 3; static_cast<int>(a.size()) <= count; ++k)
        for (int r = 0; r < a[static_cast<std::size_t>(k)]; ++r) a.push_back(k);
    return a;  // a[n], n >= 1
}
double refVdc(std::int64_t n, int base) {  // digit expansion as a floating fraction
    double v = 0, scale = 1.0 / base;
    for (; n > 0; n /= base, scale /= base) v += static_cast<double>(n % base) * scale;
    return v;
}
std::int64_t refBeatty(std::int64_t n, bool phi) {
    long double a = phi ? (1.0L + std::sqrt(5.0L)) / 2.0L : std::sqrt(2.0L);
    return static_cast<std::int64_t>(std::floor(static_cast<long double>(n) * a));
}
std::int64_t refStern(std::int64_t n) {  // memoised recursion
    static std::map<std::int64_t, std::int64_t> memo;
    if (n < 2) return n;
    if (auto it = memo.find(n); it != memo.end()) return it->second;
    std::int64_t v = n % 2 == 0 ? refStern(n / 2) : refStern(n / 2) + refStern(n / 2 + 1);
    memo[n] = v;
    return v;
}
int refRudinShapiro(std::int64_t n) {  // recursion r(2n) = r(n), r(4n+1) = r(n), r(4n+3) = -r(2n+1)
    if (n == 0) return 1;
    if (n % 2 == 0) return refRudinShapiro(n / 2);
    if (n % 4 == 1) return refRudinShapiro(n / 4);
    return -refRudinShapiro(n / 2);
}

Tick halfBeat(const StrategyInput& in) { return in.ctx.timeMap.ticksPerBeat(in.startBar) / 2; }
Tick barStart(const StrategyInput& in, int b) { return in.ctx.barTick(in.startBar + b); }
Tick barLen(const StrategyInput& in) { return barStart(in, 1) - barStart(in, 0); }
int stepsPerBar(const StrategyInput& in) { return static_cast<int>(barLen(in) / halfBeat(in)); }
int totalSteps(const StrategyInput& in) { return stepsPerBar(in) * in.bars; }
int midOf(const StrategyInput& in) { return in.low + (in.high - in.low) / 2; }
std::vector<int> tones(const StrategyInput& in, Tick t, int lo, int hi) {
    std::vector<int> v;
    for (int p = lo; p <= hi; ++p) if (chordTone(in, t, p)) v.push_back(p);
    return v;
}
std::vector<int> scaleIn(const StrategyInput& in) {
    std::vector<int> v;
    for (int p = in.low; p <= in.high; ++p) if (inScale(in, p)) v.push_back(p);
    return v;
}
int rankIn(const std::vector<int>& v, int p) { auto it = std::find(v.begin(), v.end(), p); return it == v.end() ? -1 : static_cast<int>(it - v.begin()); }
// One note on every half-beat step, else empty.
std::vector<Note> monoSteps(const StrategyInput& in, const std::vector<Note>& v) {
    if (v.size() != static_cast<std::size_t>(totalSteps(in))) return {};
    for (std::size_t k = 0; k < v.size(); ++k)
        if (v[k].start != barStart(in, 0) + static_cast<Tick>(k) * halfBeat(in) || v[k].duration != halfBeat(in)) return {};
    return v;
}

std::string genericViolation(const StrategyInput& in, const std::vector<Note>& v) {
    if (v.empty()) return "no notes";
    Tick t0 = barStart(in, 0), t1 = barStart(in, in.bars);
    std::set<std::pair<Tick, int>> seen;
    for (const auto& n : v) {
        if (n.duration <= 0 || n.start < t0 || n.end() > t1) return "outside span";
        if (n.pitch < in.low || n.pitch > in.high) return "outside register " + std::to_string(n.pitch);
        if (((n.start - t0) * std::lcm<Tick>(60, stepsPerBar(in))) % barLen(in) != 0) return "off the lattice bar / lcm(60, N) at " + std::to_string(n.start);
        if (n.velocity < 1 || n.velocity > 127) return "velocity";
        if (!seen.insert({n.start, n.pitch}).second) return "duplicate pitch at an onset";
    }
    std::map<Tick, int> perOnset;  // FR-008: bounded, at most two notes per onset
    for (const auto& n : v) if (++perOnset[n.start] > 2) return "more than two notes at an onset";
    return {};
}

using Prop = std::function<bool(const StrategyInput&, const std::vector<Note>&)>;
std::map<std::string, Prop> properties() {
    std::map<std::string, Prop> m;
    m["is_prime_gap_rhythm"] = [](const StrategyInput& in, const std::vector<Note>& v) {
        if (v.size() < 2) return false;
        Tick h = halfBeat(in), t1 = barStart(in, in.bars);
        auto gaps = refPrimeGaps(32 + static_cast<int>(v.size()) + 1);
        if (v[0].start != barStart(in, 0)) return false;
        for (std::size_t k = 0; k < v.size(); ++k) {
            auto ct = tones(in, v[k].start, in.low, in.high);
            if (rankIn(ct, v[k].pitch) != static_cast<int>(k % ct.size())) return false;
            if (k + 1 < v.size() && v[k].end() != v[k + 1].start) return false;
        }
        if (v.back().end() > t1) return false;
        for (int i0 = 0; i0 < 32; ++i0) {
            bool ok = true;
            for (std::size_t k = 0; ok && k + 1 < v.size(); ++k) ok = v[k + 1].start - v[k].start == std::min(gaps[static_cast<std::size_t>(i0) + k], 8) * h;
            Tick lastFull = std::min(gaps[static_cast<std::size_t>(i0) + v.size() - 1], 8) * h;
            if (ok && v.back().duration == std::min(lastFull, t1 - v.back().start) && v.back().start + lastFull >= t1) return true;
        }
        return false;
    };
    m["is_golomb_staircase"] = [](const StrategyInput& in, const std::vector<Note>& v) {
        auto mono = monoSteps(in, v);
        if (mono.empty()) return false;
        auto sp = scaleIn(in);
        auto a = refGolomb(16 + static_cast<int>(mono.size()) + 1);
        for (int n0 = 1; n0 <= 16; ++n0) {
            bool ok = true;
            for (std::size_t k = 0; ok && k < mono.size(); ++k)
                ok = mono[k].pitch == sp[static_cast<std::size_t>(a[static_cast<std::size_t>(n0) + k] - 1) % sp.size()];
            if (ok) return true;
        }
        return false;
    };
    m["is_vdc_fill"] = [](const StrategyInput& in, const std::vector<Note>& v) {
        int N = stepsPerBar(in);
        Tick h = halfBeat(in);
        std::map<Tick, std::vector<int>> at;
        for (const auto& n : v) { if (n.duration != h) return false; at[n.start].push_back(n.pitch); }
        for (int base : {2, 3})
            for (int r : {1, 2}) {
                bool ok = true;
                std::size_t expected = 0;
                for (int b = 0; ok && b < in.bars; ++b) {
                    int K = std::min(N, 2 + r * b);
                    std::map<int, double> chosen;
                    for (std::int64_t n = 0; static_cast<int>(chosen.size()) < K && n < 4096; ++n) {
                        double f = refVdc(n, base);
                        chosen.emplace(static_cast<int>(std::floor(f * N + 1e-9)), f);
                    }
                    for (const auto& [pos, f] : chosen) {
                        Tick t = barStart(in, b) + pos * h;
                        auto it = at.find(t);
                        auto ct = tones(in, t, in.low, in.high);
                        int want = ct[static_cast<std::size_t>(std::floor(f * static_cast<double>(ct.size()) + 1e-9))];
                        if (it == at.end() || it->second.size() != 1 || it->second[0] != want) { ok = false; break; }
                    }
                    expected += chosen.size();
                }
                if (ok && expected == at.size()) return true;
            }
        return false;
    };
    m["is_beatty_hocket"] = [](const StrategyInput& in, const std::vector<Note>& v) {
        auto mono = monoSteps(in, v);
        if (mono.empty()) return false;
        int mid = midOf(in), S = totalSteps(in);
        std::set<std::int64_t> lowSteps;
        for (std::size_t k = 0; k < mono.size(); ++k) if (mono[k].pitch < mid) lowSteps.insert(static_cast<std::int64_t>(k) + 1);
        for (bool phi : {false, true}) {
            std::set<std::int64_t> want;
            for (std::int64_t n = 1; refBeatty(n, phi) <= S; ++n) want.insert(refBeatty(n, phi));
            if (want == lowSteps) return true;
        }
        return false;
    };
    m["is_stern_brocot_polyrhythm"] = [](const StrategyInput& in, const std::vector<Note>& v) {
        int mid = midOf(in);
        Tick L = barLen(in);
        std::vector<std::pair<std::int64_t, std::int64_t>> got;
        for (int b = 0; b < in.bars; ++b) {
            std::vector<Note> lo, hi;
            for (const auto& n : v) if (n.start >= barStart(in, b) && n.start < barStart(in, b + 1)) (n.pitch < mid ? lo : hi).push_back(n);
            for (auto* layer : {&lo, &hi}) {
                auto c = static_cast<std::int64_t>(layer->size());
                if (c < 1) return false;
                for (std::int64_t i = 0; i < c; ++i) {
                    const Note& n = (*layer)[static_cast<std::size_t>(i)];
                    if (n.start != barStart(in, b) + L * i / c || n.duration != L / (2 * c) || !chordTone(in, n.start, n.pitch)) return false;
                }
            }
            got.push_back({static_cast<std::int64_t>(lo.size()), static_cast<std::int64_t>(hi.size())});
        }
        std::vector<std::pair<std::int64_t, std::int64_t>> pairs;  // all Calkin-Wilf pairs with both terms <= 6 (n < 64)
        for (std::int64_t n = 1; n < 64; ++n) if (refStern(n) <= 6 && refStern(n + 1) <= 6) pairs.push_back({refStern(n), refStern(n + 1)});
        for (std::size_t s0 = 0; s0 < pairs.size(); ++s0) {
            bool ok = true;
            for (std::size_t j = 0; ok && j < got.size(); ++j) ok = got[j] == pairs[(s0 + j) % pairs.size()];
            if (ok) return true;
        }
        return false;
    };
    m["is_rudin_shapiro_walk"] = [](const StrategyInput& in, const std::vector<Note>& v) {
        auto mono = monoSteps(in, v);
        if (mono.empty()) return false;
        auto sp = scaleIn(in);
        int S = static_cast<int>(sp.size());
        std::vector<int> idx;
        for (const auto& n : mono) { int r = rankIn(sp, n.pitch); if (r < 0) return false; idx.push_back(r); }
        for (std::int64_t n0 = 0; n0 < 64; ++n0) {
            bool ok = true;
            for (std::size_t k = 1; ok && k < idx.size(); ++k)
                ok = ((idx[k] - idx[k - 1] - refRudinShapiro(n0 + static_cast<std::int64_t>(k))) % S + S) % S == 0;
            if (ok) return true;
        }
        return false;
    };
    return m;
}

StrategyInput mkInput(Context c, int low = 60, int high = 91, int bars = 8) {
    StrategyInput in; in.ctx = std::move(c); in.role = TrackRole::Lead; in.startBar = 0; in.bars = bars; in.low = low; in.high = high;
    return in;
}
std::vector<NamedInput> validInputs() {
    return {{"fixture_dminor_4_4", mkInput(catalogFixtureContext())},
            {"emajor_3_4", mkInput(makeContext(4, "major", 3, 4, {"I", "vi", "IV", "V"}))},
            {"dminor_6_8", mkInput(makeContext(2, "minor", 6, 8, {"i", "iv", "VII", "III"}))},
            {"narrow_60_72", mkInput(catalogFixtureContext(), 60, 72)},
            {"gmajor_no_harmony", mkInput(makeContext(7, "major", 4, 4, {}))}};
}
std::string err(const std::string& id, const StrategyInput& in) {
    auto r = GeneratorRegistry::builtin().run(id, in, RandomStream(5));
    return r.ok() ? std::string("ok") : r.error().code;
}

}  // namespace

class TestIntegerSequences : public QObject {
    Q_OBJECT
private slots:
    void sequencesMatchHandWrittenPrefixes();
    void sequencesMatchIndependentConstructions();
    void registryContracts();
    void genericRulesHold();
    void propertiesHoldAcrossSeedsAndContexts();
    void propertyMatrixSeparatesStrategies();
    void typedErrors();
    void contextChordsAreOnlyRead();
    void diminishedTriadZoneFallback();
    void baselineFingerprintsUnchanged();
};

// Edge case: a diminished triad has the largest gap of any triad (6 semitones, so 5 consecutive non-chord pitches);
// with the minimum 12-semitone register both 6-pitch zones still hold a chord tone. All strategies must succeed and keep
// the generic rules. (The nearest-tone fallback in the generator only matters for sparser chord sets.)
void TestIntegerSequences::diminishedTriadZoneFallback() {
    auto in = mkInput(makeContext(0, "major", 4, 4, {"viio", "I"}), 60, 72);  // B-D-F; 60..65 zone, 66..72 zone
    QVERIFY(!in.ctx.chords.empty());
    for (const auto& id : kIds)
        for (std::uint64_t seed = 1; seed <= 5; ++seed) {
            auto r = GeneratorRegistry::builtin().run(id, in, RandomStream(seed));
            QVERIFY2(r.ok(), id.c_str());
            auto e = genericViolation(in, r.value());
            QVERIFY2(e.empty(), (id + " diminished seed " + std::to_string(seed) + ": " + e).c_str());
        }
}

void TestIntegerSequences::baselineFingerprintsUnchanged() { verifyBaselineFingerprints(); }

// Prefixes written by hand from the definitions (A-numbers identify the sequences; no OEIS data copied).
void TestIntegerSequences::sequencesMatchHandWrittenPrefixes() {
    const std::vector<int> gaps = {1, 2, 2, 4, 2, 4, 2, 4, 6, 2, 6, 4, 2, 4, 6, 6, 2, 6, 4, 2};  // A001223
    QCOMPARE(is::primeGaps(20), gaps);
    const int golomb[] = {1, 2, 2, 3, 3, 4, 4, 4, 5, 5, 5, 6, 6, 6, 6, 7, 7, 7, 7};  // A001462
    for (int n = 1; n <= 19; ++n) QCOMPARE(is::golomb(n), golomb[n - 1]);
    const std::pair<std::int64_t, std::int64_t> vdc[] = {{0, 1}, {1, 2}, {1, 4}, {3, 4}, {1, 8}, {5, 8}, {3, 8}, {7, 8}};
    for (int n = 0; n < 8; ++n) QCOMPARE(is::vanDerCorput(n, 2), vdc[n]);
    QCOMPARE(is::vanDerCorput(5, 3), std::make_pair(std::int64_t(7), std::int64_t(9)));  // 5 = 12 (base 3) -> 0.21 = 7/9
    const std::int64_t sqrt2[] = {1, 2, 4, 5, 7, 8, 9, 11, 12, 14};  // A001951
    const std::int64_t phi[] = {1, 3, 4, 6, 8, 9, 11, 12, 14, 16};   // A000201
    for (int n = 1; n <= 10; ++n) { QCOMPARE(is::beattySqrt2(n), sqrt2[n - 1]); QCOMPARE(is::beattyPhi(n), phi[n - 1]); }
    const std::int64_t stern[] = {0, 1, 1, 2, 1, 3, 2, 3, 1, 4, 3, 5, 2, 5, 3, 4, 1};  // A002487
    for (int n = 0; n <= 16; ++n) QCOMPARE(is::sternDiatomic(n), stern[n]);
    const int rs[] = {1, 1, 1, -1, 1, 1, -1, 1, 1, 1, 1, -1, -1, -1, 1, -1};  // A020985
    for (int n = 0; n < 16; ++n) QCOMPARE(is::rudinShapiro(n), rs[n]);
}

void TestIntegerSequences::sequencesMatchIndependentConstructions() {
    QCOMPARE(is::primeGaps(300), refPrimeGaps(300));
    auto g = refGolomb(500);
    for (int n = 1; n <= 500; ++n) QCOMPARE(is::golomb(n), g[static_cast<std::size_t>(n)]);
    for (int base : {2, 3, 5})
        for (std::int64_t n = 0; n < 500; ++n) {
            auto [num, den] = is::vanDerCorput(n, base);
            QVERIFY(num >= 0 && num < den);
            QVERIFY(std::abs(static_cast<double>(num) / static_cast<double>(den) - refVdc(n, base)) < 1e-12);
        }
    std::set<std::int64_t> a, b;
    for (std::int64_t n = 1; n <= 2000; ++n) {
        QCOMPARE(is::beattySqrt2(n), refBeatty(n, false));
        QCOMPARE(is::beattyPhi(n), refBeatty(n, true));
        a.insert(is::beattyPhi(n));
        b.insert(is::beattyPhi(n) + n);  // complementary Beatty sequence floor(n phi^2) (Rayleigh)
    }
    for (std::int64_t k = 1; k <= 3000; ++k) QVERIFY2(a.count(k) + b.count(k) == 1, "phi Beatty pair is not a partition");
    for (std::int64_t n = 0; n <= 4096; ++n) QCOMPARE(is::sternDiatomic(n), refStern(n));
    for (std::int64_t n = 0; n <= 4096; ++n) QCOMPARE(is::rudinShapiro(n), refRudinShapiro(n));
}

void TestIntegerSequences::registryContracts() {
    for (const auto& id : kIds) {
        auto info = GeneratorRegistry::builtin().info(id);
        QVERIFY2(info.ok(), id.c_str());
        QCOMPARE(info.value().category, std::string("sequence"));
        QCOMPARE(info.value().version, 1);
        QVERIFY(info.value().roles.front() == TrackRole::Lead);
        QVERIFY(info.value().provenance.find("original") != std::string::npos);
        QVERIFY(info.value().provenance.find("no OEIS data bundled") != std::string::npos);
    }
}

void TestIntegerSequences::genericRulesHold() {
    for (const auto& ni : validInputs())
        for (const auto& id : kIds)
            for (std::uint64_t seed = 1; seed <= 5; ++seed) {
                auto e = genericViolation(ni.in, run(id, ni.in, seed));
                QVERIFY2(e.empty(), (id + " @ " + ni.name + " seed " + std::to_string(seed) + ": " + e).c_str());
            }
}

void TestIntegerSequences::propertiesHoldAcrossSeedsAndContexts() {
    auto props = properties();
    for (const auto& ni : validInputs())
        for (const auto& id : kIds) {
            std::set<std::string> fps;
            for (std::uint64_t seed = 1; seed <= 5; ++seed) {
                auto v = run(id, ni.in, seed);
                QVERIFY2(props.at(id)(ni.in, v), (id + " property fails @ " + ni.name + " seed " + std::to_string(seed)).c_str());
                QCOMPARE(run(id, ni.in, seed), v);
                fps.insert(catalogFingerprint(v));
            }
            QVERIFY2(fps.size() >= 2, (id + " @ " + ni.name + " seed variety").c_str());
        }
}

void TestIntegerSequences::propertyMatrixSeparatesStrategies() {
    auto props = properties();
    std::vector<std::string> others = kIds;
    others.insert(others.end(), kExisting.begin(), kExisting.end());
    for (const auto& id : kIds)
        for (const auto& o : others) {
            if (o == id) continue;
            int holds = 0, total = 0;
            for (const auto& ni : validInputs())
                for (std::uint64_t seed = 1; seed <= 5; ++seed, ++total) holds += props.at(id)(ni.in, run(o, ni.in, seed)) ? 1 : 0;
            QVERIFY2(holds < total, (id + " property also holds for " + o).c_str());
        }
}

void TestIntegerSequences::typedErrors() {
    for (const auto& id : kIds) {
        QCOMPARE(err(id, mkInput(catalogFixtureContext(), 60, 91, 1)), std::string("integer_sequence.infeasible"));
        QCOMPARE(err(id, mkInput(catalogFixtureContext(), 60, 71)), std::string("integer_sequence.infeasible"));
        QCOMPARE(err(id, mkInput(catalogFixtureContext(), 60, 72, 2)), std::string("ok"));
    }
    RandomStream rng(1);
    auto u = is::integerSequenceStrategy("is_unknown", validInputs().front().in, rng);
    QVERIFY(!u.ok() && u.error().code == "integer_sequence.unknown_strategy");
}

void TestIntegerSequences::contextChordsAreOnlyRead() {
    auto in = validInputs().front().in;
    for (auto& c : in.ctx.chords) c.locked = true;
    auto before = in.ctx.chords;
    for (const auto& id : kIds) {
        RandomStream rng(3);
        QVERIFY(is::integerSequenceStrategy(id, in, rng).ok());
        QCOMPARE(in.ctx.chords, before);
    }
}

MG_QTEST_GUILESS_MAIN(test_integer_sequences, TestIntegerSequences)
#include "test_integer_sequences.moc"
