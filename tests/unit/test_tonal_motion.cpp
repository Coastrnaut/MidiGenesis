// MG-228 acceptance: six tonal-motion strategies with explicit key segments and cadence boundaries. The plan is
// read through the public API and validated with an independent key model; the rendered notes are decoded and
// must sound exactly the planned chords; each strategy's rule is checked and must fail for the other five.
// Written before the implementation (red phase).
#include "mg_test_main.h"
#include <QElapsedTimer>
#include <QtTest>

#include <algorithm>
#include <map>
#include <set>

#include "midigenesis/generators/tonal_motion.h"
#include "strategy_test_support.h"

using namespace mg;
using namespace mg::gen;
using namespace mgtest;
namespace tmo = mg::gen::tonal;

namespace {

const std::vector<std::string> kIds = {"tm_pivot_modulation", "tm_common_tone_modulation", "tm_direct_modulation",
                                       "tm_sequential_modulation", "tm_tonicization", "tm_return_to_tonic"};

int pcOf(int p) { return ((p % 12) + 12) % 12; }
using PcSet = std::set<int>;
PcSet setOf(const std::vector<int>& v) { PcSet s; for (int p : v) s.insert(pcOf(p)); return s; }

// ---- independent key model ----
struct TKey { int tonic; bool minor; };
std::vector<int> scale(TKey k) {
    static const int ma[] = {0, 2, 4, 5, 7, 9, 11}, mi[] = {0, 2, 3, 5, 7, 8, 10};
    std::vector<int> v;
    for (int i = 0; i < 7; ++i) v.push_back(pcOf(k.tonic + (k.minor ? mi[i] : ma[i])));
    return v;
}
PcSet triadSet(TKey k, int d) { auto s = scale(k); return {s[static_cast<std::size_t>(d % 7)], s[static_cast<std::size_t>((d + 2) % 7)], s[static_cast<std::size_t>((d + 4) % 7)]}; }
PcSet tonicTriad(TKey k) { return triadSet(k, 0); }
PcSet domTriad(TKey k) { int d = k.tonic + 7; return {pcOf(d), pcOf(d + 4), pcOf(d + 7)}; }
PcSet dom7(int root) { return {pcOf(root), pcOf(root + 4), pcOf(root + 7), pcOf(root + 10)}; }
bool inScale(TKey k, const PcSet& s) { auto sc = scale(k); for (int p : s) if (std::find(sc.begin(), sc.end(), p) == sc.end()) return false; return true; }
int degreeOfTriad(TKey k, const PcSet& s) { for (int d = 0; d < 7; ++d) if (triadSet(k, d) == s) return d; return -1; }
TKey keyOf(const tmo::KeySegment& s) { return {pcOf(s.tonic), s.minor}; }
bool majorOrMinorTriad(const PcSet& s, int root) { return s.size() == 3 && s.count(pcOf(root + 7)) && (s.count(pcOf(root + 4)) != s.count(pcOf(root + 3))); }

struct Decoded { Tick start; PcSet pcs; int bass; std::vector<int> pitches; };
std::vector<Decoded> decode(const std::vector<Note>& notes) {
    std::set<Tick> on;
    for (const auto& n : notes) on.insert(n.start);
    std::vector<Decoded> out;
    for (Tick t : on) {
        Decoded d{t, {}, -1, {}};
        int low = 1000;
        for (const auto& n : notes) {
            if (n.start > t || n.end() <= t) continue;
            d.pcs.insert(pcOf(n.pitch));
            d.pitches.push_back(n.pitch);
            if (n.pitch < low) { low = n.pitch; d.bass = pcOf(n.pitch); }
        }
        out.push_back(d);
    }
    return out;
}

std::vector<const tmo::KeySegment*> keySegments(const tmo::TonalPlan& p) {
    std::vector<const tmo::KeySegment*> v;
    for (const auto& s : p.segments) if (s.kind == "key") v.push_back(&s);
    return v;
}
std::size_t barIndex(const StrategyInput& in, Tick t) { for (int k = 0; k <= in.bars; ++k) if (in.ctx.barTick(k) == t) return static_cast<std::size_t>(k); return 9999; }

// Generic plan validity (FR-001, FR-002, clarifications).
std::string planViolations(const StrategyInput& in, const tmo::TonalPlan& p) {
    if (static_cast<int>(p.chords.size()) != in.bars) return "one chord per bar";
    for (int k = 0; k < in.bars; ++k) {
        const auto& c = p.chords[static_cast<std::size_t>(k)];
        if (c.start != in.ctx.barTick(k) || c.end != in.ctx.barTick(k + 1)) return "chord timing";
        if (pcOf(c.root) != pcOf(c.bass) || setOf(c.pcs).count(pcOf(c.root)) == 0) return "root/bass";
    }
    auto ks = keySegments(p);
    if (ks.empty() || ks.front()->start != in.ctx.barTick(0) || ks.back()->end != in.ctx.barTick(in.bars)) return "coverage";
    for (std::size_t i = 1; i < ks.size(); ++i) if (ks[i]->start != ks[i - 1]->end) return "contiguity";
    if (p.cadences.size() != ks.size()) return "one cadence per key segment";
    std::size_t ci = 0;
    for (std::size_t si = 0; si < p.segments.size(); ++si) {
        const auto& s = p.segments[si];
        if (s.kind == "tonicization") {
            if (s.start < in.ctx.barTick(0) || s.end > in.ctx.barTick(in.bars)) return "tonicization bounds";
            continue;
        }
        if (s.kind != "key") return "segment kind";
        TKey k = keyOf(s);
        std::size_t a = barIndex(in, s.start), b = barIndex(in, s.end);
        if (b < a + 2) return "segment shorter than a cadence";
        const auto& cad = p.cadences[ci++];
        if (cad.segment != si || cad.at != in.ctx.barTick(static_cast<int>(b) - 1)) return "cadence boundary position";
        PcSet pen = setOf(p.chords[b - 2].pcs), fin = setOf(p.chords[b - 1].pcs);
        if (fin != tonicTriad(k) || !(pen == domTriad(k) || pen == dom7(k.tonic + 7))) return "authentic cadence";
        for (std::size_t c = a; c < b; ++c) {
            PcSet cs = setOf(p.chords[c].pcs);
            bool inTonicization = false;
            for (const auto& t : p.segments) if (t.kind == "tonicization" && p.chords[c].start >= t.start && p.chords[c].start < t.end && cs == dom7(pcOf(t.tonic + 7))) inTonicization = true;
            if (inTonicization || cs == domTriad(k) || cs == dom7(k.tonic + 7)) continue;
            if (!inScale(k, cs)) return "non-diatonic chord in segment";
        }
    }
    return {};
}

// Home opening (FR-003): I, IV/vi alternating filler, V7, I over the first key segment.
bool homeOpening(const StrategyInput& in, const tmo::TonalPlan& p, TKey home) {
    auto ks = keySegments(p);
    const auto& s = *ks.front();
    if (s.tonic != home.tonic || s.minor != home.minor) return false;
    std::size_t h = barIndex(in, s.end);
    if (setOf(p.chords[0].pcs) != tonicTriad(home)) return false;
    for (std::size_t k = 1; k + 2 < h; ++k) if (setOf(p.chords[k].pcs) != triadSet(home, (k % 2) ? 3 : 5)) return false;
    return setOf(p.chords[h - 2].pcs) == dom7(home.tonic + 7);
}

TKey homeOf(const StrategyInput& in) { return {pcOf(in.ctx.key.tonic), in.ctx.key.scale == "minor"}; }

using Rule = std::function<bool(const StrategyInput&, const tmo::TonalPlan&, const std::vector<Note>&)>;
std::map<std::string, Rule> rules() {
    std::map<std::string, Rule> m;
    m["tm_pivot_modulation"] = [](const StrategyInput& in, const tmo::TonalPlan& p, const std::vector<Note>&) {
        auto ks = keySegments(p);
        TKey home = homeOf(in);
        if (ks.size() != 2 || p.segments.size() != 2 || !homeOpening(in, p, home)) return false;
        TKey t = keyOf(*ks[1]);
        int d = degreeOfTriad(home, tonicTriad(t));
        if (d <= 0 || !majorOrMinorTriad(tonicTriad(t), t.tonic)) return false;  // closely related
        std::size_t h = barIndex(in, ks[1]->start);
        PcSet piv = setOf(p.chords[h].pcs);
        int dh = degreeOfTriad(home, piv), dt = degreeOfTriad(t, piv);
        return dh > 0 && dt > 0 && p.chords.size() == h + 4 && setOf(p.chords[h + 2].pcs) == dom7(t.tonic + 7);
    };
    m["tm_common_tone_modulation"] = [](const StrategyInput& in, const tmo::TonalPlan& p, const std::vector<Note>& n) {
        auto ks = keySegments(p);
        TKey home = homeOf(in);
        if (ks.size() != 2 || !homeOpening(in, p, home)) return false;
        TKey t = keyOf(*ks[1]);
        int off = pcOf(t.tonic - home.tonic);
        if (t.minor != home.minor || (off != 3 && off != 4 && off != 8 && off != 9)) return false;
        std::size_t h = barIndex(in, ks[1]->start);
        PcSet first = setOf(p.chords[h].pcs), last = setOf(p.chords[h - 1].pcs);
        if (first != tonicTriad(t) || inScale(home, first)) return false;
        auto d = decode(n);
        if (d.size() <= h) return false;
        for (int a : d[h - 1].pitches)
            if (first.count(pcOf(a)) && last.count(pcOf(a)) && std::find(d[h].pitches.begin(), d[h].pitches.end(), a) != d[h].pitches.end()) return true;
        return false;
    };
    m["tm_direct_modulation"] = [](const StrategyInput& in, const tmo::TonalPlan& p, const std::vector<Note>&) {
        auto ks = keySegments(p);
        TKey home = homeOf(in);
        if (ks.size() != 2 || !homeOpening(in, p, home)) return false;
        TKey t = keyOf(*ks[1]);
        int off = pcOf(t.tonic - home.tonic);
        if (t.minor != home.minor || (off != 1 && off != 2 && off != 10)) return false;
        std::size_t h = barIndex(in, ks[1]->start);
        PcSet first = setOf(p.chords[h].pcs), last = setOf(p.chords[h - 1].pcs);
        if (first != tonicTriad(t) || inScale(home, first)) return false;
        for (int x : first) if (last.count(x)) return false;
        return true;
    };
    m["tm_sequential_modulation"] = [](const StrategyInput& in, const tmo::TonalPlan& p, const std::vector<Note>&) {
        auto ks = keySegments(p);
        TKey home = homeOf(in);
        if (ks.size() != 3 || !homeOpening(in, p, home)) return false;
        int step = static_cast<int>(in.params.count("step") ? in.params.at("step") : 2);
        int d1 = pcOf(ks[1]->tonic - home.tonic), d2 = pcOf(ks[2]->tonic - ks[1]->tonic);
        if (d1 != d2 || (d1 != step && d1 != 12 - step) || ks[1]->minor != home.minor || ks[2]->minor != home.minor) return false;
        std::size_t a = barIndex(in, ks[1]->start), b = barIndex(in, ks[2]->start);
        if (b != a + 2 || p.chords.size() != b + 2) return false;
        for (std::size_t k = 0; k < 2; ++k) {
            PcSet moved;
            for (int x : setOf(p.chords[a + k].pcs)) moved.insert(pcOf(x + d1));
            if (moved != setOf(p.chords[b + k].pcs)) return false;
        }
        return true;
    };
    m["tm_tonicization"] = [](const StrategyInput& in, const tmo::TonalPlan& p, const std::vector<Note>&) {
        auto ks = keySegments(p);
        TKey home = homeOf(in);
        if (ks.size() != 1 || p.segments.size() != 2 || ks[0]->tonic != home.tonic) return false;
        const tmo::KeySegment* t = nullptr;
        for (const auto& s : p.segments) if (s.kind == "tonicization") t = &s;
        if (!t || t->start != in.ctx.barTick(1) || t->end != in.ctx.barTick(3)) return false;
        PcSet x = setOf(p.chords[2].pcs);
        int d = degreeOfTriad(home, x);
        return d > 0 && majorOrMinorTriad(x, p.chords[2].root) && setOf(p.chords[1].pcs) == dom7(p.chords[2].root + 7) && pcOf(t->tonic) == pcOf(p.chords[2].root);
    };
    m["tm_return_to_tonic"] = [](const StrategyInput& in, const tmo::TonalPlan& p, const std::vector<Note>&) {
        auto ks = keySegments(p);
        TKey home = homeOf(in);
        if (ks.size() != 3 || !homeOpening(in, p, home)) return false;
        if (ks[2]->tonic != home.tonic || ks[2]->minor != home.minor) return false;
        TKey away = keyOf(*ks[1]);
        TKey want = home.minor ? TKey{pcOf(home.tonic + 3), false} : TKey{pcOf(home.tonic + 7), false};
        if (away.tonic != want.tonic || away.minor) return false;
        std::size_t h = barIndex(in, ks[1]->start);
        PcSet piv = setOf(p.chords[h].pcs);
        return degreeOfTriad(home, piv) > 0 && degreeOfTriad(away, piv) > 0 && barIndex(in, ks[2]->start) == h + 3;
    };
    return m;
}

StrategyInput mkInput(Context c, int low, int high, int bars = 8) {
    StrategyInput in; in.ctx = std::move(c); in.role = TrackRole::Piano; in.startBar = 0; in.bars = bars; in.low = low; in.high = high;
    return in;
}
std::vector<NamedInput> validInputs() {
    return {{"fixture_dminor_4_4", mkInput(catalogFixtureContext(), 48, 84)},
            {"emajor_3_4", mkInput(makeContext(4, "major", 3, 4, {"I", "vi", "IV", "V"}), 50, 86)},
            {"dminor_6_8", mkInput(makeContext(2, "minor", 6, 8, {"i", "iv", "VII", "III"}), 45, 81)},
            {"gmajor_no_harmony_10_bars", mkInput(makeContext(7, "major", 4, 4, {}, 10), 48, 84, 10)}};
}
StrategyInput withDefaults(const std::string& id, StrategyInput in) {
    auto info = GeneratorRegistry::builtin().info(id).value();
    for (const auto& p : info.params) if (!in.params.count(p.name)) in.params[p.name] = p.def;
    return in;
}
tmo::TonalPlan planFor(const std::string& id, const StrategyInput& in, std::uint64_t seed) {
    RandomStream rng = RandomStream(seed).substream(id);
    auto r = tmo::tonalPlan(id, withDefaults(id, in), rng);
    if (!r) { qWarning("%s: %s", id.c_str(), r.error().message.c_str()); return {}; }
    return r.value();
}
std::string err(const std::string& id, const StrategyInput& in) {
    auto r = GeneratorRegistry::builtin().run(id, in, RandomStream(5));
    return r.ok() ? std::string("ok") : r.error().code;
}

}  // namespace

