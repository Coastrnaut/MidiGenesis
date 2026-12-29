// MG-249 acceptance: seven transition strategies that respect an exact window (the last `window_bars` bars before the
// boundary): no note crosses the window start, the body follows its rule, the window follows the strategy's rule and
// the last note ends exactly at the boundary. Checked independently over 5 seeds x 5 contexts x window_bars {1, 2};
// each property fails for the other six and six named existing strategies. Typed errors, read-only locked chords and
// the frozen baseline are checked. Written before the implementation.
#include "mg_test_main.h"
#include <QtTest>

#include <algorithm>
#include <map>
#include <set>

#include "midigenesis/generators/transition_generation.h"
#include "strategy_test_support.h"

using namespace mg;
using namespace mg::gen;
using namespace mgtest;
namespace tr = mg::gen::tr;

namespace {

const std::vector<std::string> kIds = {"tr_pivot_bridge", "tr_rhythmic_thinning", "tr_motif_pickup", "tr_drum_fill",
                                       "tr_dropout", "tr_register_sweep", "tr_energy_ramp"};
const std::vector<std::string> kExisting = {"riser_build", "pc_phrase_boundary_fills", "pc_tom_fill",
                                            "ne_controlled_release", "rg_alternating_density", "ot_sparse_to_dense"};
const int kTomKeys[6] = {50, 48, 47, 45, 43, 41};

Tick barStart(const StrategyInput& in, int b) { return in.ctx.barTick(in.startBar + b); }
Tick beatOf(const StrategyInput& in, int b) { return in.ctx.timeMap.ticksPerBeat(in.startBar + b); }
int barIndex(const StrategyInput& in, Tick t) { return in.ctx.timeMap.tickToBar(t).bar - in.startBar; }
int windowBars(const StrategyInput& in) { auto it = in.params.find("window_bars"); return it == in.params.end() ? 1 : static_cast<int>(it->second); }
Tick wsOf(const StrategyInput& in) { return barStart(in, in.bars - windowBars(in)); }
Tick endOf(const StrategyInput& in) { return barStart(in, in.bars); }
std::vector<int> scaleIn(const StrategyInput& in) {
    std::vector<int> v;
    for (int p = in.low; p <= in.high; ++p) if (inScale(in, p)) v.push_back(p);
    return v;
}
int rankOf(const std::vector<int>& sp, int p) { auto it = std::find(sp.begin(), sp.end(), p); return it == sp.end() ? -1 : static_cast<int>(it - sp.begin()); }
std::vector<Note> byStart(std::vector<Note> v) {
    std::stable_sort(v.begin(), v.end(), [](const Note& a, const Note& b) { return a.start != b.start ? a.start < b.start : a.pitch < b.pitch; });
    return v;
}
// Arrival chord: the chord sounding at the boundary, else the key's tonic triad (independent of the strategy code).
std::vector<int> arrival(const StrategyInput& in) {
    if (const ChordEvent* ch = in.ctx.chordAt(endOf(in)); ch && !ch->pitchClasses.empty()) return ch->pitchClasses;
    auto s = in.ctx.scale();
    return {theory::pc(in.ctx.key.tonic), theory::pc(in.ctx.key.tonic + s.intervals[2]), theory::pc(in.ctx.key.tonic + s.intervals[4])};
}
bool has(const std::vector<int>& pcs, int pitch) { return std::find(pcs.begin(), pcs.end(), theory::pc(pitch)) != pcs.end(); }
std::vector<std::vector<int>> diatonicTriads(const StrategyInput& in) {
    auto s = in.ctx.scale();
    std::size_t n = s.intervals.size();
    std::vector<std::vector<int>> v;
    for (std::size_t d = 0; d < n; ++d)
        v.push_back({theory::pc(in.ctx.key.tonic + s.intervals[d]), theory::pc(in.ctx.key.tonic + s.intervals[(d + 2) % n]),
                     theory::pc(in.ctx.key.tonic + s.intervals[(d + 4) % n])});
    return v;
}
bool shares(const std::vector<int>& a, const std::vector<int>& b) {
    for (int x : a) if (std::find(b.begin(), b.end(), x) != b.end()) return true;
    return false;
}

std::string generic(const std::string& id, const StrategyInput& in, const std::vector<Note>& v) {
    if (v.empty()) return "no notes";
    Tick t0 = barStart(in, 0), t1 = endOf(in);
    for (const auto& n : v) {
        if (n.duration <= 0 || n.start < t0 || n.end() > t1) return "outside span";
        if (n.velocity < 1 || n.velocity > 127) return "velocity";
        if (id == "tr_drum_fill") { if (n.pitch < 35 || n.pitch > 81) return "not a GM percussion key"; continue; }
        if (n.pitch < in.low || n.pitch > in.high) return "outside register " + std::to_string(n.pitch);
        if (!inScale(in, n.pitch)) return "non-diatonic " + std::to_string(n.pitch);
    }
    return {};
}

// Exact window: every note entirely in the body or the window; the latest end is the boundary.
bool split(const StrategyInput& in, const std::vector<Note>& v, std::vector<Note>& body, std::vector<Note>& win) {
    Tick ws = wsOf(in), last = 0;
    for (const auto& n : byStart(v)) {
        if (n.start < ws) { if (n.end() > ws) return false; body.push_back(n); }
        else win.push_back(n);
        last = std::max(last, n.end());
    }
    return last == endOf(in) && !body.empty() && !win.empty();
}

// A monophonic legato line from `from` to `to`; returns false when gaps or overlaps occur.
bool legatoLine(const std::vector<Note>& v, Tick from, Tick to) {
    Tick t = from;
    for (const auto& n : v) { if (n.start != t) return false; t = n.end(); }
    return t == to;
}
bool bodyMelodic(const StrategyInput& in, const std::vector<Note>& body) {
    if (!legatoLine(body, barStart(in, 0), wsOf(in))) return false;
    auto sp = scaleIn(in);
    for (std::size_t i = 0; i < body.size(); ++i) {
        Tick h = beatOf(in, barIndex(in, body[i].start)) / 2;
        if (body[i].velocity != 80 || (body[i].duration != h && body[i].duration != 2 * h)) return false;
        if (barIndex(in, body[i].start) != barIndex(in, body[i].end() - 1)) return false;
        if (i > 0 && std::abs(rankOf(sp, body[i].pitch) - rankOf(sp, body[i - 1].pitch)) > 1) return false;
    }
    return true;
}

bool pivotBridge(const StrategyInput& in, const std::vector<Note>& body, const std::vector<Note>& win) {
    Tick ws = wsOf(in), h = beatOf(in, barIndex(in, ws)) / 2;
    if (!bodyMelodic(in, body) || !legatoLine(win, ws, endOf(in))) return false;
    for (const auto& n : win) if (n.duration != h || n.velocity != 80) return false;
    auto before = chordPcs(in, ws - 1), arr = arrival(in);
    for (const auto& P : diatonicTriads(in)) {
        if (!shares(P, before) || !shares(P, arr)) continue;
        bool ok = has(P, win.back().pitch) && has(arr, win.back().pitch);
        for (const auto& n : win) ok = ok && has(P, n.pitch);
        if (ok) return true;
    }
    return false;
}

bool rhythmicThinning(const StrategyInput& in, const std::vector<Note>& body, const std::vector<Note>& win) {
    Tick ws = wsOf(in), t1 = endOf(in), h = beatOf(in, barIndex(in, ws)) / 2, t = ws;
    if (!bodyMelodic(in, body) || !legatoLine(win, ws, t1)) return false;
    auto sp = scaleIn(in);
    for (std::size_t j = 0; j < win.size(); ++j) {
        Tick g = (Tick{1} << (j / 2)) * h;
        if (win[j].start != t || win[j].duration != std::min(g, t1 - t) || win[j].velocity != 80) return false;
        if (j > 0 && std::abs(rankOf(sp, win[j].pitch) - rankOf(sp, win[j - 1].pitch)) > 1) return false;
        t += win[j].duration;
    }
    return t == t1;
}

bool motifPickup(const StrategyInput& in, const std::vector<Note>& body, const std::vector<Note>& win) {
    Tick ws = wsOf(in), t1 = endOf(in), h = beatOf(in, barIndex(in, ws)) / 2;
    if (!bodyMelodic(in, body)) return false;
    std::size_t k = win.size();
    if (k < 2 || k > 4 || k > body.size() || win.front().start < ws + h || !legatoLine(win, win.front().start, t1)) return false;
    Tick sum = 0;
    for (std::size_t i = 0; i < k; ++i) {
        if (win[i].duration != body[i].duration || win[i].velocity != 80) return false;
        sum += body[i].duration;
    }
    // k is the largest of 4, 3, 2 that fits with at least a half-beat rest
    if (k < 4 && k < body.size() && sum + body[k].duration <= t1 - ws - h) return false;
    auto sp = scaleIn(in);
    for (std::size_t i = 1; i < k; ++i)
        if (rankOf(sp, win[i].pitch) - rankOf(sp, win[i - 1].pitch) != rankOf(sp, body[i].pitch) - rankOf(sp, body[i - 1].pitch)) return false;
    int root = arrival(in).front(), last = rankOf(sp, win.back().pitch);
    for (int s : {-1, 1}) {
        int r = last - s;
        if (r >= 0 && r < static_cast<int>(sp.size()) && theory::pc(sp[static_cast<std::size_t>(r)]) == theory::pc(root)) return true;
    }
    return false;
}

bool registerSweep(const StrategyInput& in, const std::vector<Note>& body, const std::vector<Note>& win) {
    Tick ws = wsOf(in), t1 = endOf(in), h = beatOf(in, barIndex(in, ws)) / 2;
    if (!bodyMelodic(in, body) || !legatoLine(win, ws, t1)) return false;
    auto sp = scaleIn(in);
    int P = static_cast<int>(sp.size()), M = static_cast<int>((t1 - ws) / h), n = std::min(M, P);
    if (static_cast<int>(win.size()) != n) return false;
    int dir = n > 1 ? rankOf(sp, win[1].pitch) - rankOf(sp, win[0].pitch) : (rankOf(sp, win[0].pitch) == P - 1 ? 1 : -1);
    if (dir != 1 && dir != -1) return false;
    for (int j = 0; j < n; ++j) {
        if (win[static_cast<std::size_t>(j)].velocity != 80) return false;
        if (win[static_cast<std::size_t>(j)].duration != (j == 0 ? (M - n + 1) * h : h)) return false;
        if (j > 0 && rankOf(sp, win[static_cast<std::size_t>(j)].pitch) - rankOf(sp, win[static_cast<std::size_t>(j - 1)].pitch) != dir) return false;
    }
    return rankOf(sp, win.back().pitch) == (dir == 1 ? P - 1 : 0);
}

bool energyRamp(const StrategyInput& in, const std::vector<Note>& body, const std::vector<Note>& win) {
    Tick ws = wsOf(in), t1 = endOf(in), q = beatOf(in, barIndex(in, ws)) / 4;
    if (!bodyMelodic(in, body)) return false;
    int M = static_cast<int>((t1 - ws) / q);
    if (static_cast<int>(win.size()) != M) return false;
    auto sp = scaleIn(in);
    for (int j = 0; j < M; ++j) {
        const Note& n = win[static_cast<std::size_t>(j)];
        if (n.start != ws + j * q || n.duration != q || n.velocity != 60 + (60 * (j + 1)) / M) return false;
        if (j > 0 && rankOf(sp, n.pitch) < rankOf(sp, win[static_cast<std::size_t>(j - 1)].pitch)) return false;
    }
    return true;
}

bool dropout(const StrategyInput& in, const std::vector<Note>& body, const std::vector<Note>& win) {
    auto sp = scaleIn(in);
    int half = static_cast<int>(sp.size()) / 2;
    std::vector<Note> lower, upper;
    for (const auto& n : body) (n.velocity == 72 ? lower : upper).push_back(n);
    for (const auto& n : win) { if (n.velocity != 72) return false; lower.push_back(n); }
    if (!legatoLine(upper, barStart(in, 0), wsOf(in))) return false;
    for (const auto& n : upper) {
        Tick h = beatOf(in, barIndex(in, n.start)) / 2;
        if (n.velocity != 88 || n.duration != h || rankOf(sp, n.pitch) < half) return false;
    }
    if (!legatoLine(lower, barStart(in, 0), endOf(in))) return false;
    for (const auto& n : lower) {
        int b = barIndex(in, n.start);
        Tick beat = beatOf(in, b);
        int r = rankOf(sp, n.pitch);
        if (n.duration != beat || (n.start - barStart(in, b)) % beat != 0 || r < 0 || r >= half) return false;
        // convergence T016: a chord tone of the lower half whenever one exists
        bool any = false;
        for (int k = 0; k < half; ++k) any = any || chordTone(in, n.start, sp[static_cast<std::size_t>(k)]);
        if (any && !chordTone(in, n.start, n.pitch)) return false;
    }
    return true;
}

bool drumFill(const StrategyInput& in, const std::vector<Note>& body, const std::vector<Note>& win) {
    Tick ws = wsOf(in), t1 = endOf(in);
    std::multiset<std::pair<Tick, int>> got;
    for (const auto& n : body) {
        Tick h = beatOf(in, barIndex(in, n.start)) / 2;
        if (n.duration != h) return false;
        if (n.pitch == 42 && n.velocity != 60 && n.velocity != 80) return false;
        if (n.pitch == 36 && n.velocity != 100) return false;
        if (n.pitch == 38 && n.velocity != 90) return false;
        if (n.pitch != 42 && n.pitch != 36 && n.pitch != 38) return false;
        got.insert({n.start, n.pitch});
    }
    std::multiset<std::pair<Tick, int>> want;
    for (int b = 0; b < in.bars - windowBars(in); ++b) {
        Tick beat = beatOf(in, b), h = beat / 2;
        for (Tick t = barStart(in, b); t < barStart(in, b + 1); t += h) {
            want.insert({t, 42});
            if ((t - barStart(in, b)) % beat == 0) want.insert({t, strongAt(in, t) ? 36 : 38});
        }
    }
    if (got != want) return false;
    Tick q = beatOf(in, barIndex(in, ws)) / 4;
    int M = static_cast<int>((t1 - ws) / q);
    if (static_cast<int>(win.size()) != M) return false;
    for (int j = 0; j < M; ++j) {
        const Note& n = win[static_cast<std::size_t>(j)];
        if (n.start != ws + j * q || n.duration != q || n.pitch != kTomKeys[(6 * j) / M] || n.velocity != 70 + (50 * j) / M) return false;
    }
    return true;
}

bool holdsProperty(const std::string& id, const StrategyInput& in, const std::vector<Note>& v) {
    if (!generic(id, in, v).empty()) return false;
    std::vector<Note> body, win;
    if (!split(in, v, body, win)) return false;
    if (id == "tr_pivot_bridge") return pivotBridge(in, body, win);
    if (id == "tr_rhythmic_thinning") return rhythmicThinning(in, body, win);
    if (id == "tr_motif_pickup") return motifPickup(in, body, win);
    if (id == "tr_drum_fill") return drumFill(in, body, win);
    if (id == "tr_dropout") return dropout(in, body, win);
    if (id == "tr_register_sweep") return registerSweep(in, body, win);
    if (id == "tr_energy_ramp") return energyRamp(in, body, win);
    return false;
}

StrategyInput mkInput(Context c, int low = 60, int high = 91, int bars = 8, double window = 1) {
    StrategyInput in; in.ctx = std::move(c); in.role = TrackRole::Lead; in.startBar = 0; in.bars = bars; in.low = low; in.high = high;
    in.params["window_bars"] = window;
    return in;
}
std::vector<NamedInput> validInputs() {
    std::vector<NamedInput> v;
    for (double w : {1.0, 2.0}) {
        std::string s = "_w" + std::to_string(static_cast<int>(w));
        v.push_back({"fixture_dminor_4_4" + s, mkInput(catalogFixtureContext(), 60, 91, 8, w)});
        v.push_back({"emajor_3_4" + s, mkInput(makeContext(4, "major", 3, 4, {"I", "vi", "IV", "V"}), 60, 88, 8, w)});
        v.push_back({"dminor_6_8" + s, mkInput(makeContext(2, "minor", 6, 8, {"i", "iv", "VII", "III"}), 55, 84, 8, w)});
        v.push_back({"narrow_60_72" + s, mkInput(catalogFixtureContext(), 60, 72, 8, w)});
        v.push_back({"gmajor_no_harmony" + s, mkInput(makeContext(7, "major", 4, 4, {}), 55, 84, 8, w)});
    }
    return v;
}
// The drum fill runs with the Drums role (the registry octave-folds pitched roles into the register).
std::vector<Note> runIn(const std::string& id, StrategyInput in, std::uint64_t seed) {
    if (id == "tr_drum_fill") in.role = TrackRole::Drums;
    auto r = GeneratorRegistry::builtin().run(id, in, RandomStream(seed));
    return r.ok() ? r.value() : std::vector<Note>{};
}
std::string err(const std::string& id, StrategyInput in, std::uint64_t seed = 5) {
    if (id == "tr_drum_fill") in.role = TrackRole::Drums;
    auto r = GeneratorRegistry::builtin().run(id, in, RandomStream(seed));
    return r.ok() ? std::string("ok") : r.error().code;
}

}  // namespace

