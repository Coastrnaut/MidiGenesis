// MG-234 acceptance: six bass-interaction strategies with exact chord and pulse constraints. Every property is read
// from the notes and the context only (chord roots and pitch classes, beats), is written here independently of the
// generator code, must hold for its strategy over seeds and metres, and must fail for the other five strategies and
// for comparable existing bass strategies. The guide lead is re-derived here from the spec text.
// Written before the implementation (red phase).
#include "mg_test_main.h"
#include <QtTest>

#include <algorithm>
#include <functional>
#include <map>
#include <set>

#include "midigenesis/generators/bass_interaction.h"
#include "strategy_test_support.h"

using namespace mg;
using namespace mg::gen;
using namespace mgtest;
namespace bi = mg::gen::bassint;

namespace {

const std::vector<std::string> kIds = {"bi_contrary_to_lead", "bi_syncopated_anticipation", "bi_chromatic_walk",
                                       "bi_delayed_root", "bi_pedal_to_walking", "bi_call_response"};
const std::vector<std::string> kExisting = {"bass_walking", "bass_pedal", "bass_syncopated", "bass_root_fifth", "tresillo_bass"};

int pcOf(int p) { return ((p % 12) + 12) % 12; }
int sgn(int x) { return (x > 0) - (x < 0); }
Tick beatOf(const StrategyInput& in) { return in.ctx.timeMap.ticksPerBeat(in.startBar); }
Tick halfOf(const StrategyInput& in) { return beatOf(in) / 2; }
Tick barStart(const StrategyInput& in, int b) { return in.ctx.barTick(in.startBar + b); }
Tick barLen(const StrategyInput& in) { return barStart(in, 1) - barStart(in, 0); }
int beatsPerBar(const StrategyInput& in) { return static_cast<int>(barLen(in) / beatOf(in)); }
Tick spanEnd(const StrategyInput& in) { return barStart(in, in.bars); }
int rootAt(const StrategyInput& in, Tick t) { const ChordEvent* c = in.ctx.chordAt(t); return c ? pcOf(c->root) : pcOf(in.ctx.key.tonic); }
bool isChordTone(const StrategyInput& in, Tick t, int p) { return chordTone(in, t, p); }
std::vector<Note> inBar(const StrategyInput& in, const std::vector<Note>& v, int b) {
    std::vector<Note> o;
    for (const auto& n : v) if (n.start >= barStart(in, b) && n.start < barStart(in, b + 1)) o.push_back(n);
    return o;
}

// Generic rules (FR-001) for the registered strategies.
std::string genericViolation(const StrategyInput& in, const std::vector<Note>& v) {
    if (v.empty()) return "no notes";
    Tick t0 = barStart(in, 0), t1 = spanEnd(in), h = halfOf(in), prevEnd = t0;
    for (const auto& n : v) {
        if (n.duration <= 0 || n.start < t0 || n.end() > t1) return "outside span";
        if (n.pitch < in.low || n.pitch > in.high) return "outside register " + std::to_string(n.pitch);
        if (n.start < prevEnd) return "overlap at " + std::to_string(n.start);
        if ((n.start - t0) % h != 0) return "off the half-beat grid";
        if (n.velocity < 1 || n.velocity > 127) return "velocity";
        prevEnd = n.end();
    }
    return {};
}

// Guide lead re-derived from FR-003: one note per beat in 67..84, first the lowest chord tone >= 72, then up while
// floor(j / 3) is even and down otherwise, reversing for that step when no chord tone exists in that direction.
std::vector<Note> refLead(const StrategyInput& in) {
    std::vector<Note> v;
    Tick beat = beatOf(in);
    int j = 0, prev = 0;
    for (Tick t = barStart(in, 0); t < spanEnd(in); t += beat, ++j) {
        std::vector<int> c;
        for (int p = 67; p <= 84; ++p) if (isChordTone(in, t, p)) c.push_back(p);
        int p = -1;
        if (j == 0) { for (int x : c) if (x >= 72) { p = x; break; } }
        else {
            bool up = (j / 3) % 2 == 0;
            auto above = [&] { for (int x : c) if (x > prev) return x; return -1; };
            auto below = [&] { int r = -1; for (int x : c) if (x < prev) r = x; return r; };
            p = up ? above() : below();
            if (p < 0) p = up ? below() : above();
        }
        v.push_back({0, t, beat, p, 90});
        prev = p;
    }
    return v;
}

// Contrary rule against a lead (per move), returning {ok, contrary moves, moves}.
struct ContraryResult { bool ok = false; int contrary = 0, moves = 0; };
ContraryResult contraryCheck(const StrategyInput& in, const std::vector<Note>& lead, const std::vector<Note>& bass) {
    ContraryResult r;
    std::vector<Note> L;
    for (const auto& n : lead) if (n.start >= barStart(in, 0) && n.start < spanEnd(in)) L.push_back(n);
    if (L.size() != bass.size() || L.empty()) return r;
    for (std::size_t i = 0; i < L.size(); ++i) {
        if (bass[i].start != L[i].start) return r;
        if (bass[i].pitch < in.low || bass[i].pitch > in.high || !isChordTone(in, bass[i].start, bass[i].pitch)) return r;
        if (i > 0 && bass[i].start < bass[i - 1].end()) return r;
        if (i == 0) continue;
        int dl = sgn(L[i].pitch - L[i - 1].pitch);
        if (dl == 0) continue;
        ++r.moves;
        int db = sgn(bass[i].pitch - bass[i - 1].pitch);
        if (db == -dl) { ++r.contrary; continue; }
        for (int p = in.low; p <= in.high; ++p) {  // exception only if no contrary chord tone within an octave
            int d = (p - bass[i - 1].pitch) * -dl;
            if (d > 0 && d <= 12 && isChordTone(in, bass[i].start, p)) return r;
        }
    }
    r.ok = true;
    return r;
}

using Prop = std::function<bool(const StrategyInput&, const std::vector<Note>&)>;
std::map<std::string, Prop> properties() {
    std::map<std::string, Prop> m;
    m["bi_contrary_to_lead"] = [](const StrategyInput& in, const std::vector<Note>& v) {
        auto r = contraryCheck(in, refLead(in), v);
        return r.ok && r.moves > 0 && 4 * r.contrary >= 3 * r.moves;
    };
    m["bi_syncopated_anticipation"] = [](const StrategyInput& in, const std::vector<Note>& v) {
        Tick t0 = barStart(in, 0), h = halfOf(in), beat = beatOf(in);
        bool down0 = false;
        std::set<Tick> anticipations;
        for (int b = 1; b < in.bars; ++b) {
            Tick bs = barStart(in, b);
            bool found = false;
            for (const auto& n : v) {
                if (n.start == bs) return false;
                if (n.start == bs - h && pcOf(n.pitch) == rootAt(in, bs) && n.end() == bs + beat) found = true;
            }
            if (!found) return false;
            anticipations.insert(bs - h);
        }
        for (const auto& n : v) {
            if (n.start == t0) { if (pcOf(n.pitch) != rootAt(in, t0)) return false; down0 = true; continue; }
            if (((n.start - t0) / h) % 2 != 1) return false;  // syncopated: odd half-beats only
            if (anticipations.count(n.start)) continue;
            if (n.duration != h || !isChordTone(in, n.start, n.pitch)) return false;
        }
        for (int b = 0; b < in.bars; ++b) {  // fills: 1..min(3, free off-beat slots) per bar
            const Tick bs = barStart(in, b);
            const Tick limit = (b + 1 < in.bars) ? (barLen(in) - h) : barLen(in);
            int nSlots = 0, fills = 0;
            for (Tick k = 1; (k + 1) * h <= limit; k += 2) {
                if (k * h >= beat) ++nSlots;
            }
            for (const auto& n : v) {
                if (n.start >= bs + beat && n.start + h <= bs + limit && anticipations.count(n.start) == 0) ++fills;
            }
            const bool okFills = (nSlots == 0) ? (fills == 0) : (fills >= 1 && fills <= std::min(3, nSlots));
            if (!okFills) return false;
        }
        return down0;
    };
    m["bi_chromatic_walk"] = [](const StrategyInput& in, const std::vector<Note>& v) {
        int nb = beatsPerBar(in);
        Tick beat = beatOf(in);
        if (v.size() != static_cast<std::size_t>(in.bars * nb)) return false;
        for (std::size_t i = 0; i < v.size(); ++i) if (v[i].start != barStart(in, 0) + static_cast<Tick>(i) * beat) return false;
        for (int b = 0; b < in.bars; ++b) {
            auto bar = inBar(in, v, b);
            if (pcOf(bar[0].pitch) != rootAt(in, bar[0].start)) return false;
            if (nb >= 3) for (int k = 1; k < nb - 2; ++k) if (!isChordTone(in, bar[static_cast<std::size_t>(k)].start, bar[static_cast<std::size_t>(k)].pitch)) return false;
            if (b + 1 >= in.bars) continue;
            int T = inBar(in, v, b + 1)[0].pitch;
            int d1 = bar[static_cast<std::size_t>(nb - 1)].pitch - T;
            if (d1 != 1 && d1 != -1) return false;
            if (nb >= 3 && bar[static_cast<std::size_t>(nb - 2)].pitch - T != 2 * d1) return false;
        }
        return true;
    };
    m["bi_delayed_root"] = [](const StrategyInput& in, const std::vector<Note>& v) {
        int nb = beatsPerBar(in);
        Tick beat = beatOf(in);
        for (int b = 0; b < in.bars; ++b) {
            auto bar = inBar(in, v, b);
            Tick bs = barStart(in, b);
            if (bar.size() != 2 || bar[0].start != bs) return false;
            if (pcOf(bar[0].pitch) == rootAt(in, bs) || !isChordTone(in, bs, bar[0].pitch)) return false;
            Tick off = bar[1].start - bs;
            if (off % beat != 0 || off < beat || off > (nb / 2) * beat) return false;
            if (pcOf(bar[1].pitch) != rootAt(in, bar[1].start) || bar[1].end() != barStart(in, b + 1) || bar[0].end() != bar[1].start) return false;
        }
        return true;
    };
    m["bi_pedal_to_walking"] = [](const StrategyInput& in, const std::vector<Note>& v) {
        int P = in.bars / 2;
        Tick split = barStart(in, P), beat = beatOf(in);
        std::vector<Note> ped, walk;
        for (const auto& n : v) (n.start < split ? ped : walk).push_back(n);
        if (ped.empty() || walk.empty() || ped[0].start != barStart(in, 0)) return false;
        Tick u = ped.size() > 1 ? ped[1].start - ped[0].start : 0;
        if (u != beat && u != beat / 2) return false;
        if (ped.size() != static_cast<std::size_t>((split - barStart(in, 0)) / u)) return false;
        for (std::size_t i = 0; i < ped.size(); ++i)
            if (ped[i].pitch != ped[0].pitch || pcOf(ped[i].pitch) != pcOf(in.ctx.key.tonic) || ped[i].start != barStart(in, 0) + static_cast<Tick>(i) * u) return false;
        if (walk.size() != static_cast<std::size_t>((spanEnd(in) - split) / beat)) return false;
        for (std::size_t i = 0; i < walk.size(); ++i) {
            if (walk[i].start != split + static_cast<Tick>(i) * beat) return false;
            bool downbeat = (walk[i].start - barStart(in, 0)) % barLen(in) == 0;
            if (downbeat ? pcOf(walk[i].pitch) != rootAt(in, walk[i].start) : !inScale(in, walk[i].pitch)) return false;
            if (i > 0 && (walk[i].pitch == walk[i - 1].pitch || std::abs(walk[i].pitch - walk[i - 1].pitch) > 7)) return false;
        }
        return true;
    };
    m["bi_call_response"] = [](const StrategyInput& in, const std::vector<Note>& v) {
        std::vector<Tick> pattern;
        bool havePattern = false;
        for (int b = 0; b < in.bars; ++b) {
            auto bar = inBar(in, v, b);
            Tick bs = barStart(in, b);
            if (b % 2 == 0) {
                if (bar.size() != 1 || bar[0].start != bs || bar[0].duration != barLen(in) || pcOf(bar[0].pitch) != rootAt(in, bs)) return false;
                continue;
            }
            std::size_t avail = static_cast<std::size_t>((barLen(in) - beatOf(in)) / halfOf(in));
            if (bar.size() < std::min<std::size_t>(3, avail) || bar.size() > std::min<std::size_t>(5, avail)) return false;
            std::vector<Tick> offs;
            for (std::size_t i = 0; i < bar.size(); ++i)  // each response note lasts to the next onset or the bar end
                if (bar[i].end() != (i + 1 < bar.size() ? bar[i + 1].start : barStart(in, b + 1))) return false;
            for (const auto& n : bar) {
                if (n.start - bs < beatOf(in) || !isChordTone(in, n.start, n.pitch)) return false;
                offs.push_back(n.start - bs);
            }
            if (havePattern && offs != pattern) return false;
            pattern = offs;
            havePattern = true;
        }
        return havePattern;
    };
    return m;
}

StrategyInput mkInput(Context c, int low = 28, int high = 55, int bars = 8) {
    StrategyInput in; in.ctx = std::move(c); in.role = TrackRole::Bass; in.startBar = 0; in.bars = bars; in.low = low; in.high = high;
    return in;
}
std::vector<NamedInput> validInputs() {
    return {{"fixture_dminor_4_4", mkInput(catalogFixtureContext(), 28, 60)},
            {"emajor_3_4", mkInput(makeContext(4, "major", 3, 4, {"I", "vi", "IV", "V"}))},
            {"dminor_6_8", mkInput(makeContext(2, "minor", 6, 8, {"i", "iv", "VII", "III"}))},
            {"narrow_36_51", mkInput(catalogFixtureContext(), 36, 51)},
            {"gmajor_no_harmony", mkInput(makeContext(7, "major", 4, 4, {}))}};
}
std::string err(const std::string& id, const StrategyInput& in) {
    auto r = GeneratorRegistry::builtin().run(id, in, RandomStream(5));
    return r.ok() ? std::string("ok") : r.error().code;
}
std::vector<Note> leadFromPitches(const StrategyInput& in, const std::vector<int>& pitches, Tick step) {
    std::vector<Note> v;
    Tick t = barStart(in, 0);
    for (std::size_t i = 0; t < spanEnd(in); t += step, ++i) v.push_back({0, t, step, pitches[i % pitches.size()], 90});
    return v;
}

// MG-2390: the other families whose coverage is independent of MG-234 (accompaniment patterns, pads, arpeggio order).
struct Family {
    const char* name;
    std::vector<std::string> ids;
};
const std::vector<Family>& otherFamilies() {
    static const std::vector<Family> f = {
        {"accompaniment", {"at_stride", "at_ragtime_alternating", "at_waltz", "at_ostinato_development", "at_broken_contrary",
                           "at_sparse_comping_response", "comp_block", "comp_broken", "comp_ostinato", "comp_comping", "comp_alberti"}},
        {"pads", {"pad_voice_led", "pad_evolving_sparse", "drone_fifths"}},
        {"arpeggio", {"ax_pendulum_skip", "ax_alternating_inversion", "ax_rhythmic_mask", "ax_register_exchange", "ax_interleaved_sets",
                      "ax_phase_shift", "arp_up", "arp_down", "arp_updown", "arp_downup", "arp_converge", "arp_diverge", "arp_random",
                      "arp_evolving"}}};
    return f;
}
// One separation pass over the MG-234 inputs and seeds 1..5: the (property, strategy) pairs that hold for every run
// with notes, and per strategy the refused and empty runs. A refused or empty run never counts as the property holding.
struct Separation {
    std::vector<std::string> holding;  // "property on strategy"
    std::vector<std::string> silent;   // strategies with no run that produced notes
    int strategies = 0, runs = 0, refused = 0, empty = 0;
    std::map<std::string, int> refusedBy, emptyBy;  // per strategy, only those with refusals / empty runs
};
Separation separate(const std::map<std::string, Prop>& props) {
    Separation out;
    std::map<std::string, std::vector<std::pair<StrategyInput, std::vector<Note>>>> outputs;
    for (const Family& fam : otherFamilies())
        for (const std::string& id : fam.ids) {
            ++out.strategies;
            auto& v = outputs[id];
            for (const auto& ni : validInputs())
                for (std::uint64_t seed = 1; seed <= 5; ++seed) {
                    ++out.runs;
                    auto r = GeneratorRegistry::builtin().run(id, ni.in, RandomStream(seed));
                    if (!r) { ++out.refused; ++out.refusedBy[id]; continue; }
                    if (r.value().empty()) { ++out.empty; ++out.emptyBy[id]; continue; }
                    v.emplace_back(ni.in, r.value());
                }
            if (v.empty()) out.silent.push_back(id);
        }
    for (const auto& [pid, prop] : props)
        for (const auto& [id, runs] : outputs) {
            if (runs.empty()) continue;
            bool all = true;
            for (const auto& [in, notes] : runs)
                if (!prop(in, notes)) { all = false; break; }
            if (all) out.holding.push_back(pid + " on " + id);
        }
    return out;
}
}  // namespace

