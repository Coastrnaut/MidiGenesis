// MG-248 acceptance: six expression strategies that change only velocity, timing, duration and articulation of a
// seeded base line. The base line is reproduced from the same substream; note lifecycle (pitches, order, count,
// positive non-overlapping notes) and global duration (span start, bar lines kept, span end) are checked, and every
// rule is recomputed independently over 5 seeds x 5 contexts. Each property fails for the other five and six named
// existing strategies (base reproduced from the comparator's own substream). Written before the implementation.
#include "mg_test_main.h"
#include <QtTest>

#include <algorithm>
#include <cmath>
#include <map>
#include <set>

#include "midigenesis/generators/expression_generation.h"
#include "strategy_test_support.h"

using namespace mg;
using namespace mg::gen;
using namespace mgtest;
namespace ex = mg::gen::ex;

namespace {

const std::vector<std::string> kIds = {"ex_phrase_crescendo", "ex_cadence_ritardando", "ex_articulation_contrast",
                                       "ex_accent_shaping", "ex_rubato_compensation", "ex_ensemble_timing"};
const std::vector<std::string> kExisting = {"gv_accent_redistribution", "gv_push_pull", "gv_swing_curve",
                                            "ne_delayed_climax", "contour_arch", "riser_build"};

Tick barStart(const StrategyInput& in, int b) { return in.ctx.barTick(in.startBar + b); }
Tick beatOf(const StrategyInput& in, int b) { return in.ctx.timeMap.ticksPerBeat(in.startBar + b); }
int barIndex(const StrategyInput& in, Tick t) { return in.ctx.timeMap.tickToBar(t).bar - in.startBar; }
std::vector<int> scaleIn(const StrategyInput& in) {
    std::vector<int> v;
    for (int p = in.low; p <= in.high; ++p) if (inScale(in, p)) v.push_back(p);
    return v;
}
std::vector<Note> byStart(std::vector<Note> v) {
    std::stable_sort(v.begin(), v.end(), [](const Note& a, const Note& b) { return a.start != b.start ? a.start < b.start : a.pitch < b.pitch; });
    return v;
}

// Independent maps and weights.
double rit(double x) { return x / 2 + x * x / 2; }
double rub(double x, double r) { return x <= 0.5 ? (1 + r) * x : (1 + r) / 2 + (1 - r) * (x - 0.5); }
int weight(const StrategyInput& in, Tick t) {
    int b = barIndex(in, t);
    Tick off = t - barStart(in, b), beat = beatOf(in, b);
    if (off % beat != 0) return 0;
    Tick k = off / beat;
    int num = in.ctx.timeMap.meterAtBar(in.startBar + b).numerator;
    if (k == 0) return 3;
    return (num == 4 && k == 2) || (num == 6 && k == 3) ? 2 : 1;
}

std::string generic(const StrategyInput& in, const std::vector<Note>& v) {
    if (v.empty()) return "no notes";
    Tick t0 = barStart(in, 0), t1 = barStart(in, in.bars);
    for (const auto& n : v) {
        if (n.duration <= 0 || n.start < t0 || n.end() > t1) return "outside span";
        if (n.pitch < in.low || n.pitch > in.high) return "outside register " + std::to_string(n.pitch);
        if (!inScale(in, n.pitch)) return "non-diatonic " + std::to_string(n.pitch);
        if (n.velocity < 1 || n.velocity > 127) return "velocity";
    }
    return {};
}

// Lifecycle (same pitches, order and count as the base; positive, non-overlapping, strictly increasing onsets) and
// global duration (first onset at the span start, every bar line keeps an onset, last note ends at the span end).
bool lifecycle(const StrategyInput& in, const std::vector<Note>& v, const std::vector<Note>& base) {
    if (v.size() != base.size() || v.empty()) return false;
    Tick prevEnd = barStart(in, 0);
    std::set<Tick> onsets;
    for (std::size_t i = 0; i < v.size(); ++i) {
        if (v[i].pitch != base[i].pitch || v[i].duration <= 0 || v[i].start < prevEnd) return false;
        if (i > 0 && v[i].start <= v[i - 1].start) return false;
        prevEnd = v[i].end();
        onsets.insert(v[i].start);
    }
    for (int b = 0; b < in.bars; ++b) if (!onsets.count(barStart(in, b))) return false;
    return v.front().start == barStart(in, 0) && v.back().end() == barStart(in, in.bars);
}

bool sameTiming(const std::vector<Note>& v, const std::vector<Note>& base) {
    for (std::size_t i = 0; i < v.size(); ++i) if (v[i].start != base[i].start || v[i].duration != base[i].duration) return false;
    return true;
}

bool crescendo(const StrategyInput& in, const std::vector<Note>& v, const std::vector<Note>& base) {
    if (!lifecycle(in, v, base) || !sameTiming(v, base)) return false;
    for (const auto& n : v) {
        int p = barIndex(in, n.start) / 2;
        Tick ps = barStart(in, 2 * p), pe = barStart(in, std::min(2 * p + 2, in.bars));
        if (n.velocity != 56 + static_cast<int>(std::lround(48.0 * static_cast<double>(n.start - ps) / static_cast<double>(pe - ps)))) return false;
    }
    return true;
}

bool accents(const StrategyInput& in, const std::vector<Note>& v, const std::vector<Note>& base) {
    if (!lifecycle(in, v, base) || !sameTiming(v, base)) return false;
    for (std::size_t i = 0; i < v.size(); ++i) {
        bool peak = i > 0 && i + 1 < v.size() && v[i].pitch > v[i - 1].pitch && v[i].pitch > v[i + 1].pitch;
        if (v[i].velocity != 60 + 12 * weight(in, v[i].start) + (peak ? 12 : 0)) return false;
    }
    return true;
}

// Legato timing: every note ends at the next onset, the last at the span end.
bool legatoEnds(const StrategyInput& in, const std::vector<Note>& v) {
    for (std::size_t i = 0; i < v.size(); ++i)
        if (v[i].end() != (i + 1 < v.size() ? v[i + 1].start : barStart(in, in.bars))) return false;
    return true;
}
Tick mapped(const StrategyInput& in, Tick t, double (*w)(double, double), double r) {
    int b = barIndex(in, t);
    Tick bs = barStart(in, b), L = barStart(in, b + 1) - bs;
    return bs + static_cast<Tick>(std::lround(static_cast<double>(L) * w(static_cast<double>(t - bs) / static_cast<double>(L), r)));
}
double ritR(double x, double) { return rit(x); }

bool ritardando(const StrategyInput& in, const std::vector<Note>& v, const std::vector<Note>& base) {
    if (!lifecycle(in, v, base) || !legatoEnds(in, v)) return false;
    for (std::size_t i = 0; i < v.size(); ++i) {
        int b = barIndex(in, base[i].start);
        bool cadence = b % 4 == 3 || b == in.bars - 1;
        if (v[i].start != (cadence ? mapped(in, base[i].start, ritR, 0) : base[i].start) || v[i].velocity != 80) return false;
    }
    return true;
}

bool rubato(const StrategyInput& in, const std::vector<Note>& v, const std::vector<Note>& base) {
    if (!lifecycle(in, v, base) || !legatoEnds(in, v)) return false;
    std::map<int, std::vector<std::size_t>> perBar;
    for (std::size_t i = 0; i < base.size(); ++i) perBar[barIndex(in, base[i].start)].push_back(i);
    for (const auto& [b, idx] : perBar) {
        bool any = false;
        for (double r : {0.1, 0.2, 0.3}) {
            bool ok = true;
            for (auto i : idx) ok = ok && v[i].start == mapped(in, base[i].start, rub, r) && v[i].velocity == 80;
            any = any || ok;
        }
        if (!any) return false;
    }
    return true;
}

bool articulation(const StrategyInput& in, const std::vector<Note>& v, const std::vector<Note>& base) {
    if (!lifecycle(in, v, base)) return false;
    for (std::size_t i = 0; i < v.size(); ++i) {
        if (v[i].start != base[i].start || v[i].velocity != 80) return false;
        Tick slot = (i + 1 < base.size() ? base[i + 1].start : barStart(in, in.bars)) - base[i].start;
        bool legato = (in.bars - 1 - barIndex(in, v[i].start)) % 2 == 0;
        if (legato ? (v[i].duration != slot || v[i].articulation != Articulation::Legato)
                   : (v[i].duration != slot / 2 || v[i].articulation != Articulation::Staccato)) return false;
    }
    return true;
}

bool ensemble(const StrategyInput& in, const std::vector<Note>& raw, const std::vector<Note>& base) {
    if (!generic(in, raw).empty()) return false;
    std::vector<Note> mel, acc;
    for (const auto& n : byStart(raw)) {
        if (n.velocity == 80) mel.push_back(n);
        else if (n.velocity == 64) acc.push_back(n);
        else return false;
    }
    if (!lifecycle(in, mel, base) || !legatoEnds(in, mel) || !legatoEnds(in, acc)) return false;
    // beats and their deviations read from the accompaniment
    std::map<Tick, Tick> dev;
    std::size_t k = 0;
    int lowest = scaleIn(in).front();
    for (int b = 0; b < in.bars; ++b) {
        Tick beat = beatOf(in, b), d = beat / 16;
        for (Tick T = barStart(in, b); T < barStart(in, b + 1); T += beat, ++k) {
            if (k >= acc.size()) return false;
            Tick delta = acc[k].start - T;
            if (T == barStart(in, b) ? delta != 0 : (delta != d && delta != -d)) return false;
            dev[T] = delta;
            int sounding = -1;
            for (const auto& n : base) if (n.start <= T && T < n.end()) sounding = n.pitch;
            int want = sounding - 12 >= in.low ? sounding - 12 : lowest;
            if (acc[k].pitch != want) return false;
        }
    }
    if (k != acc.size()) return false;
    for (std::size_t i = 0; i < mel.size(); ++i) {
        auto it = dev.find(base[i].start);
        if (mel[i].start != base[i].start + (it == dev.end() ? 0 : it->second)) return false;
    }
    return true;
}

bool holdsProperty(const std::string& id, const StrategyInput& in, const std::vector<Note>& raw, const std::vector<Note>& base) {
    if (!generic(in, raw).empty() || base.empty()) return false;
    auto v = byStart(raw);
    if (id == "ex_phrase_crescendo") return crescendo(in, v, base);
    if (id == "ex_cadence_ritardando") return ritardando(in, v, base);
    if (id == "ex_articulation_contrast") return articulation(in, v, base);
    if (id == "ex_accent_shaping") return accents(in, v, base);
    if (id == "ex_rubato_compensation") return rubato(in, v, base);
    if (id == "ex_ensemble_timing") return ensemble(in, v, base);
    return false;
}
// The base line the strategy `streamId` drew from its registry substream.
std::vector<Note> baseFor(const std::string& streamId, const StrategyInput& in, std::uint64_t seed) {
    RandomStream sub = RandomStream(seed).substream(streamId);
    auto b = ex::baseLine(in, sub);
    return b.ok() ? b.value() : std::vector<Note>{};
}

StrategyInput mkInput(Context c, int low = 60, int high = 91, int bars = 8) {
    StrategyInput in; in.ctx = std::move(c); in.role = TrackRole::Lead; in.startBar = 0; in.bars = bars; in.low = low; in.high = high;
    return in;
}
std::vector<NamedInput> validInputs() {
    return {{"fixture_dminor_4_4", mkInput(catalogFixtureContext())},
            {"emajor_3_4", mkInput(makeContext(4, "major", 3, 4, {"I", "vi", "IV", "V"}), 60, 88)},
            {"dminor_6_8", mkInput(makeContext(2, "minor", 6, 8, {"i", "iv", "VII", "III"}), 55, 84)},
            {"narrow_60_72", mkInput(catalogFixtureContext(), 60, 72)},
            {"gmajor_no_harmony", mkInput(makeContext(7, "major", 4, 4, {}), 55, 84)}};
}
std::string err(const std::string& id, const StrategyInput& in) {
    auto r = GeneratorRegistry::builtin().run(id, in, RandomStream(5));
    return r.ok() ? std::string("ok") : r.error().code;
}

}  // namespace