class TestTonalMotion : public QObject {
    Q_OBJECT
private slots:
    void registryContracts() {
        for (const auto& id : kIds) {
            auto info = GeneratorRegistry::builtin().info(id);
            QVERIFY2(info.ok(), id.c_str());
            QCOMPARE(info.value().category, std::string("tonal"));
            QCOMPARE(info.value().version, 1);
            QVERIFY(info.value().provenance.find("original") != std::string::npos);
            QVERIFY(info.value().roles.front() == TrackRole::Piano);
        }
    }

    void plansValidAndSounded() {
        auto rs = rules();
        for (const auto& ni : validInputs()) {
            for (const auto& id : kIds) {
                std::set<std::string> fps;
                for (std::uint64_t seed = 1; seed <= 5; ++seed) {
                    std::string tag = id + " @ " + ni.name + " seed " + std::to_string(seed);
                    auto notes = run(id, ni.in, seed);
                    QVERIFY2(!notes.empty(), tag.c_str());
                    auto plan = planFor(id, ni.in, seed);
                    auto bad = planViolations(ni.in, plan);
                    QVERIFY2(bad.empty(), (tag + ": " + bad).c_str());
                    QVERIFY2(rs.at(id)(withDefaults(id, ni.in), plan, notes), (tag + ": rule fails").c_str());
                    auto d = decode(notes);
                    QCOMPARE(d.size(), plan.chords.size());
                    for (std::size_t k = 0; k < d.size(); ++k) {
                        QVERIFY2(d[k].start == plan.chords[k].start && d[k].pcs == setOf(plan.chords[k].pcs), (tag + ": notes differ from plan").c_str());
                        QVERIFY2(d[k].bass == pcOf(plan.chords[k].bass), (tag + ": bass").c_str());
                    }
                    for (const auto& x : notes) QVERIFY2(x.pitch >= ni.in.low && x.pitch <= ni.in.high, tag.c_str());
                    QCOMPARE(run(id, ni.in, seed), notes);
                    fps.insert(catalogFingerprint(notes));
                }
                QVERIFY2(fps.size() >= 3, (id + " @ " + ni.name + " seed variety").c_str());
            }
        }
    }

