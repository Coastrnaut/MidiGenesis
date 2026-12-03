// MG-246 acceptance: six orchestration-texture strategies whose layers, choirs and foreground/background roles are
// read back from the notes alone (register band over scale ranks, onset grid, duration, velocity). Each role
// property is checked exactly over 5 seeds x 5 contexts and must fail for the other five strategies and for six
// named existing strategies. Typed errors, read-only locked chords and the frozen baseline are checked.
// Written before the implementation.
#include "mg_test_main.h"
#include <QtTest>

#include <algorithm>
#include <map>
#include <set>

#include "midigenesis/generators/orchestration_textures.h"
#include "strategy_test_support.h"

using namespace mg;
using namespace mg::gen;
using namespace mgtest;
namespace ot = mg::gen::ot;

namespace {

const std::vector<std::string> kIds = {"ot_register_partition", "ot_timbral_handoff", "ot_octave_doubling",
                                       "ot_antiphonal", "ot_sparse_to_dense", "ot_melody_foreground"};
const std::vector<std::string> kExisting = {"comp_block", "pad_voice_led", "vl_spacing_targets",
                                            "cpx_second_species", "canon_at_octave", "at_waltz"};

std::vector<int> scaleIn(const StrategyInput& in) {
    std::vector<int> v;
    for (int p = in.low; p <= in.high; ++p) if (inScale(in, p)) v.push_back(p);
    return v;
}
int rankOf(const std::vector<int>& sp, int p) { auto it = std::find(sp.begin(), sp.end(), p); return it == sp.end() ? -1 : static_cast<int>(it - sp.begin()); }
// Independent band arithmetic: i with floor(i P / B) <= r < floor((i + 1) P / B).
int band(int r, int P, int B) {
    for (int i = 0; i < B; ++i) if (r >= (i * P) / B && r < ((i + 1) * P) / B) return i;
    return -1;
}
Tick barStart(const StrategyInput& in, int b) { return in.ctx.barTick(in.startBar + b); }
Tick barLen(const StrategyInput& in, int b) { return barStart(in, b + 1) - barStart(in, b); }
Tick beatOf(const StrategyInput& in, int b) { return in.ctx.timeMap.ticksPerBeat(in.startBar + b); }
int barIndex(const StrategyInput& in, Tick t) { return in.ctx.timeMap.tickToBar(t).bar - in.startBar; }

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

// Layer rhythm: 0 = one bar-long note per bar, 1 = one beat note per beat, 2 = one half-beat note per half beat.
bool layerRhythmOk(const StrategyInput& in, const Note& n, int rate) {
    int b = barIndex(in, n.start);
    Tick off = n.start - barStart(in, b), beat = beatOf(in, b), h = beat / 2;
    if (rate == 0) return off == 0 && n.duration == barLen(in, b);
    if (rate == 1) return off % beat == 0 && n.duration == beat;
    return off % h == 0 && n.duration == h;
}
int slotsPerBar(const StrategyInput& in, int b, int rate) {
    Tick beat = beatOf(in, b);
    return rate == 0 ? 1 : rate == 1 ? static_cast<int>(barLen(in, b) / beat) : static_cast<int>(barLen(in, b) / (beat / 2));
}

// Layered textures: layer k in band k of B with rhythm rate[k] and velocity vel[k]; layer k sounds in bar b iff
// active(b, k); every active layer fills each of its slots exactly once.
template <class Active>
bool layered(const StrategyInput& in, const std::vector<Note>& v, int B, const std::vector<int>& rate, const std::vector<int>& vel, Active active) {
    if (!generic(in, v).empty()) return false;
    auto sp = scaleIn(in);
    int P = static_cast<int>(sp.size());
    std::map<std::pair<int, int>, int> count;  // (bar, band) -> notes
    std::set<std::pair<int, Tick>> starts;
    for (const auto& n : v) {
        int k = band(rankOf(sp, n.pitch), P, B), b = barIndex(in, n.start);
        if (k < 0 || !active(b, k) || n.velocity != vel[static_cast<std::size_t>(k)] || !layerRhythmOk(in, n, rate[static_cast<std::size_t>(k)])) return false;
        if (!starts.insert({k, n.start}).second) return false;
        count[{b, k}]++;
    }
    for (int b = 0; b < in.bars; ++b)
        for (int k = 0; k < B; ++k)
            if (count[{b, k}] != (active(b, k) ? slotsPerBar(in, b, rate[static_cast<std::size_t>(k)]) : 0)) return false;
    return true;
}

bool registerPartition(const StrategyInput& in, const std::vector<Note>& v) {
    return layered(in, v, 3, {0, 1, 2}, {72, 80, 92}, [](int, int) { return true; });
}
bool sparseToDense(const StrategyInput& in, const std::vector<Note>& v) {
    int K = in.bars;
    return K >= 4 && layered(in, v, 4, {0, 1, 2, 2}, {70, 78, 86, 94}, [K](int b, int k) { return k <= (4 * b) / K; });
}

std::vector<Note> sortedByStart(std::vector<Note> v) {
    std::stable_sort(v.begin(), v.end(), [](const Note& a, const Note& b) { return a.start != b.start ? a.start < b.start : a.pitch < b.pitch; });
    return v;
}

bool octaveDoubling(const StrategyInput& in, const std::vector<Note>& v) {
    if (!generic(in, v).empty()) return false;
    std::map<Tick, std::vector<Note>> g;
    for (const auto& n : v) g[n.start].push_back(n);
    Tick expect = barStart(in, 0);
    for (auto& [t, ns] : g) {
        if (t != expect || ns.size() != 2) return false;
        std::sort(ns.begin(), ns.end(), [](const Note& a, const Note& b) { return a.pitch < b.pitch; });
        const Note &lo = ns[0], &hi = ns[1];
        if (hi.pitch - lo.pitch != 12 || hi.duration != lo.duration || hi.velocity != 96 || lo.velocity != 80) return false;
        int b = barIndex(in, t);
        Tick beat = beatOf(in, b), off = t - barStart(in, b);
        if (!((hi.duration == beat && off % beat == 0) || hi.duration == beat / 2)) return false;
        expect = t + hi.duration;
    }
    return expect == barStart(in, in.bars);
}

bool timbralHandoff(const StrategyInput& in, const std::vector<Note>& raw) {
    if (!generic(in, raw).empty()) return false;
    auto v = sortedByStart(raw);
    auto sp = scaleIn(in);
    std::size_t i = 0;
    int prevPitch = -1;
    for (int b = 0; b < in.bars; ++b) {
        Tick h = beatOf(in, b) / 2;
        int N = static_cast<int>(barLen(in, b) / h);
        for (int k = 0; k < N; ++k, ++i) {
            if (i >= v.size()) return false;
            const Note& n = v[i];
            if (n.start != barStart(in, b) + k * h) return false;
            bool even = b % 2 == 0;
            if (n.velocity != (even ? 96 : 64) || n.duration != (even ? h : h / 2)) return false;
            if (k == 0 && b > 0 && n.pitch != prevPitch) return false;
            if (k > 0 && std::abs(rankOf(sp, n.pitch) - rankOf(sp, prevPitch)) > 2) return false;
            prevPitch = n.pitch;
        }
    }
    return i == v.size();
}

bool antiphonal(const StrategyInput& in, const std::vector<Note>& v) {
    if (!generic(in, v).empty()) return false;
    auto sp = scaleIn(in);
    int half = static_cast<int>(sp.size()) / 2;
    for (int g : {1, 2}) {
        bool ok = true;
        std::map<Tick, std::vector<int>> perBeat;
        for (const auto& n : v) {
            int b = barIndex(in, n.start), r = rankOf(sp, n.pitch);
            bool upper = (b / g) % 2 == 0;
            Tick beat = beatOf(in, b);
            ok = ok && (upper ? r >= half : (r >= 0 && r < half)) && n.velocity == (upper ? 92 : 76) && n.duration == beat &&
                 (n.start - barStart(in, b)) % beat == 0;
            perBeat[n.start].push_back(n.pitch);
        }
        std::size_t beats = 0;
        for (int b = 0; b < in.bars; ++b) beats += static_cast<std::size_t>(barLen(in, b) / beatOf(in, b));
        ok = ok && perBeat.size() == beats;
        for (const auto& [t, ps] : perBeat) ok = ok && ps.size() == 2 && ps[0] != ps[1];
        if (ok) return true;
    }
    return false;
}

bool melodyForeground(const StrategyInput& in, const std::vector<Note>& v) {
    if (!generic(in, v).empty()) return false;
    auto sp = scaleIn(in);
    std::vector<Note> fg, bg;
    for (const auto& n : v) (n.velocity == 100 ? fg : bg).push_back(n);
    if (fg.empty() || bg.empty()) return false;
    fg = sortedByStart(fg);
    Tick expect = barStart(in, 0);
    for (const auto& n : fg) {
        int b = barIndex(in, n.start);
        Tick h = beatOf(in, b) / 2;
        if (n.start != expect || (n.start - barStart(in, b)) % h != 0 || (n.duration != h && n.duration != 2 * h) || n.pitch < sp.front() + 5) return false;
        expect = n.end();
    }
    if (expect != barStart(in, in.bars)) return false;
    std::set<Tick> starts;
    std::size_t beats = 0;
    for (int b = 0; b < in.bars; ++b) beats += static_cast<std::size_t>(barLen(in, b) / beatOf(in, b));
    for (const auto& n : bg) {
        int b = barIndex(in, n.start);
        Tick beat = beatOf(in, b);
        if (n.velocity != 60 || n.duration != beat || (n.start - barStart(in, b)) % beat != 0 || !starts.insert(n.start).second) return false;
        int m = 128;
        for (const auto& f : fg)
            if (f.start < n.end() && n.start < f.end()) {
                if (f.pitch < n.pitch + 3) return false;
                m = std::min(m, f.pitch);
            }
        // background choice: highest chord tone in [s0, m - 3], else the highest scale pitch there
        int bestCt = -1, best = -1;
        for (int p : sp) if (p <= m - 3) { best = p; if (chordTone(in, n.start, p)) bestCt = p; }
        if (n.pitch != (bestCt >= 0 ? bestCt : best)) return false;
    }
    return starts.size() == beats;
}

bool holdsProperty(const std::string& id, const StrategyInput& in, const std::vector<Note>& v) {
    if (id == "ot_register_partition") return registerPartition(in, v);
    if (id == "ot_timbral_handoff") return timbralHandoff(in, v);
    if (id == "ot_octave_doubling") return octaveDoubling(in, v);
    if (id == "ot_antiphonal") return antiphonal(in, v);
    if (id == "ot_sparse_to_dense") return sparseToDense(in, v);
    if (id == "ot_melody_foreground") return melodyForeground(in, v);
    return false;
}

StrategyInput mkInput(Context c, int low = 48, int high = 84, int bars = 8) {
    StrategyInput in; in.ctx = std::move(c); in.role = TrackRole::Strings; in.startBar = 0; in.bars = bars; in.low = low; in.high = high;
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

class TestOrchestrationTextures : public QObject {
    Q_OBJECT
private slots:
    void bandArithmetic();
    void registryContracts();
    void propertiesHoldAcrossSeedsAndContexts();
    void propertyMatrixSeparatesStrategies();
    void typedErrors();
    void contextChordsAreOnlyRead();
    void baselineFingerprintsUnchanged();
};

void TestOrchestrationTextures::bandArithmetic() {
    // P = 8, B = 3: ranks 0-1 | 2-4 | 5-7
    QCOMPARE(ot::bandLow(0, 8, 3), 0); QCOMPARE(ot::bandHigh(0, 8, 3), 1);
    QCOMPARE(ot::bandLow(1, 8, 3), 2); QCOMPARE(ot::bandHigh(1, 8, 3), 4);
    QCOMPARE(ot::bandLow(2, 8, 3), 5); QCOMPARE(ot::bandHigh(2, 8, 3), 7);
    // P = 19, B = 4: 0-3 | 4-8 | 9-13 | 14-18
    QCOMPARE(ot::bandHigh(0, 19, 4), 3); QCOMPARE(ot::bandLow(1, 19, 4), 4); QCOMPARE(ot::bandHigh(1, 19, 4), 8);
    QCOMPARE(ot::bandLow(3, 19, 4), 14); QCOMPARE(ot::bandHigh(3, 19, 4), 18);
    // P = 18, B = 2: 0-8 | 9-17
    QCOMPARE(ot::bandHigh(0, 18, 2), 8); QCOMPARE(ot::bandLow(1, 18, 2), 9);
    for (int P : {8, 18, 19})
        for (int B : {2, 3, 4})
            for (int r = 0; r < P; ++r) {
                QCOMPARE(ot::bandOf(r, P, B), band(r, P, B));
                int k = ot::bandOf(r, P, B);
                QVERIFY(r >= ot::bandLow(k, P, B) && r <= ot::bandHigh(k, P, B));
            }
}

void TestOrchestrationTextures::registryContracts() {
    for (const auto& id : kIds) {
        auto info = GeneratorRegistry::builtin().info(id);
        QVERIFY2(info.ok(), id.c_str());
        QCOMPARE(info.value().category, std::string("orchestration"));
        QCOMPARE(info.value().version, 1);
        QVERIFY(info.value().roles.front() == TrackRole::Strings);
        QVERIFY(info.value().params.empty());
        QVERIFY(info.value().provenance.find("original implementation") != std::string::npos);
    }
}

void TestOrchestrationTextures::propertiesHoldAcrossSeedsAndContexts() {
    for (const auto& ni : validInputs())
        for (const auto& id : kIds) {
            std::set<std::string> fps;
            for (std::uint64_t seed = 1; seed <= 5; ++seed) {
                auto v = run(id, ni.in, seed);
                auto g = generic(ni.in, v);
                QVERIFY2(g.empty(), (id + " @ " + ni.name + " seed " + std::to_string(seed) + ": " + g).c_str());
                QVERIFY2(holdsProperty(id, ni.in, v), (id + " property fails @ " + ni.name + " seed " + std::to_string(seed)).c_str());
                QCOMPARE(run(id, ni.in, seed), v);
                fps.insert(catalogFingerprint(v));
            }
            QVERIFY2(fps.size() >= 2, (id + " @ " + ni.name + " seed variety").c_str());
        }
}

void TestOrchestrationTextures::propertyMatrixSeparatesStrategies() {
    std::vector<std::string> others = kIds;
    others.insert(others.end(), kExisting.begin(), kExisting.end());
    for (const auto& id : kIds)
        for (const auto& o : others) {
            if (o == id) continue;
            int holds = 0, total = 0;
            for (const auto& ni : validInputs())
                for (std::uint64_t seed = 1; seed <= 5; ++seed, ++total) holds += holdsProperty(id, ni.in, run(o, ni.in, seed)) ? 1 : 0;
            QVERIFY2(holds < total, (id + " property also holds for " + o).c_str());
        }
}

void TestOrchestrationTextures::typedErrors() {
    for (const auto& id : kIds) {
        QCOMPARE(err(id, mkInput(catalogFixtureContext(), 60, 71)), std::string("orch.infeasible"));             // span 11
        QCOMPARE(err(id, mkInput(makeContext(2, "minor", 1, 4, {"i"}), 60, 84)), std::string("orch.infeasible"));  // 1 beat per bar
        QCOMPARE(err(id, mkInput(catalogFixtureContext(), 48, 84, 1025)), std::string("orch.budget"));            // 8200 steps
        QCOMPARE(err(id, mkInput(catalogFixtureContext(), 60, 72, 4)), std::string("ok"));
    }
    QCOMPARE(err("ot_sparse_to_dense", mkInput(catalogFixtureContext(), 48, 84, 3)), std::string("orch.infeasible"));
    QCOMPARE(err("ot_register_partition", mkInput(catalogFixtureContext(), 48, 84, 3)), std::string("ok"));
    // D minor, [61, 73]: no scale pitch in [73, 73], so no octave pair fits
    QCOMPARE(err("ot_octave_doubling", mkInput(catalogFixtureContext(), 61, 73)), std::string("orch.infeasible"));
    QCOMPARE(err("ot_antiphonal", mkInput(catalogFixtureContext(), 61, 73)), std::string("ok"));
    RandomStream rng(1);
    auto u = ot::orchestrationTextureStrategy("ot_unknown", validInputs().front().in, rng);
    QVERIFY(!u.ok() && u.error().code == "orch.unknown_strategy");
}

void TestOrchestrationTextures::contextChordsAreOnlyRead() {
    auto in = validInputs().front().in;
    for (auto& c : in.ctx.chords) c.locked = true;
    auto before = in.ctx.chords;
    for (const auto& id : kIds) {
        RandomStream rng(3);
        QVERIFY(ot::orchestrationTextureStrategy(id, in, rng).ok());
        QCOMPARE(in.ctx.chords, before);
    }
}

void TestOrchestrationTextures::baselineFingerprintsUnchanged() { verifyBaselineFingerprints(); }

MG_QTEST_GUILESS_MAIN(test_orchestration_textures, TestOrchestrationTextures)
#include "test_orchestration_textures.moc"