class TestExpressionGeneration : public QObject {
    Q_OBJECT
private slots:
    void mapsAndWeights();
    void baseLineShape();
    void registryContracts();
    void propertiesHoldAcrossSeedsAndContexts();
    void propertyMatrixSeparatesStrategies();
    void typedErrors();
    void contextChordsAreOnlyRead();
    void baselineFingerprintsUnchanged();
};

void TestExpressionGeneration::mapsAndWeights() {
    QCOMPARE(ex::ritardandoMap(0.0), 0.0);
    QCOMPARE(ex::ritardandoMap(0.5), 0.375);
    QCOMPARE(ex::ritardandoMap(1.0), 1.0);
    for (double r : {0.1, 0.2, 0.3}) {
        QCOMPARE(ex::rubatoMap(0.0, r), 0.0);
        QVERIFY(std::abs(ex::rubatoMap(0.5, r) - (1 + r) / 2) < 1e-15);
        QVERIFY(std::abs(ex::rubatoMap(1.0, r) - 1.0) < 1e-15);
    }
    for (int i = 0; i <= 100; ++i) {
        double x = i / 100.0;
        QVERIFY(std::abs(ex::ritardandoMap(x) - rit(x)) < 1e-15);
        for (double r : {0.1, 0.2, 0.3}) QVERIFY(std::abs(ex::rubatoMap(x, r) - rub(x, r)) < 1e-15);
    }
    // Convergence T016: shape claims on equal half-beat slots of each context bar (rounded as the strategies round).
    for (const auto& ni : validInputs()) {
        Tick L = barStart(ni.in, 1) - barStart(ni.in, 0), h = beatOf(ni.in, 0) / 2;
        int N = static_cast<int>(L / h);
        auto at = [&](double w) { return static_cast<Tick>(std::lround(static_cast<double>(L) * w)); };
        Tick prevGap = 0;
        for (int k = 1; k <= N; ++k) {
            Tick gap = at(ex::ritardandoMap(static_cast<double>(k) / N)) - at(ex::ritardandoMap(static_cast<double>(k - 1) / N));
            QVERIFY2(gap >= prevGap, ni.name.c_str());  // ritardando: gaps never shrink through the bar
            prevGap = gap;
        }
        QCOMPARE(at(ex::ritardandoMap(1.0)), L);
        for (double r : {0.1, 0.2, 0.3}) {
            QCOMPARE(at(ex::rubatoMap(1.0, r)), L);  // compensation: the bar line is kept
            for (int k = 1; k <= N / 2; ++k) {
                Tick first = at(ex::rubatoMap(static_cast<double>(k) / N, r)) - at(ex::rubatoMap(static_cast<double>(k - 1) / N, r));
                Tick second = at(ex::rubatoMap(static_cast<double>(k + N / 2) / N, r)) - at(ex::rubatoMap(static_cast<double>(k - 1 + N / 2) / N, r));
                QVERIFY2(first > h && second < h && first > second, ni.name.c_str());
            }
        }
    }
    auto c44 = catalogFixtureContext();
    QCOMPARE(ex::metricWeight(c44, 0), 3);
    QCOMPARE(ex::metricWeight(c44, 480), 1);
    QCOMPARE(ex::metricWeight(c44, 960), 2);
    QCOMPARE(ex::metricWeight(c44, 240), 0);
    QCOMPARE(ex::metricWeight(c44, 1920), 3);
    auto c34 = makeContext(4, "major", 3, 4, {"I"});
    QCOMPARE(ex::metricWeight(c34, 960), 1);
    QCOMPARE(ex::metricWeight(c34, 1440), 3);
    auto c68 = makeContext(2, "minor", 6, 8, {"i"});
    QCOMPARE(ex::metricWeight(c68, 720), 2);   // beat 4 of six eighths
    QCOMPARE(ex::metricWeight(c68, 240), 1);
    QCOMPARE(ex::metricWeight(c68, 120), 0);
}