class TestBassInteraction : public QObject {
    Q_OBJECT
private slots:
    void registryContracts();
    void guideLeadMatchesIndependentDerivation();
    void genericRulesHold();
    void propertiesHoldAcrossSeedsAndContexts();
    void propertyMatrixSeparatesStrategies();
    void suppliedLeadsGetContraryMotion();
    void typedErrors();
    void contextChordsAreOnlyRead();
    void twoFourBars();
    void baselineFingerprintsUnchanged();
    void crossFamilyIndependence();  // MG-2390, backlog.r8_117.ac01
    void crossFamilyPlanted();       // MG-2390, backlog.r8_117.ac01_planted
};

// 2/4 (two beats): the walk uses one approach tone and the response has the two available off-downbeat slots.
void TestBassInteraction::twoFourBars() {
    auto in = mkInput(makeContext(0, "major", 2, 4, {"I", "IV", "V", "I"}));
    auto props = properties();
    for (std::uint64_t seed = 1; seed <= 5; ++seed) {
        for (const auto& id : kIds) {
            auto v = run(id, in, seed);
            QVERIFY2(genericViolation(in, v).empty(), (id + " 2/4").c_str());
        }
        auto walk = run("bi_chromatic_walk", in, seed);
        QVERIFY(props.at("bi_chromatic_walk")(in, walk));
        QCOMPARE(walk.size(), std::size_t(2 * in.bars));
        for (int b = 0; b + 1 < in.bars; ++b) QCOMPARE(std::abs(walk[static_cast<std::size_t>(2 * b + 1)].pitch - walk[static_cast<std::size_t>(2 * b + 2)].pitch), 1);
        auto cr = run("bi_call_response", in, seed);
        QVERIFY(props.at("bi_call_response")(in, cr));
        for (int b = 1; b < in.bars; b += 2) QCOMPARE(inBar(in, cr, b).size(), std::size_t(2));
    }
}

