// MG-227 acceptance: eight harmonization strategies with harmonic map tests. Each strategy's map is read
// through the public API and also decoded independently from the rendered notes; both must agree and obey
// the strategy's rule (checked here with code independent of the generator). Rule matrix, typed errors,
// read-only chords and baseline preservation. Written before the implementation (red phase).
#include "mg_test_main.h"
#include <QElapsedTimer>
#include <QtTest>

#include <algorithm>
#include <map>
#include <set>

#include "midigenesis/generators/harmonic_progressions.h"
#include "strategy_test_support.h"

using namespace mg;
using namespace mg::gen;
using namespace mgtest;
namespace hp = mg::gen::prog;

namespace {

const std::vector<std::string> kIds = {"hp_circle_of_fifths", "hp_descending_thirds", "hp_ascending_fifths", "hp_pedal_point",
                                       "hp_modal_interchange", "hp_secondary_dominant_chain", "hp_deceptive_cadence", "hp_chromatic_approach"};

int pcOf(int p) { return ((p % 12) + 12) % 12; }
using PcSet = std::set<int>;
PcSet setOf(const std::vector<int>& v) { PcSet s; for (int p : v) s.insert(pcOf(p)); return s; }
PcSet shifted(const PcSet& s, int d) { PcSet o; for (int p : s) o.insert(pcOf(p + d)); return o; }

struct Decoded { Tick start; Tick end; PcSet pcs; int bass; PcSet upper; };

// Independent decoder: one span per distinct onset; pitch classes sounding at the onset; lowest pitch class.
// `upper` excludes a note that sounds through the whole span (a pedal).
std::vector<Decoded> decode(const StrategyInput& in, const std::vector<Note>& notes) {
    Tick t0 = in.ctx.barTick(in.startBar), t1 = in.ctx.barTick(in.startBar + in.bars);
    std::set<Tick> onsets;
    for (const auto& n : notes) onsets.insert(n.start);
    std::vector<Tick> on(onsets.begin(), onsets.end());
    std::vector<Decoded> out;
    for (std::size_t i = 0; i < on.size(); ++i) {
        Decoded d{on[i], i + 1 < on.size() ? on[i + 1] : t1, {}, -1, {}};
        int low = 1000;
        for (const auto& n : notes) {
            if (n.start > on[i] || n.end() <= on[i]) continue;
            d.pcs.insert(pcOf(n.pitch));
            if (n.pitch < low) { low = n.pitch; d.bass = pcOf(n.pitch); }
            if (!(n.start == t0 && n.end() == t1)) d.upper.insert(pcOf(n.pitch));
        }
        out.push_back(d);
    }
    return out;
}

std::vector<int> scaleOf(const StrategyInput& in) {
    std::vector<int> v;
    for (int iv : in.ctx.scale().intervals) v.push_back(pcOf(in.ctx.key.tonic + iv));
    return v;
}
bool diatonic(const StrategyInput& in, const PcSet& s) {
    auto sc = scaleOf(in);
    for (int p : s) if (std::find(sc.begin(), sc.end(), p) == sc.end()) return false;
    return true;
}
PcSet triadOn(const std::vector<int>& sc, int degree, int size = 3) {
    PcSet s;
    for (int k = 0; k < size; ++k) s.insert(sc[static_cast<std::size_t>((degree + 2 * k) % 7)]);
    return s;
}
std::vector<int> parallelScale(const StrategyInput& in) {
    bool minorThird = pcOf(scaleOf(in)[2] - in.ctx.key.tonic) == 3;
    static const int major[] = {0, 2, 4, 5, 7, 9, 11}, minor[] = {0, 2, 3, 5, 7, 8, 10};
    std::vector<int> v;
    for (int i = 0; i < 7; ++i) v.push_back(pcOf(in.ctx.key.tonic + (minorThird ? major[i] : minor[i])));
    return v;
}

struct CtxChord { Tick start; Tick end; int root; PcSet pcs; };
std::vector<CtxChord> ctxChords(const StrategyInput& in) {
    Tick t0 = in.ctx.barTick(in.startBar), t1 = in.ctx.barTick(in.startBar + in.bars);
    std::vector<CtxChord> v;
    for (const auto& c : in.ctx.chords) {
        Tick s = std::max(t0, c.start), e = std::min(t1, c.start + c.duration);
        if (e > s) v.push_back({s, e, c.root, setOf(c.pitchClasses)});
    }
    return v;
}

bool onePerBar(const StrategyInput& in, const std::vector<Decoded>& d) {
    if (static_cast<int>(d.size()) != in.bars) return false;
    for (int b = 0; b < in.bars; ++b) if (d[static_cast<std::size_t>(b)].start != in.ctx.barTick(in.startBar + b)) return false;
    return true;
}

// Root motion with an allowed interval set (prev -> next, mod 12), at most one tritone per seven moves.
bool rootMotion(const StrategyInput& in, const std::vector<Decoded>& d, bool falling, std::set<int> allowed) {
    if (!onePerBar(in, d) || d.back().bass != pcOf(in.ctx.key.tonic)) return false;
    std::vector<int> tritone;
    for (std::size_t k = 0; k < d.size(); ++k) {
        if (!diatonic(in, d[k].pcs) || !d[k].pcs.count(d[k].bass)) return false;
        if (k == 0) continue;
        int iv = falling ? pcOf(d[k - 1].bass - d[k].bass) : pcOf(d[k].bass - d[k - 1].bass);
        if (!allowed.count(iv)) return false;
        tritone.push_back(iv == 6 ? 1 : 0);
    }
    for (std::size_t a = 0; a < tritone.size(); ++a) {
        int c = 0;
        for (std::size_t b = a; b < tritone.size() && b < a + 7; ++b) c += tritone[b];
        if (c > 1) return false;
    }
    return true;
}

double paramOr(const StrategyInput& in, const std::string& n, double def) { auto it = in.params.find(n); return it == in.params.end() ? def : it->second; }

using Rule = std::function<bool(const StrategyInput&, const std::vector<Note>&)>;
std::map<std::string, Rule> rules() {
    std::map<std::string, Rule> m;
    m["hp_circle_of_fifths"] = [](const StrategyInput& in, const std::vector<Note>& n) { return rootMotion(in, decode(in, n), true, {7, 6}); };
    m["hp_descending_thirds"] = [](const StrategyInput& in, const std::vector<Note>& n) { return rootMotion(in, decode(in, n), true, {3, 4}); };
    m["hp_ascending_fifths"] = [](const StrategyInput& in, const std::vector<Note>& n) { return rootMotion(in, decode(in, n), false, {7, 6}); };
    m["hp_pedal_point"] = [](const StrategyInput& in, const std::vector<Note>& n) {
        Tick t0 = in.ctx.barTick(in.startBar), t1 = in.ctx.barTick(in.startBar + in.bars);
        int pedal = pcOf(in.ctx.key.tonic + (paramOr(in, "pedal", 0) >= 0.5 ? 7 : 0));
        int sustained = 0;
        for (const auto& x : n) if (x.start == t0 && x.end() == t1 && pcOf(x.pitch) == pedal) ++sustained;
        if (sustained != 1) return false;
        auto d = decode(in, n);
        auto cc = ctxChords(in);
        if (d.size() != cc.size() || cc.empty()) return false;
        bool clash = false;
        for (std::size_t k = 0; k < d.size(); ++k) {
            if (d[k].start != cc[k].start || d[k].bass != pedal || !d[k].upper.count(pcOf(cc[k].root))) return false;
            for (int p : d[k].upper) if (!cc[k].pcs.count(p)) return false;
            clash = clash || !d[k].upper.count(pedal);
        }
        return clash;
    };
    m["hp_modal_interchange"] = [](const StrategyInput& in, const std::vector<Note>& n) {
        auto d = decode(in, n);
        auto cc = ctxChords(in);
        if (d.size() != cc.size() || cc.empty()) return false;
        auto home = scaleOf(in), par = parallelScale(in);
        int borrowed = 0;
        for (std::size_t k = 0; k < d.size(); ++k) {
            if (d[k].start != cc[k].start) return false;
            if (d[k].pcs == cc[k].pcs && d[k].bass == pcOf(cc[k].root)) continue;
            auto it = std::find(home.begin(), home.end(), pcOf(cc[k].root));
            if (it == home.end()) return false;
            int deg = static_cast<int>(it - home.begin());
            PcSet want = triadOn(par, deg, static_cast<int>(cc[k].pcs.size()));
            if (d[k].pcs != want || d[k].bass != par[static_cast<std::size_t>(deg)] || diatonic(in, d[k].pcs)) return false;
            ++borrowed;
        }
        return borrowed >= 1;
    };
    m["hp_secondary_dominant_chain"] = [](const StrategyInput& in, const std::vector<Note>& n) {
        auto d = decode(in, n);
        int L = static_cast<int>(paramOr(in, "length", 3));
        if (!onePerBar(in, d) || static_cast<int>(d.size()) < L + 1) return false;
        int t = pcOf(in.ctx.key.tonic);
        PcSet tonic = triadOn(scaleOf(in), 0);
        std::size_t firstChain = d.size() - 1 - static_cast<std::size_t>(L);
        for (std::size_t k = 0; k < d.size(); ++k) {
            if (k < firstChain || k + 1 == d.size()) { if (d[k].pcs != tonic || d[k].bass != t) return false; continue; }
            int r = d[k].bass;
            if (d[k].pcs != PcSet{r, pcOf(r + 4), pcOf(r + 7), pcOf(r + 10)}) return false;
            if (pcOf(r - d[k + 1].bass) != 7) return false;
        }
        return true;
    };
    m["hp_deceptive_cadence"] = [](const StrategyInput& in, const std::vector<Note>& n) {
        auto d = decode(in, n);
        if (!onePerBar(in, d) || d.size() < 4) return false;
        auto sc = scaleOf(in);
        int t = sc[0], dom = sc[4], leading = pcOf(t + 11);
        std::size_t phrases = d.size() / 4, rem = d.size() % 4;
        for (std::size_t k = 0; k < rem; ++k) if (d[k].bass != t) return false;
        for (std::size_t p = 0; p < phrases; ++p) {
            std::size_t b = rem + 4 * p;
            bool last = p + 1 == phrases;
            if (d[b].bass != t) return false;
            if (d[b + 1].bass != sc[1] && d[b + 1].bass != sc[3]) return false;
            if (d[b + 2].bass != dom || !d[b + 2].pcs.count(leading)) return false;
            if (d[b + 3].bass != (last ? t : sc[5])) return false;
        }
        return true;
    };
    m["hp_chromatic_approach"] = [](const StrategyInput& in, const std::vector<Note>& n) {
        auto d = decode(in, n);
        auto cc = ctxChords(in);
        if (cc.empty() || d.size() != 2 * cc.size() - 1) return false;
        for (std::size_t k = 0; k < cc.size(); ++k) {
            const auto& tgt = d[2 * k];
            if (tgt.start != cc[k].start || tgt.pcs != cc[k].pcs || tgt.bass != pcOf(cc[k].root)) return false;
            if (k + 1 == cc.size()) break;
            const auto& ap = d[2 * k + 1];
            if (ap.start != cc[k].start + (cc[k].end - cc[k].start) / 2) return false;
            int dir = pcOf(ap.bass - cc[k + 1].root) == 1 ? 1 : (pcOf(cc[k + 1].root - ap.bass) == 1 ? -1 : 0);
            if (dir == 0 || ap.pcs != shifted(cc[k + 1].pcs, dir)) return false;
        }
        return true;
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
            {"gmajor_sevenths", mkInput(makeContext(7, "major", 4, 4, {"Imaj7", "vi7", "ii7", "V7"}), 48, 84)}};
}

StrategyInput withDefaults(const std::string& id, StrategyInput in) {
    auto info = GeneratorRegistry::builtin().info(id).value();  // keep the info alive while iterating
    for (const auto& p : info.params)
        if (!in.params.count(p.name)) in.params[p.name] = p.def;
    return in;
}

std::string err(const std::string& id, const StrategyInput& in) {
    auto r = GeneratorRegistry::builtin().run(id, in, RandomStream(5));
    return r.ok() ? std::string("ok") : r.error().code;
}

}  // namespace