void TestExpressionGeneration::baseLineShape() {
    for (const auto& ni : validInputs())
        for (std::uint64_t seed = 1; seed <= 5; ++seed) {
            RandomStream rng(seed);
            auto b = ex::baseLine(ni.in, rng);
            QVERIFY(b.ok());
            const auto& v = b.value();
            QVERIFY(generic(ni.in, v).empty());
            QVERIFY(legatoEnds(ni.in, v) && v.front().start == barStart(ni.in, 0));
            auto sp = scaleIn(ni.in);
            for (std::size_t i = 0; i < v.size(); ++i) {
                Tick h = beatOf(ni.in, barIndex(ni.in, v[i].start)) / 2;
                QVERIFY(v[i].velocity == 80 && (v[i].duration == h || v[i].duration == 2 * h));
                QCOMPARE(barIndex(ni.in, v[i].start), barIndex(ni.in, v[i].end() - 1));  // never crosses a bar line
                if (i > 0) {
                    auto r0 = std::find(sp.begin(), sp.end(), v[i - 1].pitch) - sp.begin();
                    auto r1 = std::find(sp.begin(), sp.end(), v[i].pitch) - sp.begin();
                    QVERIFY(std::abs(r1 - r0) <= 2);
                }
            }
        }
}

void TestExpressionGeneration::registryContracts() {
    for (const auto& id : kIds) {
        auto info = GeneratorRegistry::builtin().info(id);
        QVERIFY2(info.ok(), id.c_str());
        QCOMPARE(info.value().category, std::string("expression"));
        QCOMPARE(info.value().version, 1);
        QVERIFY(info.value().roles.front() == TrackRole::Lead);
        QVERIFY(info.value().params.empty());
        QVERIFY(info.value().provenance.find("original implementation") != std::string::npos);
    }
}