class TestTransitionGeneration : public QObject {
    Q_OBJECT
private slots:
    void windowAndPivotArithmetic();
    void registryContracts();
    void propertiesHoldAcrossSeedsContextsAndWindows();
    void propertyMatrixSeparatesStrategies();
    void typedErrors();
    void contextChordsAreOnlyRead();
    void baselineFingerprintsUnchanged();
};

void TestTransitionGeneration::windowAndPivotArithmetic() {
    auto in = mkInput(catalogFixtureContext(), 60, 91, 8, 1);
    QCOMPARE(tr::windowStart(in).value(), Tick(7 * 1920));
    in.params["window_bars"] = 2;
    QCOMPARE(tr::windowStart(in).value(), Tick(6 * 1920));
    in.params["window_bars"] = 4;
    QCOMPARE(tr::windowStart(in).value(), Tick(4 * 1920));
    auto in34 = mkInput(makeContext(4, "major", 3, 4, {"I"}), 60, 88, 8, 2);
    QCOMPARE(tr::windowStart(in34).value(), Tick(6 * 1440));
    auto in68 = mkInput(makeContext(2, "minor", 6, 8, {"i"}), 55, 84, 8, 1);
    QCOMPARE(tr::windowStart(in68).value(), Tick(7 * 1440));
    in.params.erase("window_bars");  // default 1
    QCOMPARE(tr::windowStart(in).value(), Tick(7 * 1920));
    // arrival: no chord at the boundary of the 8-bar fixture -> D minor tonic triad D F A
    QCOMPARE(tr::arrivalChord(in), (std::vector<int>{2, 5, 9}));
    // pivots for III (F A C, bar 6 just before the window) -> i (D F A): triads sharing a tone with both
    // D minor natural triads: i DFA, ii EGBb, III FAC, iv GBbD, v ACE, VI BbDF, VII CEG -> i, III, v, VI
    auto piv = tr::pivotTriads(in, Tick(7 * 1920));
    std::set<std::vector<int>> got;
    for (auto t : piv) { std::sort(t.begin(), t.end()); got.insert(t); }
    std::set<std::vector<int>> want = {{2, 5, 9}, {0, 5, 9}, {0, 4, 9}, {2, 5, 10}};  // i, III, v, VI
    // window of two bars: bar 5 (VI, Bb D F) before it -> triads sharing with Bb D F and D F A
    QCOMPARE(tr::pivotTriads(in, Tick(6 * 1920)).size(), std::size_t(4));  // i, III, iv, VI
    QCOMPARE(got, want);
    // independent enumeration agrees
    std::set<std::vector<int>> indep;
    for (auto t : diatonicTriads(in))
        if (shares(t, chordPcs(in, Tick(7 * 1920) - 1)) && shares(t, arrival(in))) { std::sort(t.begin(), t.end()); indep.insert(t); }
    QCOMPARE(got, indep);
}

