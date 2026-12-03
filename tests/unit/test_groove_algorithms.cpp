// MG-232 acceptance: six groove algorithms. Amount 0 must be the identity, every original note must move by at most
// floor(amount x pulse / 3) ticks, and each approach has a signature property read from the notes alone (offsets
// from the pulse grid, register halves, velocity bands) that fails for the other approaches and for the existing
// swung riff and breakbeat drums. Written before the implementation (red phase).
#include "mg_test_main.h"
#include <QtTest>

#include <algorithm>
#include <cmath>
#include <functional>
#include <map>
#include <set>
#include <tuple>

#include "midigenesis/generators/groove_algorithms.h"
#include "strategy_test_support.h"

using namespace mg;
using namespace mg::gen;
using namespace mgtest;
namespace ga = mg::gen::groovealg;

namespace {

const std::vector<std::string> kIds = {"gv_accent_redistribution", "gv_correlated_timing", "gv_laid_back_bass",
                                       "gv_push_pull", "gv_swing_curve", "gv_ghost_variation"};
const std::vector<std::string> kExisting = {"groove_swing_riff", "drums_breakbeat"};

int midOf(const StrategyInput& in) { return (in.low + in.high) / 2; }
Tick t0Of(const StrategyInput& in) { return in.ctx.barTick(in.startBar); }
Tick t1Of(const StrategyInput& in) { return in.ctx.barTick(in.startBar + in.bars); }
Tick beatOf(const StrategyInput& in) { return in.ctx.timeMap.ticksPerBeat(in.startBar); }
Tick pulseOf(const StrategyInput& in) { return beatOf(in) / 2; }
Tick bound(const StrategyInput& in, double amount) { return static_cast<Tick>(std::floor(amount * static_cast<double>(pulseOf(in)) / 3.0)); }
int barIndex(const StrategyInput& in, Tick t) { return in.ctx.timeMap.tickToBar(t).bar - in.startBar; }

// Notes-only reading: nearest pulse-grid point from the span start (ties to the earlier point).
struct Ev { Tick start; Tick dur; int pitch; int vel; int layer; Tick grid; Tick off; };
std::vector<Ev> readNotes(const StrategyInput& in, std::vector<Note> notes) {
    std::stable_sort(notes.begin(), notes.end(), [](const Note& a, const Note& b) { return std::tie(a.start, a.pitch) < std::tie(b.start, b.pitch); });
    std::vector<Ev> v;
    Tick p = pulseOf(in), t0 = t0Of(in);
    for (const auto& n : notes) {
        Tick rel = n.start - t0, q = rel >= 0 ? rel / p : -((-rel + p - 1) / p), r = rel - q * p;
        Tick grid = t0 + (2 * r <= p ? q : q + 1) * p;
        v.push_back({n.start, n.duration, n.pitch, n.velocity, n.pitch < midOf(in) ? 0 : 1, grid, n.start - grid});
    }
    return v;
}
using Key = std::tuple<Tick, Tick, int, int>;
std::multiset<Key> keys(const std::vector<Note>& v) { std::multiset<Key> s; for (const auto& n : v) s.insert({n.start, n.duration, n.pitch, n.velocity}); return s; }

using Prop = std::function<bool(const StrategyInput&, const std::vector<Ev>&)>;
std::map<std::string, Prop> properties() {
    std::map<std::string, Prop> m;
    m["gv_accent_redistribution"] = [](const StrategyInput& in, const std::vector<Ev>& v) {
        if (v.empty()) return false;
        for (const auto& e : v) if (e.off != 0) return false;
        Tick p = pulseOf(in);
        for (int b = 0; b < in.bars; ++b) {
            const Ev* top = nullptr; int second = -1, down = -1;
            for (const auto& e : v) {
                if (e.layer != 1 || barIndex(in, e.start) != b) continue;
                if (e.start == in.ctx.barTick(in.startBar + b)) down = e.vel;
                if (!top || e.vel > top->vel) { if (top) second = std::max(second, top->vel); top = &e; }
                else second = std::max(second, e.vel);
            }
            if (!top || top->vel <= second || top->vel <= down) return false;
            if (((top->grid - t0Of(in)) / p) % 2 == 0) return false;  // loudest is an off-beat pulse
        }
        return true;
    };
    m["gv_correlated_timing"] = [](const StrategyInput& in, const std::vector<Ev>& v) {
        std::map<Tick, std::set<Tick>> byGrid;
        for (const auto& e : v) byGrid[e.grid].insert(e.off);
        if (byGrid.size() < 8) return false;
        std::vector<double> x;
        int nonZero = 0;
        Tick B = bound(in, 0.6);
        for (const auto& [g, offs] : byGrid) {
            if (offs.size() != 1) return false;  // simultaneous notes share the offset
            Tick o = *offs.begin();
            if (std::abs(o) > B) return false;
            nonZero += o != 0 ? 1 : 0;
            x.push_back(static_cast<double>(o));
        }
        if (2 * nonZero < static_cast<int>(x.size())) return false;
        double mean = 0; for (double a : x) mean += a; mean /= static_cast<double>(x.size());
        double num = 0, den = 0;
        for (std::size_t i = 0; i < x.size(); ++i) { den += (x[i] - mean) * (x[i] - mean); if (i + 1 < x.size()) num += (x[i] - mean) * (x[i + 1] - mean); }
        return den > 0 && num / den >= 0.4;
    };
    m["gv_laid_back_bass"] = [](const StrategyInput&, const std::vector<Ev>& v) {
        std::set<Tick> low;
        int lows = 0, highs = 0;
        for (const auto& e : v) {
            if (e.layer == 1) { if (e.off != 0) return false; ++highs; }
            else { low.insert(e.off); ++lows; }
        }
        return lows > 0 && highs > 0 && low.size() == 1 && *low.begin() > 0;
    };
    m["gv_push_pull"] = [](const StrategyInput& in, const std::vector<Ev>& v) {
        int prevSign = 0;
        for (int b = 0; b < in.bars; ++b) {
            std::set<Tick> up, lo;
            for (const auto& e : v) {
                if (barIndex(in, e.grid) != b || e.grid == t0Of(in)) continue;
                (e.layer == 1 ? up : lo).insert(e.off);
            }
            if (up.size() != 1 || lo.size() != 1) return false;
            Tick u = *up.begin(), l = *lo.begin();
            if (u == 0 || l == 0 || (u > 0) == (l > 0)) return false;
            int s = u > 0 ? 1 : -1;
            if (s == prevSign) return false;
            prevSign = s;
        }
        return true;
    };
    m["gv_swing_curve"] = [](const StrategyInput& in, const std::vector<Ev>& v) {
        Tick p = pulseOf(in);
        std::vector<std::set<Tick>> delays(static_cast<std::size_t>(in.bars));
        for (const auto& e : v) {
            bool odd = ((e.grid - t0Of(in)) / p) % 2 != 0;
            if (!odd) { if (e.off != 0) return false; continue; }
            delays[static_cast<std::size_t>(barIndex(in, e.grid))].insert(e.off);
        }
        Tick prev = -1;
        for (const auto& d : delays) {
            if (d.size() != 1) return false;
            Tick x = *d.begin();
            if (x < prev || x < 0) return false;
            prev = x;
        }
        return *delays.front().begin() == 0 && *delays.back().begin() > 0;
    };
    m["gv_ghost_variation"] = [](const StrategyInput& in, const std::vector<Ev>& v) {
        Tick p = pulseOf(in), beat = beatOf(in), t0 = t0Of(in);
        std::vector<std::set<Tick>> perBar(static_cast<std::size_t>(in.bars));
        int ghosts = 0;
        for (const auto& e : v) {
            if (e.vel > 40) { if (e.off != 0) return false; continue; }
            if ((e.start + p / 2 - t0) % beat != 0 || e.start + p / 2 <= t0 || e.dur > p / 2 || e.layer != 1) return false;
            perBar[static_cast<std::size_t>(barIndex(in, e.start))].insert(e.start - in.ctx.barTick(in.startBar + barIndex(in, e.start)));
            ++ghosts;
        }
        std::set<std::set<Tick>> distinct(perBar.begin(), perBar.end());
        return ghosts > 0 && distinct.size() >= 2;
    };
    return m;
}

StrategyInput mkInput(Context c, int low, int high, int bars = 8) {
    StrategyInput in; in.ctx = std::move(c); in.role = TrackRole::Lead; in.startBar = 0; in.bars = bars; in.low = low; in.high = high;
    return in;
}
std::vector<NamedInput> validInputs() {
    return {{"fixture_dminor_4_4", mkInput(catalogFixtureContext(), 60, 91)},
            {"emajor_3_4", mkInput(makeContext(4, "major", 3, 4, {"I", "vi", "IV", "V"}), 60, 88)},
            {"dminor_6_8", mkInput(makeContext(2, "minor", 6, 8, {"i", "iv", "VII", "III"}), 60, 88)},
            {"gmajor_no_harmony", mkInput(makeContext(7, "major", 4, 4, {}), 55, 84)}};
}
std::vector<Note> sorted(std::vector<Note> v) {
    std::stable_sort(v.begin(), v.end(), [](const Note& a, const Note& b) { return std::tie(a.start, a.pitch) < std::tie(b.start, b.pitch); });
    return v;
}
std::string err(const std::string& id, const StrategyInput& in, std::map<std::string, double> params = {}) {
    StrategyInput x = in;
    x.params = std::move(params);
    auto r = GeneratorRegistry::builtin().run(id, x, RandomStream(5));
    return r.ok() ? std::string("ok") : r.error().code;
}

}  // namespace