void TestExpressionGeneration::propertiesHoldAcrossSeedsAndContexts() {
    for (const auto& ni : validInputs())
        for (const auto& id : kIds) {
            std::set<std::string> fps;
            for (std::uint64_t seed = 1; seed <= 5; ++seed) {
                auto v = run(id, ni.in, seed);
                auto g = generic(ni.in, v);
                QVERIFY2(g.empty(), (id + " @ " + ni.name + " seed " + std::to_string(seed) + ": " + g).c_str());
                QVERIFY2(holdsProperty(id, ni.in, v, baseFor(id, ni.in, seed)), (id + " property fails @ " + ni.name + " seed " + std::to_string(seed)).c_str());
                QCOMPARE(run(id, ni.in, seed), v);
                fps.insert(catalogFingerprint(v));
            }
            QVERIFY2(fps.size() >= 2, (id + " @ " + ni.name + " seed variety").c_str());
        }
}

void TestExpressionGeneration::propertyMatrixSeparatesStrategies() {
    std::vector<std::string> others = kIds;
    others.insert(others.end(), kExisting.begin(), kExisting.end());
    for (const auto& id : kIds)
        for (const auto& o : others) {
            if (o == id) continue;
            int holds = 0, total = 0;
            for (const auto& ni : validInputs())
                for (std::uint64_t seed = 1; seed <= 5; ++seed, ++total)
                    holds += holdsProperty(id, ni.in, run(o, ni.in, seed), baseFor(o, ni.in, seed)) ? 1 : 0;
            QVERIFY2(holds < total, (id + " property also holds for " + o).c_str());
        }
}