class TestHarmonicProgressions : public QObject {
    Q_OBJECT
private slots:
    void registryContracts() {
        for (const auto& id : kIds) {
            auto info = GeneratorRegistry::builtin().info(id);
            QVERIFY2(info.ok(), id.c_str());
            QCOMPARE(info.value().category, std::string("progression"));
            QCOMPARE(info.value().version, 1);
            QVERIFY(info.value().provenance.find("original") != std::string::npos);
            QVERIFY(info.value().roles.front() == TrackRole::Piano);
        }
    }

    void mapMatchesNotesAndRuleHolds() {
        auto rs = rules();
        for (const auto& ni : validInputs()) {
            for (const auto& id : kIds) {
                std::set<std::string> fps;
                for (std::uint64_t seed = 1; seed <= 5; ++seed) {
                    std::string tag = id + " @ " + ni.name + " seed " + std::to_string(seed);
                    auto notes = run(id, ni.in, seed);
                    QVERIFY2(!notes.empty(), tag.c_str());
                    QVERIFY2(rs.at(id)(ni.in, notes), (tag + ": rule fails").c_str());
                    // the public map equals what the notes sound
                    RandomStream rng = RandomStream(seed).substream(id);
                    auto map = hp::harmonicMap(id, withDefaults(id, ni.in), rng);
                    QVERIFY2(map.ok(), tag.c_str());
                    auto d = decode(ni.in, notes);
                    QCOMPARE(map.value().size(), d.size());
                    Tick t = ni.in.ctx.barTick(0);
                    for (std::size_t k = 0; k < d.size(); ++k) {
                        const auto& s = map.value()[k];
                        QVERIFY2(s.start == t && s.end > s.start && s.start == d[k].start, (tag + ": map coverage").c_str());
                        t = s.end;
                        QVERIFY2(pcOf(s.bass) == d[k].bass, (tag + ": bass").c_str());
                        if (id == "hp_pedal_point") {
                            for (int p : d[k].upper) QVERIFY(setOf(s.pcs).count(p));
                        } else {
                            QVERIFY2(setOf(s.pcs) == d[k].pcs, (tag + ": pitch classes").c_str());
                            QVERIFY2(pcOf(s.root) == pcOf(s.bass), tag.c_str());
                        }
                    }
                    QCOMPARE(t, ni.in.ctx.barTick(ni.in.bars));
                    for (const auto& x : notes) QVERIFY2(x.pitch >= ni.in.low && x.pitch <= ni.in.high && x.velocity == 80, tag.c_str());
                    QCOMPARE(run(id, ni.in, seed), notes);
                    fps.insert(catalogFingerprint(notes));
                }
                QVERIFY2(fps.size() >= 3, (id + " @ " + ni.name + " seed variety").c_str());
            }
        }
    }