class TestGrooveAlgorithms : public QObject {
    Q_OBJECT
private slots:
    void registryContracts();
    void referencePatternShape();
    void zeroAmountIsIdentity();
    void timingIsBounded();
    void signaturesHoldAcrossSeedsAndContexts();
    void signatureMatrixSeparatesApproaches();
    void typedErrors();
    void contextChordsAreOnlyRead();
    void offGridInputIsLeftInPlaceBySwing();
    void baselineFingerprintsUnchanged() { verifyBaselineFingerprints(); }
};

void TestGrooveAlgorithms::registryContracts() {
    for (const auto& id : kIds) {
        auto info = GeneratorRegistry::builtin().info(id);
        QVERIFY2(info.ok(), id.c_str());
        QCOMPARE(info.value().category, std::string("groove"));
        QCOMPARE(info.value().version, 1);
        QVERIFY(info.value().provenance.find("original") != std::string::npos);
        QCOMPARE(info.value().params.size(), std::size_t(1));
        QCOMPARE(info.value().params[0].name, std::string("amount"));
        QCOMPARE(info.value().params[0].min, 0.0);
        QCOMPARE(info.value().params[0].max, 1.0);
        QCOMPARE(info.value().params[0].def, 0.6);
    }
}

void TestGrooveAlgorithms::referencePatternShape() {
    for (const auto& ni : validInputs()) {
        const auto& in = ni.in;
        auto ref = ga::grooveReference(in);
        Tick beat = beatOf(in), p = pulseOf(in), t0 = t0Of(in), t1 = t1Of(in);
        int lows = 0, highs = 0;
        for (const auto& n : ref) {
            QVERIFY(inScale(in, n.pitch));
            if (n.pitch < midOf(in)) {
                ++lows;
                QVERIFY(n.pitch >= midOf(in) - 12 && (n.start - t0) % beat == 0 && n.duration == beat / 2 && n.velocity == 96);
            } else {
                ++highs;
                QVERIFY(n.pitch <= midOf(in) + 11 && (n.start - t0) % p == 0 && n.duration == p / 3);
                bool down = n.start == in.ctx.barTick(in.startBar + barIndex(in, n.start)), onBeat = (n.start - t0) % beat == 0;
                QCOMPARE(n.velocity, down ? 100 : onBeat ? 88 : 72);
            }
        }
        QCOMPARE(static_cast<Tick>(lows) * beat, t1 - t0);
        QCOMPARE(static_cast<Tick>(highs) * p, t1 - t0);
    }
}

