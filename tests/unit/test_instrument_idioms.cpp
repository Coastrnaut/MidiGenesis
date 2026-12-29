// MG-247 acceptance: five instrument-idiom strategies whose practical constraints (hand span and order, divisi
// spacing, guitar fingering, breath rests, call/response rhythm and register) are checked exactly from the notes over
// 5 seeds x 5 contexts; each property fails for the other four and six named existing strategies. Ranges, tuning and
// the fingering check are verified by hand; typed errors, read-only locked chords and the frozen baseline are checked.
// Written before the implementation.
#include "mg_test_main.h"
#include <QtTest>

#include <algorithm>
#include <map>
#include <set>

#include "midigenesis/generators/instrument_idioms.h"
#include "strategy_test_support.h"

using namespace mg;
using namespace mg::gen;
using namespace mgtest;
namespace ii = mg::gen::ii;

namespace {

const std::vector<std::string> kIds = {"ii_piano_hands", "ii_string_divisi", "ii_guitar_voicing", "ii_wind_breath",
                                       "ii_brass_call_response"};
const std::vector<std::string> kExisting = {"comp_block", "vl_spacing_targets", "at_stride", "call_response",
                                            "contour_arch", "ot_antiphonal"};

struct Reg { int low; int high; };
// Independent copy of the documented ranges.
Reg instrument(const std::string& id) {
    if (id == "ii_piano_hands") return {21, 108};
    if (id == "ii_string_divisi") return {55, 103};
    if (id == "ii_guitar_voicing") return {40, 76};
    return {0, 127};
}
Reg effective(const std::string& id, const StrategyInput& in) {
    auto r = instrument(id);
    return {std::max(in.low, r.low), std::min(in.high, r.high)};
}
std::vector<int> scaleIn(const StrategyInput& in) {
    std::vector<int> v;
    for (int p = in.low; p <= in.high; ++p) if (inScale(in, p)) v.push_back(p);
    return v;
}
int rankOf(const std::vector<int>& sp, int p) { auto it = std::find(sp.begin(), sp.end(), p); return it == sp.end() ? -1 : static_cast<int>(it - sp.begin()); }
Tick barStart(const StrategyInput& in, int b) { return in.ctx.barTick(in.startBar + b); }
Tick beatOf(const StrategyInput& in, int b) { return in.ctx.timeMap.ticksPerBeat(in.startBar + b); }
int barIndex(const StrategyInput& in, Tick t) { return in.ctx.timeMap.tickToBar(t).bar - in.startBar; }
std::size_t totalBeats(const StrategyInput& in) {
    std::size_t n = 0;
    for (int b = 0; b < in.bars; ++b) n += static_cast<std::size_t>((barStart(in, b + 1) - barStart(in, b)) / beatOf(in, b));
    return n;
}

// Independent fingering check: sorted distinct pitches on strictly increasing strings, frets 0..12, fretted span <= 3.
const int kOpen[6] = {40, 45, 50, 55, 59, 64};
bool fingerRec(const std::vector<int>& p, std::size_t i, int s0, int lo, int hi) {
    if (i == p.size()) return hi < 0 || hi - lo <= 3;
    for (int s = s0; s < 6; ++s) {
        int f = p[i] - kOpen[s];
        if (f < 0 || f > 12) continue;
        int nlo = lo, nhi = hi;
        if (f > 0) { nlo = std::min(lo, f); nhi = std::max(hi, f); }
        if (fingerRec(p, i + 1, s + 1, nlo, nhi)) return true;
    }
    return false;
}
bool fingerOk(std::vector<int> p) {
    std::sort(p.begin(), p.end());
    if (std::adjacent_find(p.begin(), p.end()) != p.end() || p.size() > 6) return false;
    return fingerRec(p, 0, 0, 100, -1);
}

std::string generic(const std::string& id, const StrategyInput& in, const std::vector<Note>& v) {
    if (v.empty()) return "no notes";
    auto e = effective(id, in);
    Tick t0 = barStart(in, 0), t1 = barStart(in, in.bars);
    for (const auto& n : v) {
        if (n.duration <= 0 || n.start < t0 || n.end() > t1) return "outside span";
        if (n.pitch < e.low || n.pitch > e.high) return "outside effective register " + std::to_string(n.pitch);
        if (!inScale(in, n.pitch)) return "non-diatonic " + std::to_string(n.pitch);
        if (n.velocity < 1 || n.velocity > 127) return "velocity";
    }
    return {};
}

// Onset groups on every beat, each note lasting one beat; empty map when the block rhythm is violated.
std::map<Tick, std::vector<Note>> beatBlocks(const StrategyInput& in, const std::vector<Note>& v) {
    std::map<Tick, std::vector<Note>> g;
    for (const auto& n : v) {
        int b = barIndex(in, n.start);
        Tick beat = beatOf(in, b);
        if ((n.start - barStart(in, b)) % beat != 0 || n.duration != beat) return {};
        g[n.start].push_back(n);
    }
    if (g.size() != totalBeats(in)) return {};
    return g;
}

bool pianoHands(const StrategyInput& in, const std::vector<Note>& v) {
    if (!generic("ii_piano_hands", in, v).empty()) return false;
    auto g = beatBlocks(in, v);
    if (g.empty()) return false;
    for (const auto& [t, ns] : g) {
        std::vector<int> lh, rh;
        for (const auto& n : ns) {
            if (!chordTone(in, t, n.pitch)) return false;
            if (n.velocity == 70) lh.push_back(n.pitch);
            else if (n.velocity == 88) rh.push_back(n.pitch);
            else return false;
        }
        if (lh.empty() || lh.size() > 2 || rh.empty() || rh.size() > 3) return false;
        auto [l0, l1] = std::minmax_element(lh.begin(), lh.end());
        auto [r0, r1] = std::minmax_element(rh.begin(), rh.end());
        if (*l1 - *l0 > 12 || *r1 - *r0 > 12 || *l1 >= *r0) return false;
    }
    return true;
}

bool stringDivisi(const StrategyInput& in, const std::vector<Note>& v) {
    if (!generic("ii_string_divisi", in, v).empty()) return false;
    auto g = beatBlocks(in, v);
    if (g.empty()) return false;
    auto e = effective("ii_string_divisi", in);
    auto sp = scaleIn(in);
    std::map<int, std::size_t> perBar;
    int prevTop = -1;
    for (const auto& [t, ns] : g) {
        std::vector<int> p;
        for (const auto& n : ns) { if (n.velocity != 84) return false; p.push_back(n.pitch); }
        std::sort(p.rbegin(), p.rend());
        if (p.size() < 1 || p.size() > 3) return false;
        int b = barIndex(in, t);
        if (perBar.count(b) && perBar[b] != p.size()) return false;
        perBar[b] = p.size();
        for (std::size_t i = 1; i < p.size(); ++i) if (p[i - 1] - p[i] < 3 || p[i - 1] - p[i] > 12) return false;
        // FR-003: a lower part (part i + 1 of k) is the highest chord tone of its window, else the highest scale pitch there.
        for (std::size_t i = 1; i < p.size(); ++i) {
            const int lo = std::max(e.low + 6 * static_cast<int>(p.size() - i - 1), p[i - 1] - 12);
            int scalePitch = -1, tone = -1;
            for (int q = lo; q <= p[i - 1] - 3; ++q) {
                if (!inScale(in, q)) continue;
                scalePitch = q;
                if (chordTone(in, t, q)) tone = q;
            }
            if (p[i] != (tone >= 0 ? tone : scalePitch)) return false;
        }
        if (p[0] < e.low + 12) return false;
        if (prevTop >= 0 && std::abs(rankOf(sp, p[0]) - rankOf(sp, prevTop)) > 1) return false;
        prevTop = p[0];
    }
    return true;
}

bool guitarVoicing(const StrategyInput& in, const std::vector<Note>& v) {
    if (!generic("ii_guitar_voicing", in, v).empty()) return false;
    auto g = beatBlocks(in, v);
    if (g.empty()) return false;
    for (const auto& [t, ns] : g) {
        std::vector<int> p;
        for (const auto& n : ns) { if (n.velocity != 80 || !chordTone(in, t, n.pitch)) return false; p.push_back(n.pitch); }
        if (p.size() < 3 || !fingerOk(p)) return false;
    }
    return true;
}

std::vector<Note> byStart(std::vector<Note> v) {
    std::stable_sort(v.begin(), v.end(), [](const Note& a, const Note& b) { return a.start != b.start ? a.start < b.start : a.pitch < b.pitch; });
    return v;
}

bool windBreath(const StrategyInput& in, const std::vector<Note>& raw) {
    if (!generic("ii_wind_breath", in, raw).empty()) return false;
    auto v = byStart(raw);
    Tick h = beatOf(in, 0) / 2, t0 = barStart(in, 0), t1 = barStart(in, in.bars);
    if (v.front().start != t0) return false;
    Tick runStart = t0;
    for (std::size_t i = 0; i < v.size(); ++i) {
        const Note& n = v[i];
        if ((n.start - t0) % h != 0 || n.duration % h != 0) return false;
        bool last = i + 1 == v.size();
        Tick gap = last ? t1 - n.end() : v[i + 1].start - n.end();
        if (gap != 0 && gap != h) return false;
        if (n.velocity != (gap == h ? 72 : 84)) return false;
        if (!last && gap == 0 && std::abs(v[i + 1].pitch - n.pitch) > 7) return false;
        if (n.end() - runStart > 16 * h) return false;
        if (gap == h && !last) runStart = v[i + 1].start;
    }
    return true;
}

bool brassCallResponse(const StrategyInput& in, const std::vector<Note>& raw) {
    if (!generic("ii_brass_call_response", in, raw).empty()) return false;
    auto v = byStart(raw);
    auto sp = scaleIn(in);
    int half = static_cast<int>(sp.size()) / 2;
    std::vector<std::vector<Note>> bars(static_cast<std::size_t>(in.bars));
    for (const auto& n : v) bars[static_cast<std::size_t>(barIndex(in, n.start))].push_back(n);
    for (int b = 0; b < in.bars; ++b) {
        const auto& ns = bars[static_cast<std::size_t>(b)];
        if (ns.empty()) return false;
        Tick bs = barStart(in, b), h = beatOf(in, b) / 2, expect = bs;
        bool call = b % 2 == 0;
        for (const auto& n : ns) {
            int r = rankOf(sp, n.pitch);
            if (n.start != expect || n.velocity != (call ? 100 : 80) || (call ? r < half : r >= half)) return false;
            expect = n.end();
        }
        if (expect != barStart(in, b + 1) - h) return false;
        if (!call) {
            const auto& c = bars[static_cast<std::size_t>(b - 1)];
            if (c.size() != ns.size()) return false;
            int minCall = 128, maxResp = -1;
            for (std::size_t i = 0; i < ns.size(); ++i) {
                if (ns[i].start - bs != c[i].start - barStart(in, b - 1) || ns[i].duration != c[i].duration) return false;
                minCall = std::min(minCall, c[i].pitch);
                maxResp = std::max(maxResp, ns[i].pitch);
            }
            if (maxResp >= minCall) return false;
        }
    }
    return true;
}

bool holdsProperty(const std::string& id, const StrategyInput& in, const std::vector<Note>& v) {
    if (id == "ii_piano_hands") return pianoHands(in, v);
    if (id == "ii_string_divisi") return stringDivisi(in, v);
    if (id == "ii_guitar_voicing") return guitarVoicing(in, v);
    if (id == "ii_wind_breath") return windBreath(in, v);
    if (id == "ii_brass_call_response") return brassCallResponse(in, v);
    return false;
}

StrategyInput mkInput(Context c, int low = 48, int high = 84, int bars = 8) {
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

class TestInstrumentIdioms : public QObject {
    Q_OBJECT
private slots:
    void rangesTuningAndFingering();
    void registryContracts();
    void propertiesHoldAcrossSeedsAndContexts();
    void propertyMatrixSeparatesStrategies();
    void typedErrors();
    void pianoInversionException();
    void contextChordsAreOnlyRead();
    void baselineFingerprintsUnchanged();
};

void TestInstrumentIdioms::rangesTuningAndFingering() {
    for (const auto& id : kIds) {
        auto r = ii::instrumentRange(id);
        QCOMPARE(r.low, instrument(id).low);
        QCOMPARE(r.high, instrument(id).high);
    }
    for (int s = 0; s < 6; ++s) QCOMPARE(ii::kGuitarOpen[s], kOpen[s]);
    QVERIFY(ii::fingerable({41, 47, 52}));   // frets 1, 2, 2 on E, A, D
    QVERIFY(ii::fingerable({40, 55, 64}));   // open E, G, E
    QVERIFY(ii::fingerable({62, 65, 69}));   // G7 B6 E5 / D12 G10 B10 ...
    QVERIFY(!ii::fingerable({40, 41}));      // 41 only on the low E string
    QVERIFY(!ii::fingerable({41, 58, 71}));  // fretted span > 3 for every assignment
    QVERIFY(!ii::fingerable({77}));          // above fret 12 of the high E string
    QVERIFY(fingerOk({41, 47, 52}) && fingerOk({40, 55, 64}) && fingerOk({62, 65, 69}));
    QVERIFY(!fingerOk({40, 41}) && !fingerOk({41, 58, 71}) && !fingerOk({77}));
    // exhaustive agreement with the independent check on all 3-note sets in 40..60
    for (int a = 40; a <= 60; ++a)
        for (int b = a + 1; b <= 60; ++b)
            for (int c = b + 1; c <= 60; ++c) QCOMPARE(ii::fingerable({a, b, c}), fingerOk({a, b, c}));
}

void TestInstrumentIdioms::registryContracts() {
    const std::map<std::string, TrackRole> roles = {{"ii_piano_hands", TrackRole::Piano}, {"ii_string_divisi", TrackRole::Strings},
                                                    {"ii_guitar_voicing", TrackRole::Guitar}, {"ii_wind_breath", TrackRole::Winds},
                                                    {"ii_brass_call_response", TrackRole::Brass}};
    for (const auto& id : kIds) {
        auto info = GeneratorRegistry::builtin().info(id);
        QVERIFY2(info.ok(), id.c_str());
        QCOMPARE(info.value().category, std::string("idiom"));
        QCOMPARE(info.value().version, 1);
        QVERIFY(info.value().roles.front() == roles.at(id));
        QVERIFY(info.value().params.empty());
        QVERIFY(info.value().provenance.find("original implementation") != std::string::npos);
    }
}

void TestInstrumentIdioms::propertiesHoldAcrossSeedsAndContexts() {
    for (const auto& ni : validInputs())
        for (const auto& id : kIds) {
            std::set<std::string> fps;
            for (std::uint64_t seed = 1; seed <= 5; ++seed) {
                auto v = run(id, ni.in, seed);
                auto g = generic(id, ni.in, v);
                QVERIFY2(g.empty(), (id + " @ " + ni.name + " seed " + std::to_string(seed) + ": " + g).c_str());
                QVERIFY2(holdsProperty(id, ni.in, v), (id + " property fails @ " + ni.name + " seed " + std::to_string(seed)).c_str());
                QCOMPARE(run(id, ni.in, seed), v);
                fps.insert(catalogFingerprint(v));
            }
            QVERIFY2(fps.size() >= 2, (id + " @ " + ni.name + " seed variety").c_str());
        }
}

void TestInstrumentIdioms::propertyMatrixSeparatesStrategies() {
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

void TestInstrumentIdioms::typedErrors() {
    for (const auto& id : kIds) {
        QCOMPARE(err(id, mkInput(catalogFixtureContext(), 60, 71)), std::string("idiom.infeasible"));               // span 11
        QCOMPARE(err(id, mkInput(makeContext(2, "minor", 1, 4, {"i"}), 55, 84)), std::string("idiom.infeasible"));  // 1 beat per bar
        QCOMPARE(err(id, mkInput(catalogFixtureContext(), 48, 84, 1025)), std::string("idiom.budget"));             // 8200 steps
        QCOMPARE(err(id, mkInput(catalogFixtureContext(), 60, 72, 4)), std::string("ok"));
    }
    QCOMPARE(err("ii_guitar_voicing", mkInput(catalogFixtureContext(), 70, 84)), std::string("idiom.infeasible"));  // E = 70-76
    QCOMPARE(err("ii_wind_breath", mkInput(catalogFixtureContext(), 70, 84)), std::string("ok"));
    QCOMPARE(err("ii_string_divisi", mkInput(catalogFixtureContext(), 40, 66)), std::string("idiom.infeasible"));   // E = 55-66
    // D minor, [61, 73]: no scale pitch in [73, 73] for the divisi top part
    QCOMPARE(err("ii_string_divisi", mkInput(catalogFixtureContext(), 61, 73)), std::string("idiom.infeasible"));
    // a chord with a single pitch class has no three-note guitar voicing
    auto c = catalogFixtureContext();
    c.chords[0].pitchClasses = {1};
    QCOMPARE(err("ii_guitar_voicing", mkInput(c, 48, 76)), std::string("idiom.infeasible"));
    // Convergence T018: bars of different lengths (4/4 then 3/4) cannot repeat call rhythms
    auto mixed = makeContext(2, "minor", 4, 4, {"i", "VI", "III", "VII"});
    mixed.timeMap.setMeter(1, 3, 4);
    QCOMPARE(err("ii_brass_call_response", mkInput(mixed, 55, 84)), std::string("idiom.infeasible"));
    QCOMPARE(err("ii_wind_breath", mkInput(mixed, 55, 84)), std::string("ok"));
    RandomStream rng(1);
    auto u = ii::instrumentIdiomStrategy("ii_unknown", validInputs().front().in, rng);
    QVERIFY(!u.ok() && u.error().code == "idiom.unknown_strategy");
}

void TestInstrumentIdioms::pianoInversionException() {
    // Convergence T017: E major tonic chord, register 53-65: the only root-position bass (E 64) has no chord tone
    // above it inside the register, so the bass is the lowest chord tone (G# 56) - an inversion.
    auto in = mkInput(makeContext(4, "major", 4, 4, {"I"}), 53, 65, 1);
    for (std::uint64_t seed = 1; seed <= 5; ++seed) {
        auto v = run("ii_piano_hands", in, seed);
        QVERIFY(pianoHands(in, v));
        for (const auto& n : v)
            if (n.velocity == 70) QVERIFY(theory::pc(n.pitch) != 4);  // no left-hand note on the root E
        int lowest = 128;
        for (const auto& n : v) lowest = std::min(lowest, n.pitch);
        QCOMPARE(lowest, 56);
    }
}

void TestInstrumentIdioms::contextChordsAreOnlyRead() {
    auto in = validInputs().front().in;
    for (auto& c : in.ctx.chords) c.locked = true;
    auto before = in.ctx.chords;
    for (const auto& id : kIds) {
        RandomStream rng(3);
        QVERIFY(ii::instrumentIdiomStrategy(id, in, rng).ok());
        QCOMPARE(in.ctx.chords, before);
    }
}

void TestInstrumentIdioms::baselineFingerprintsUnchanged() { verifyBaselineFingerprints(); }

MG_QTEST_GUILESS_MAIN(test_instrument_idioms, TestInstrumentIdioms)
#include "test_instrument_idioms.moc"