    void cadencesClassifiedByTheory() {
        for (const auto& ni : validInputs()) {
            for (std::uint64_t seed = 1; seed <= 5; ++seed) {
                RandomStream rng = RandomStream(seed).substream("hp_deceptive_cadence");
                auto map = hp::harmonicMap("hp_deceptive_cadence", withDefaults("hp_deceptive_cadence", ni.in), rng).value();
                QCOMPARE(map.size(), std::size_t(8));
                QCOMPARE(theory::classifyCadence(map[2].roman, map[3].roman), theory::Cadence::Deceptive);
                QCOMPARE(theory::classifyCadence(map[6].roman, map[7].roman), theory::Cadence::Authentic);
            }
        }
    }

    void parametersSteer() {
        auto in = validInputs().front().in;
        for (int L : {2, 5}) {
            for (std::uint64_t seed = 1; seed <= 3; ++seed) {
                auto n = run("hp_secondary_dominant_chain", in, seed, {{"length", double(L)}});
                auto x = in; x.params["length"] = L;
                QVERIFY2(rules().at("hp_secondary_dominant_chain")(x, n), ("chain length " + std::to_string(L)).c_str());
            }
        }
        auto x = in; x.params["pedal"] = 1;
        QVERIFY(rules().at("hp_pedal_point")(x, run("hp_pedal_point", in, 2, {{"pedal", 1}})));
        // rate 1 borrows every eligible chord
        auto all = decode(in, run("hp_modal_interchange", in, 3, {{"rate", 1.0}}));
        for (std::size_t k = 0; k < all.size(); ++k) QVERIFY(!diatonic(in, all[k].pcs));
    }