    void stepParameterSteersSequence() {
        auto in = validInputs().front().in;
        for (int step : {1, 5}) {
            auto x = in; x.params["step"] = step;
            for (std::uint64_t seed = 1; seed <= 3; ++seed) {
                auto notes = run("tm_sequential_modulation", in, seed, {{"step", double(step)}});
                RandomStream rng = RandomStream(seed).substream("tm_sequential_modulation");
                auto plan = tmo::tonalPlan("tm_sequential_modulation", x, rng).value();
                QVERIFY(planViolations(in, plan).empty());
                QVERIFY2(rules().at("tm_sequential_modulation")(x, plan, notes), ("step " + std::to_string(step)).c_str());
            }
        }
    }

    void typedErrors() {
        for (const auto& id : kIds) {
            int minBars = id == "tm_tonicization" ? 6 : 8;
            QCOMPARE(err(id, mkInput(catalogFixtureContext(), 48, 84, minBars - 1)), std::string("tonal.infeasible"));
            QCOMPARE(err(id, mkInput(catalogFixtureContext(), 48, 84, minBars)), std::string("ok"));
            QCOMPARE(err(id, mkInput(catalogFixtureContext(), 60, 70)), std::string("tonal.infeasible"));
            QCOMPARE(err(id, mkInput(makeContext(2, "dorian", 4, 4, {}), 48, 84)), std::string("tonal.unsupported_key"));
        }
        RandomStream rng(1);
        auto u = tmo::tonalPlan("tm_unknown", validInputs().front().in, rng);
        QVERIFY(!u.ok() && u.error().code == "tonal.unknown_strategy");
    }