void TestGrooveAlgorithms::zeroAmountIsIdentity() {
    for (const auto& ni : validInputs()) {
        auto ref = ga::grooveReference(ni.in);
        for (const auto& id : kIds) {
            RandomStream rng = RandomStream(4).substream(id);
            auto out = ga::applyGrooveAlgorithm(id, ref, ni.in, 0.0, rng);
            QVERIFY2(out.ok(), id.c_str());
            QVERIFY2(out.value() == ref, (id + " not identity @ " + ni.name).c_str());
            QVERIFY2(run(id, ni.in, 4, {{"amount", 0.0}}) == sorted(ref), (id + " strategy not identity @ " + ni.name).c_str());
        }
    }
}

void TestGrooveAlgorithms::timingIsBounded() {
    for (const auto& ni : validInputs()) {
        const auto& in = ni.in;
        auto ref = ga::grooveReference(in);
        for (const auto& id : kIds)
            for (double amount : {0.25, 0.6, 1.0})
                for (std::uint64_t seed = 1; seed <= 5; ++seed) {
                    std::string tag = id + " @ " + ni.name + " amount " + std::to_string(amount) + " seed " + std::to_string(seed);
                    RandomStream rng = RandomStream(seed).substream(id);
                    auto out = ga::applyGrooveAlgorithm(id, ref, in, amount, rng);
                    QVERIFY2(out.ok(), tag.c_str());
                    const auto& o = out.value();
                    QVERIFY2(o.size() >= ref.size(), tag.c_str());
                    if (id != "gv_ghost_variation") QVERIFY2(o.size() == ref.size(), tag.c_str());
                    Tick B = bound(in, amount);
                    QCOMPARE(ga::timingBound(in, amount), B);
                    for (std::size_t i = 0; i < o.size(); ++i) {
                        QVERIFY2(o[i].start >= t0Of(in) && o[i].end() <= t1Of(in), tag.c_str());
                        QVERIFY2(o[i].velocity >= 1 && o[i].velocity <= 127, tag.c_str());
                        if (i >= ref.size()) { QVERIFY2(o[i].velocity <= ga::kGhostMaxVelocity, tag.c_str()); continue; }
                        QCOMPARE(o[i].pitch, ref[i].pitch);
                        QCOMPARE(o[i].duration, ref[i].duration);
                        QVERIFY2(std::abs(o[i].start - ref[i].start) <= B, (tag + ": moved too far").c_str());
                    }
                    for (int layer : {0, 1}) {  // no overlap within a layer
                        std::vector<Note> l;
                        for (const auto& n : o) if ((n.pitch < midOf(in) ? 0 : 1) == layer) l.push_back(n);
                        l = sorted(l);
                        for (std::size_t i = 1; i < l.size(); ++i) QVERIFY2(l[i].start >= l[i - 1].end(), (tag + ": overlap").c_str());
                    }
                    QVERIFY2(keys(run(id, in, seed, {{"amount", amount}})) == keys(o), (tag + ": strategy differs from the transform").c_str());
                }
    }
}