    void typedErrors() {
        auto none = mkInput(makeContext(7, "major", 4, 4, {}), 48, 84);
        for (const char* id : {"hp_pedal_point", "hp_modal_interchange", "hp_chromatic_approach"}) QCOMPARE(err(id, none), std::string("harmony.no_harmony"));
        for (const char* id : {"hp_circle_of_fifths", "hp_descending_thirds", "hp_ascending_fifths", "hp_secondary_dominant_chain", "hp_deceptive_cadence"})
            QCOMPARE(err(id, none), std::string("ok"));  // generators need only the key
        auto narrow = mkInput(catalogFixtureContext(), 60, 70);
        for (const auto& id : kIds) QCOMPARE(err(id, narrow), std::string("harmony.infeasible"));
        auto shortSpan = mkInput(catalogFixtureContext(), 48, 84, 4);
        shortSpan.params["length"] = 5;
        QCOMPARE(err("hp_secondary_dominant_chain", shortSpan), std::string("harmony.infeasible"));
        QCOMPARE(err("hp_deceptive_cadence", mkInput(catalogFixtureContext(), 48, 84, 3)), std::string("harmony.infeasible"));
        auto chromatic = mkInput(makeContext(0, "major", 4, 4, {"bII", "bVI"}), 48, 84);
        QCOMPARE(err("hp_modal_interchange", chromatic), std::string("harmony.infeasible"));
        RandomStream rng(1);
        auto u = hp::harmonicMap("hp_unknown", validInputs().front().in, rng);
        QVERIFY(!u.ok() && u.error().code == "harmony.unknown_strategy");
    }