void TestTransitionGeneration::registryContracts() {
    for (const auto& id : kIds) {
        auto info = GeneratorRegistry::builtin().info(id);
        QVERIFY2(info.ok(), id.c_str());
        QCOMPARE(info.value().category, std::string("transition"));
        QCOMPARE(info.value().version, 1);
        QVERIFY(info.value().roles.front() == (id == "tr_drum_fill" ? TrackRole::Drums : TrackRole::Lead));
        QCOMPARE(info.value().params.size(), std::size_t(1));
        const auto& p = info.value().params.front();
        QVERIFY(p.name == "window_bars" && p.min == 1 && p.max == 4 && p.def == 1);
        QVERIFY(info.value().provenance.find("original implementation") != std::string::npos);
    }
}

void TestTransitionGeneration::propertiesHoldAcrossSeedsContextsAndWindows() {
    for (const auto& ni : validInputs())
        for (const auto& id : kIds) {
            std::set<std::string> fps;
            for (std::uint64_t seed = 1; seed <= 5; ++seed) {
                auto v = runIn(id, ni.in, seed);
                auto g = generic(id, ni.in, v);
                QVERIFY2(g.empty(), (id + " @ " + ni.name + " seed " + std::to_string(seed) + ": " + g).c_str());
                QVERIFY2(holdsProperty(id, ni.in, v), (id + " property fails @ " + ni.name + " seed " + std::to_string(seed)).c_str());
                QCOMPARE(runIn(id, ni.in, seed), v);
                fps.insert(catalogFingerprint(v));
            }
            QVERIFY2(fps.size() >= 2, (id + " @ " + ni.name + " seed variety").c_str());
        }
}