void TestGrooveAlgorithms::signaturesHoldAcrossSeedsAndContexts() {
    auto props = properties();
    for (const auto& ni : validInputs())
        for (const auto& id : kIds) {
            std::set<std::string> fps;
            for (std::uint64_t seed = 1; seed <= 5; ++seed) {
                auto notes = run(id, ni.in, seed);
                QVERIFY2(!notes.empty(), id.c_str());
                QVERIFY2(props.at(id)(ni.in, readNotes(ni.in, notes)), (id + " signature fails @ " + ni.name + " seed " + std::to_string(seed)).c_str());
                QCOMPARE(run(id, ni.in, seed), notes);
                fps.insert(catalogFingerprint(notes));
            }
            if (id != "gv_laid_back_bass" && id != "gv_push_pull" && id != "gv_swing_curve")  // deterministic approaches
                QVERIFY2(fps.size() >= 2, (id + " @ " + ni.name + " seed variety").c_str());
        }
}

void TestGrooveAlgorithms::signatureMatrixSeparatesApproaches() {
    auto props = properties();
    std::vector<std::string> others = kIds;
    others.insert(others.end(), kExisting.begin(), kExisting.end());
    for (const auto& id : kIds)
        for (const auto& o : others) {
            if (o == id) continue;
            int holds = 0, total = 0;
            for (const auto& ni : validInputs())
                for (std::uint64_t seed = 1; seed <= 5; ++seed, ++total) holds += props.at(id)(ni.in, readNotes(ni.in, run(o, ni.in, seed))) ? 1 : 0;
            QVERIFY2(holds < total, (id + " signature also holds for " + o).c_str());
        }
}