    void contextChordsAreOnlyRead() {
        auto in = validInputs().front().in;
        for (auto& c : in.ctx.chords) c.locked = true;
        auto before = in.ctx.chords;
        for (const auto& id : kIds) {
            RandomStream rng(9);
            auto s = withDefaults(id, in);
            QVERIFY(hp::harmonicMap(id, s, rng).ok());
            QCOMPARE(s.ctx.chords, before);
        }
    }

    void ruleMatrixIsDiagonal() {
        auto rs = rules();
        std::vector<std::string> outs = kIds;
        for (const char* old : {"comp_block", "pad_voice_led", "vl_shortest_path"}) outs.push_back(old);
        for (const auto& id : kIds)
            for (const auto& o : outs) {
                if (o == id) continue;
                int holds = 0, total = 0;
                for (const auto& ni : validInputs())
                    for (std::uint64_t seed = 1; seed <= 5; ++seed, ++total) holds += rs.at(id)(ni.in, run(o, ni.in, seed)) ? 1 : 0;
                QVERIFY2(holds < total, (id + " rule also holds for " + o).c_str());
            }
    }

    // Plan performance goal (< 100 ms per strategy on the catalog fixture); measured values are logged as evidence.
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

MG_QTEST_GUILESS_MAIN(test_harmonic_progressions, TestHarmonicProgressions)
#include "test_harmonic_progressions.moc"