void TestBassInteraction::baselineFingerprintsUnchanged() { verifyBaselineFingerprints(); }

void TestBassInteraction::registryContracts() {
    for (const auto& id : kIds) {
        auto info = GeneratorRegistry::builtin().info(id);
        QVERIFY2(info.ok(), id.c_str());
        QCOMPARE(info.value().category, std::string("bass"));
        QCOMPARE(info.value().version, 1);
        QVERIFY(info.value().roles.front() == TrackRole::Bass);
        QVERIFY(info.value().provenance.find("original") != std::string::npos);
    }
}

void TestBassInteraction::guideLeadMatchesIndependentDerivation() {
    for (const auto& ni : validInputs()) {
        auto got = bi::guideLead(ni.in), want = refLead(ni.in);
        QCOMPARE(got.size(), want.size());
        for (std::size_t i = 0; i < got.size(); ++i) {
            QCOMPARE(got[i].start, want[i].start);
            QCOMPARE(got[i].duration, want[i].duration);
            QVERIFY2(got[i].pitch == want[i].pitch, (ni.name + " lead note " + std::to_string(i)).c_str());
        }
    }
}

void TestBassInteraction::genericRulesHold() {
    for (const auto& ni : validInputs())
        for (const auto& id : kIds)
            for (std::uint64_t seed = 1; seed <= 5; ++seed) {
                auto v = run(id, ni.in, seed);
                auto e = genericViolation(ni.in, v);
                QVERIFY2(e.empty(), (id + " @ " + ni.name + " seed " + std::to_string(seed) + ": " + e).c_str());
            }
}