void TestGrooveAlgorithms::typedErrors() {
    auto in = validInputs().front().in;
    for (const auto& id : kIds) {
        QCOMPARE(err(id, mkInput(catalogFixtureContext(), 60, 91, 1)), std::string("groove.infeasible"));
        QCOMPARE(err(id, mkInput(catalogFixtureContext(), 60, 80)), std::string("groove.infeasible"));
        QCOMPARE(err(id, mkInput(catalogFixtureContext(), 60, 91, 2)), std::string("ok"));
        QVERIFY(err(id, in, {{"amount", 2.0}}) != "ok");
        RandomStream rng(1);
        auto bad = ga::applyGrooveAlgorithm(id, ga::grooveReference(in), in, 1.5, rng);
        QVERIFY(!bad.ok() && bad.error().code == "groove.invalid_amount");
    }
    RandomStream rng(1);
    auto u = ga::applyGrooveAlgorithm("gv_unknown", ga::grooveReference(in), in, 0.5, rng);
    QVERIFY(!u.ok() && u.error().code == "groove.unknown_strategy");
}

void TestGrooveAlgorithms::contextChordsAreOnlyRead() {
    auto in = validInputs().front().in;
    for (auto& c : in.ctx.chords) c.locked = true;
    auto before = in.ctx.chords;
    for (const auto& id : kIds) {
        RandomStream rng(3);
        QVERIFY(ga::applyGrooveAlgorithm(id, ga::grooveReference(in), in, 0.6, rng).ok());
        QCOMPARE(in.ctx.chords, before);
    }
}

void TestGrooveAlgorithms::offGridInputIsLeftInPlaceBySwing() {
    auto in = validInputs().front().in;
    Tick p = pulseOf(in), t0 = t0Of(in);
    std::vector<Note> notes = {{0, t0 + p / 5, p / 4, 62, 80}, {0, t0 + 3 * p + 7, p / 4, 81, 80}, {0, t0 + 9 * p, p / 4, 81, 80}};
    RandomStream rng(2);
    auto out = ga::applyGrooveAlgorithm("gv_swing_curve", notes, in, 1.0, rng);
    QVERIFY(out.ok());
    QCOMPARE(out.value()[0].start, notes[0].start);  // off the grid: unchanged
    QCOMPARE(out.value()[1].start, notes[1].start);
    QVERIFY(out.value()[2].start >= notes[2].start && out.value()[2].start - notes[2].start <= bound(in, 1.0));  // odd pulse in bar 1
}

MG_QTEST_GUILESS_MAIN(test_groove_algorithms, TestGrooveAlgorithms)
#include "test_groove_algorithms.moc"