    void contextChordsAreOnlyRead() {
        auto in = validInputs().front().in;
        for (auto& c : in.ctx.chords) c.locked = true;
        auto before = in.ctx.chords;
        for (const auto& id : kIds) {
            QVERIFY(!run(id, in, 3).empty());
            RandomStream rng(3);
            auto s = withDefaults(id, in);
            QVERIFY(tmo::tonalPlan(id, s, rng).ok());
            QCOMPARE(s.ctx.chords, before);
        }
    }

    void ruleMatrixIsDiagonal() {
        auto rs = rules();
        for (const auto& id : kIds)
            for (const auto& o : kIds) {
                if (o == id) continue;
                int holds = 0, total = 0;
                for (const auto& ni : validInputs())
                    for (std::uint64_t seed = 1; seed <= 5; ++seed, ++total)
                        holds += rs.at(id)(withDefaults(o, ni.in), planFor(o, ni.in, seed), run(o, ni.in, seed)) ? 1 : 0;
                QVERIFY2(holds < total, (id + " rule also holds for " + o).c_str());
            }
    }

    void timingOnCatalogFixture() {
        const auto& reg = GeneratorRegistry::builtin();
        for (const auto& id : kIds) {
            auto in = catalogFixtureInput(reg.info(id).value());
            QElapsedTimer t;
            t.start();
            QVERIFY(reg.run(id, in, RandomStream(kCatalogFixtureSeed)).ok());
            qint64 ms = t.elapsed();
            qInfo("timing %s: %lld ms", id.c_str(), static_cast<long long>(ms));
            QVERIFY2(ms < 2000, id.c_str());
        }
    }

    void baselineFingerprintsUnchanged() { verifyBaselineFingerprints(); }
};

MG_QTEST_GUILESS_MAIN(test_tonal_motion, TestTonalMotion)
#include "test_tonal_motion.moc"