void TestBassInteraction::propertiesHoldAcrossSeedsAndContexts() {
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

void TestBassInteraction::propertyMatrixSeparatesStrategies() {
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

void TestBassInteraction::suppliedLeadsGetContraryMotion() {
    for (const auto& ni : validInputs()) {
        Tick beat = beatOf(ni.in);
        const std::vector<std::vector<Note>> leads = {
            leadFromPitches(ni.in, {60, 62, 64, 65, 67, 69, 71, 72, 74, 76, 77, 79}, beat),       // long scale run up
            leadFromPitches(ni.in, {70, 64, 72, 62, 75, 60}, beat / 2),                           // zigzag in half beats
            leadFromPitches(ni.in, {67, 67, 74, 74, 62, 62, 81, 69}, beat),                       // repeats and leaps
        };
        for (std::size_t k = 0; k < leads.size(); ++k)
            for (std::uint64_t seed = 1; seed <= 3; ++seed) {
                RandomStream rng(seed);
                auto b = bi::contraryBass(leads[k], ni.in, rng);
                QVERIFY2(b.ok(), b.ok() ? "" : b.error().message.c_str());
                auto r = contraryCheck(ni.in, leads[k], b.value());
                QVERIFY2(r.ok && r.moves > 0, (ni.name + " lead " + std::to_string(k)).c_str());
                QVERIFY(r.contrary > 0);
            }
    }
}

void TestBassInteraction::typedErrors() {
    for (const auto& id : kIds) {
        QCOMPARE(err(id, mkInput(catalogFixtureContext(), 28, 60, 1)), std::string("bass_interaction.infeasible"));
        QCOMPARE(err(id, mkInput(catalogFixtureContext(), 36, 50)), std::string("bass_interaction.infeasible"));
        QCOMPARE(err(id, mkInput(catalogFixtureContext(), 36, 51, 2)), std::string("ok"));
    }
    auto in = validInputs().front().in;
    RandomStream rng(1);
    auto u = bi::bassInteraction("bi_unknown", in, rng);
    QVERIFY(!u.ok() && u.error().code == "bass_interaction.unknown_strategy");
    auto e = bi::contraryBass({}, in, rng);
    QVERIFY(!e.ok() && e.error().code == "bass_interaction.infeasible");
    std::vector<Note> overlap = {{0, 0, 960, 70, 90}, {0, 480, 480, 72, 90}};
    auto o = bi::contraryBass(overlap, in, rng);
    QVERIFY(!o.ok() && o.error().code == "bass_interaction.infeasible");
    std::vector<Note> unsorted = {{0, 480, 240, 70, 90}, {0, 0, 240, 72, 90}};
    auto s = bi::contraryBass(unsorted, in, rng);
    QVERIFY(!s.ok() && s.error().code == "bass_interaction.infeasible");
}

void TestBassInteraction::contextChordsAreOnlyRead() {
    auto in = validInputs().front().in;
    for (auto& c : in.ctx.chords) c.locked = true;
    auto before = in.ctx.chords;
    for (const auto& id : kIds) {
        RandomStream rng(3);
        QVERIFY(bi::bassInteraction(id, in, rng).ok());
        QCOMPARE(in.ctx.chords, before);
    }
}

MG_QTEST_GUILESS_MAIN(test_bass_interaction, TestBassInteraction)

// MG-2390 (specs/2390-mg-2390-extends-mg-234-bass-interaction): no MG-234 property holds for every run of an
// accompaniment pattern, pad or arpeggio strategy, and every such strategy is exercised (never passed by a refusal).
void TestBassInteraction::crossFamilyIndependence() {
    const auto props = properties();
    QCOMPARE(int(props.size()), 6);
    const Separation s = separate(props);
    QCOMPARE(s.strategies, 28);
    for (const auto& id : s.silent) qWarning("no notes on any MG-234 input: %s", id.c_str());
    for (const auto& h : s.holding) qWarning("MG-234 property also holds for every run: %s", h.c_str());
    std::string per;
    for (const auto& [id, n] : s.refusedBy) per += (per.empty() ? "" : ", ") + id + " refused " + std::to_string(n);
    for (const auto& [id, n] : s.emptyBy) per += (per.empty() ? "" : ", ") + id + " empty " + std::to_string(n);
    const std::string runs = "; of 25 runs each: " + (per.empty() ? std::string("all with notes") : per);
    QVERIFY2(s.silent.empty(), ("a strategy of another family produced no notes on the MG-234 inputs" + runs).c_str());
    QVERIFY2(s.holding.empty(), ("an MG-234 property is not independent of another family" + runs).c_str());
    qInfo("cross-family runs not exercised, per strategy (of 25 each): %s", per.empty() ? "none" : per.c_str());
    qInfo("cross-family: %d properties x %d strategies (accompaniment 11, pads 3, arpeggio 14) x 25 runs separated; refused %d, empty %d",
          int(props.size()), s.strategies, s.refused, s.empty);
}

// Planted: a vacuous property (true for any output) must be reported by the same separation for all 28 strategies.
void TestBassInteraction::crossFamilyPlanted() {
    std::map<std::string, Prop> vacuous;
    vacuous["planted_vacuous"] = [](const StrategyInput&, const std::vector<Note>&) { return true; };
    const Separation s = separate(vacuous);
    QVERIFY(s.silent.empty());
    QCOMPARE(int(s.holding.size()), 28);
    qInfo("planted: vacuous property caught on %d of %d strategies", int(s.holding.size()), s.strategies);
}

#include "test_bass_interaction.moc"