void TestExpressionGeneration::typedErrors() {
    for (const auto& id : kIds) {
        QCOMPARE(err(id, mkInput(catalogFixtureContext(), 60, 71)), std::string("expr.infeasible"));               // span 11
        QCOMPARE(err(id, mkInput(makeContext(2, "minor", 1, 4, {"i"}), 60, 84)), std::string("expr.infeasible"));  // 1 beat per bar
        QCOMPARE(err(id, mkInput(catalogFixtureContext(), 60, 91, 1025)), std::string("expr.budget"));             // 8200 steps
        QCOMPARE(err(id, mkInput(catalogFixtureContext(), 60, 72, 1)), std::string("ok"));                         // one bar
    }
    RandomStream rng(1);
    auto u = ex::expressionStrategy("ex_unknown", validInputs().front().in, rng);
    QVERIFY(!u.ok() && u.error().code == "expr.unknown_strategy");
}

void TestExpressionGeneration::contextChordsAreOnlyRead() {
    auto in = validInputs().front().in;
    for (auto& c : in.ctx.chords) c.locked = true;
    auto before = in.ctx.chords;
    for (const auto& id : kIds) {
        RandomStream rng(3);
        QVERIFY(ex::expressionStrategy(id, in, rng).ok());
        QCOMPARE(in.ctx.chords, before);
    }
}

void TestExpressionGeneration::baselineFingerprintsUnchanged() { verifyBaselineFingerprints(); }

MG_QTEST_GUILESS_MAIN(test_expression_generation, TestExpressionGeneration)
#include "test_expression_generation.moc"