void TestTransitionGeneration::propertyMatrixSeparatesStrategies() {
    std::vector<std::string> others = kIds;
    others.insert(others.end(), kExisting.begin(), kExisting.end());
    for (const auto& id : kIds)
        for (const auto& o : others) {
            if (o == id) continue;
            int holds = 0, total = 0;
            for (const auto& ni : validInputs())
                for (std::uint64_t seed = 1; seed <= 5; ++seed, ++total) holds += holdsProperty(id, ni.in, runIn(o, ni.in, seed)) ? 1 : 0;
            QVERIFY2(holds < total, (id + " property also holds for " + o).c_str());
        }
}

void TestTransitionGeneration::typedErrors() {
    for (const auto& id : kIds) {
        QCOMPARE(err(id, mkInput(catalogFixtureContext(), 60, 91, 8, 1.5)), std::string("transition.infeasible"));   // not an integer
        QCOMPARE(err(id, mkInput(catalogFixtureContext(), 60, 91, 4, 4)), std::string("transition.infeasible"));     // no body bar
        QCOMPARE(err(id, mkInput(catalogFixtureContext(), 60, 91, 8, 4)), std::string("ok"));
        QCOMPARE(err(id, mkInput(makeContext(2, "minor", 1, 4, {"i"}), 60, 91)), std::string("transition.infeasible"));  // 1 beat per bar
        QCOMPARE(err(id, mkInput(catalogFixtureContext(), 60, 91, 1025)), std::string("transition.budget"));          // 8200 steps
        QCOMPARE(err(id, mkInput(catalogFixtureContext(), 60, 72, 2)), std::string("ok"));
        QCOMPARE(err(id, mkInput(catalogFixtureContext(), 60, 71)), std::string(id == "tr_drum_fill" ? "ok" : "transition.infeasible"));  // span 11
    }
    // pickup in 2/4: a one-bar window has four half beats; when the first two body notes last 2 h each no pickup fits
    std::set<std::string> codes;
    for (std::uint64_t seed = 1; seed <= 40; ++seed) codes.insert(err("tr_motif_pickup", mkInput(makeContext(2, "minor", 2, 4, {"i"}), 60, 91), seed));
    QVERIFY(codes == (std::set<std::string>{"ok", "transition.infeasible"}));
    RandomStream rng(1);
    auto u = tr::transitionStrategy("tr_unknown", validInputs().front().in, rng);
    QVERIFY(!u.ok() && u.error().code == "transition.unknown_strategy");
    // FR-010: chords whose tones all lie outside C major share no tone with any triad of the key: no pivot exists.
    auto outside = mkInput(makeContext(0, "major", 4, 4, {"I"}), 60, 91);
    RandomStream r1(1), r2(1);
    QVERIFY(tr::transitionStrategy("tr_pivot_bridge", outside, r1).ok());
    for (auto& c : outside.ctx.chords) c.pitchClasses = {1, 3, 6};
    const auto none = tr::transitionStrategy("tr_pivot_bridge", outside, r2);
    QVERIFY(!none.ok() && none.error().code == "transition.infeasible" && none.error().message.find("pivot") != std::string::npos);
}

void TestTransitionGeneration::contextChordsAreOnlyRead() {
    auto in = validInputs().front().in;
    in.params.clear();  // direct calls use the default window
    for (auto& c : in.ctx.chords) c.locked = true;
    auto before = in.ctx.chords;
    for (const auto& id : kIds) {
        RandomStream rng(3);
        QVERIFY(tr::transitionStrategy(id, in, rng).ok());
        QCOMPARE(in.ctx.chords, before);
    }
}

void TestTransitionGeneration::baselineFingerprintsUnchanged() { verifyBaselineFingerprints(); }

MG_QTEST_GUILESS_MAIN(test_transition_generation, TestTransitionGeneration)
#include "test_transition_generation.moc"
