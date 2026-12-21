// MG-715 (R6-140) core.r6_mt_engines: every enabled engine of the generator catalog gets a recorded verdict per
// relation. Arguments: <verdicts.json> [--write].
//  transpose_equivariant    the catalog fixture input (D minor, i-VI-III-VII, seed 2026) and its copy in the key
//                           moved by k (k = +3, -5; chords rebuilt from their roman numerals, requested range moved by k)
//                           give the same notes (onset, duration, velocity, order) with every pitch moved by k;
//  register_after_transpose the same moved key with the requested range unchanged keeps every note in [low, high].
// Drum engines (category drums, or only drum or percussion roles) are not_declared. An engine error is a failure with
// the error code; a base note that would leave MIDI 0..127 makes the case inapplicable. Qt-free, offline.
#include "mg_test_main.h"

#include <cstdlib>
#include <iterator>
#include <map>
#include <set>
#include <string>
#include <utility>
#include <vector>

#include "midigenesis/core/random.h"
#include "midigenesis/generators/math.h"
#include "midigenesis/theory/theory.h"
#include "../mt_verdicts.h"

namespace {
using namespace mg;
using namespace mg::gen;

constexpr int kShifts[] = {3, -5};

bool isDrumEngine(const StrategyInfo& s) {
    if (s.category == "drums") return true;
    if (s.roles.empty()) return false;
    for (auto r : s.roles)
        if (r != TrackRole::Drums && r != TrackRole::Percussion) return false;
    return true;
}

// The fixture context in the key moved by k: tonic moved, every chord rebuilt from its roman numeral in the new key
// (root, pitch classes, symbol), or moved by k when the numeral does not parse.
Context movedContext(const Context& base, int k) {
    Context c = base;
    c.key.tonic = ((base.key.tonic + k) % 12 + 12) % 12;
    for (auto& e : c.chords) {
        auto ch = theory::romanToChord(e.roman, c.key);
        if (ch.ok()) {
            e.symbol = ch.value().symbol(theory::keyPrefersFlats(c.key.tonic, c.key.scale));
            e.root = ch.value().root;
            e.pitchClasses = ch.value().pitchClasses();
            if (e.bass >= 0) e.bass = ((e.bass + k) % 12 + 12) % 12;
        } else {
            e.root = ((e.root + k) % 12 + 12) % 12;
            for (auto& pc : e.pitchClasses) pc = ((pc + k) % 12 + 12) % 12;
            if (e.bass >= 0) e.bass = ((e.bass + k) % 12 + 12) % 12;
        }
    }
    return c;
}

std::string noteText(const Note& n) {
    return "{start " + std::to_string(n.start) + ", dur " + std::to_string(n.duration) + ", pitch " + std::to_string(n.pitch) +
           ", vel " + std::to_string(n.velocity) + "}";
}

Result<std::vector<Note>> runEngine(const GeneratorRegistry& reg, const std::string& id, const StrategyInput& in) {
    return reg.run(id, in, RandomStream(kCatalogFixtureSeed));
}

// First difference between the base output moved by k and the moved run; empty when equivariant.
std::string equivarianceMismatch(const std::vector<Note>& base, const std::vector<Note>& moved, int k) {
    const std::string tag = "k " + std::to_string(k) + ": ";
    for (std::size_t i = 0; i < base.size() && i < moved.size(); ++i) {
        Note want = base[i];
        want.pitch += k;
        const Note& got = moved[i];
        if (want.start != got.start || want.duration != got.duration || want.velocity != got.velocity || want.pitch != got.pitch)
            return tag + "note " + std::to_string(i) + " expected " + noteText(want) + " got " + noteText(got);
    }
    if (base.size() != moved.size())
        return tag + "note count expected " + std::to_string(base.size()) + " got " + std::to_string(moved.size());
    return {};
}

// MG-884: declared transposition exemptions. A fixed table reviewed like code: exactly these nine engines (seven, and two
// of MG-1546), whose
// output depends on absolute pitch by design. The exact verdict stays `fails`; the suite checks the stated bound on
// every applied shifted case and fails on an unexplained failure, a stale exemption or a bound violation.
// Kinds (tightest first): velocity, pitch_class, grid_range, voicing (specs/884-.../data-model.md), strokes (MG-1546).
enum class BoundKind { Velocity, PitchClass, GridRange, Voicing, Strokes };
struct Exemption {
    const char* engine;
    const char* reason;
    BoundKind kind;
    int low, high;    // velocity range (velocity) or fixed MIDI range (grid_range without moved range, voicing, strokes)
    bool movedRange;  // grid_range: the moved requested range [low + k, high + k]
    int octaves;      // pitch_class: largest allowed octave offset
};
constexpr Exemption kExemptions[] = {
    {"bi_contrary_to_lead",
     "contrary motion is taken against a hidden guide lead in the fixed register 67..84 (bass_interaction.cpp guideLead), "
     "so pitch choices depend on absolute register",
     BoundKind::GridRange, 0, 0, true, 0},
    {"ii_guitar_voicing",
     "fingerable voicings on standard tuning inside the fixed guitar range [40, 76] (instrument_idioms.cpp "
     "instrumentRange, guitarVoicings); the chord shape and its note count change with the key",
     BoundKind::Voicing, 40, 76, false, 0},
    {"ii_picked_guitar",
     "one held fingerable shape on standard tuning inside the fixed guitar range [40, 76] (family_strategies.cpp "
     "heldShapes); the shape changes with the key",
     BoundKind::Voicing, 40, 76, false, 0},
    {"ii_string_divisi",
     "divisi lines stay in the fixed string range [55, 103] (instrument_idioms.cpp instrumentRange), not in the "
     "requested range",
     BoundKind::GridRange, 55, 103, false, 0},
    {"ii_strummed_guitar",
     "one held fingerable shape on standard tuning inside the fixed guitar range [40, 76] (family_strategies.cpp "
     "heldShapes); the shape and its number of strings change with the key, and the strings sound one after another",
     BoundKind::Strokes, 40, 76, false, 0},
    {"riser_build",
     "the riser transition uses its own fixed register and ignores the requested range (catalog.cpp generateTransition "
     "riser), so a shift can fold a note by an octave",
     BoundKind::PitchClass, 0, 0, false, 1},
    {"sa_beat_accents",
     "velocity is 30 + round(90 |cos(pi phi)|) with phi advanced by the beat frequency of absolute pitch frequencies "
     "(spectral_mappings.cpp), so velocities depend on absolute pitch",
     BoundKind::Velocity, 30, 120, false, 0},
    {"vl_register_aware",
     "the low-interval limit is the absolute MIDI pitch 52 (voice_leading.cpp kLowIntervalPitch), so voicing choices "
     "depend on absolute register",
     BoundKind::GridRange, 0, 0, true, 0},
    {"xenakis_sieve",
     "the sieve keeps the absolute pitches p % 3 == 1 or p % 4 == 2 or p % 5 == 0 (catalog.cpp), which a "
     "transposition does not preserve",
     BoundKind::GridRange, 0, 0, true, 0},
};
constexpr std::size_t kExemptionCount = 9;

const Exemption* exemptionFor(const std::string& id) {
    for (const auto& e : kExemptions)
        if (id == e.engine) return &e;
    return nullptr;
}

std::string boundText(const Exemption& e) {
    const std::string range = "[" + std::to_string(e.low) + ", " + std::to_string(e.high) + "]";
    switch (e.kind) {
        case BoundKind::Velocity:
            return "velocity: onsets, durations, count and pitches exactly moved; velocity in " + range;
        case BoundKind::PitchClass:
            return "pitch_class: onsets, durations, velocities and count exact; pitch = moved base pitch mod 12, within " +
                   std::to_string(e.octaves) + " octave(s)";
        case BoundKind::GridRange:
            return std::string("grid_range: onsets, durations, velocities and count exact; pitch in ") +
                   (e.movedRange ? std::string("the moved requested range") : range);
        case BoundKind::Voicing:
            return "voicing: same onsets; each note has a base duration and velocity of its onset; pitch a chord tone of "
                   "the moved chord at its onset and in " + range;
        case BoundKind::Strokes:
            return "strokes: the same strokes (half beats on which strings start); each note starts at most five strings after "
                   "its stroke and has its velocity and an end of it; pitch a chord tone of the moved chord and in " + range;
    }
    return {};
}

// First note outside the exemption's bound for one applied shifted case; empty when the bound holds.
std::string boundViolation(const Exemption& e, const std::vector<Note>& base, const std::vector<Note>& moved, int k,
                           const Context& movedCtx, int movedLow, int movedHigh) {
    const std::string tag = std::string(e.engine) + " k " + std::to_string(k) + ": ";
    auto at = [&](std::size_t i, const char* what) {
        return tag + "note " + std::to_string(i) + " " + noteText(moved[i]) + " " + what;
    };
    const auto chordTone = [&](const Note& m) {
        const ChordEvent* c = movedCtx.chordAt(m.start);
        bool tone = false;
        if (c)
            for (int pc : c->pitchClasses) tone = tone || ((m.pitch % 12) == ((pc % 12) + 12) % 12);
        return tone;
    };
    if (e.kind == BoundKind::Strokes) {
        const Tick half = 240, apart = 10;  // half a beat of the 4/4 fixture; from string to string 1/48 of a beat (kStrumParts)
        std::map<Tick, std::set<std::pair<Tick, int>>> strokes;  // half beat -> base (note end, velocity)
        for (const auto& b : base) strokes[b.start / half].insert({b.end(), b.velocity});
        std::set<Tick> played;
        for (std::size_t i = 0; i < moved.size(); ++i) {
            const Note& m = moved[i];
            const auto it = strokes.find(m.start / half);
            if (it == strokes.end()) return at(i, "in a stroke the base does not have");
            played.insert(it->first);
            if (m.start % half > 5 * apart || m.start % apart != 0) return at(i, "not on a string of the stroke");
            if (!it->second.count({m.end(), m.velocity})) return at(i, "end or velocity not of the base stroke");
            if (m.pitch < e.low || m.pitch > e.high) return at(i, "pitch outside the range");
            if (!chordTone(m)) return at(i, "not a chord tone of the moved chord");
        }
        for (const auto& [t, unused] : strokes)
            if (!played.count(t)) return tag + "base stroke " + std::to_string(t * half) + " missing from the moved run";
        return {};
    }
    if (e.kind != BoundKind::Voicing) {
        if (base.size() != moved.size())
            return tag + "note count expected " + std::to_string(base.size()) + " got " + std::to_string(moved.size());
        for (std::size_t i = 0; i < base.size(); ++i) {
            const Note& b = base[i];
            const Note& m = moved[i];
            if (b.start != m.start || b.duration != m.duration) return at(i, "moved in time");
            if (e.kind == BoundKind::Velocity) {
                if (m.pitch != b.pitch + k) return at(i, "pitch not exactly moved");
                if (m.velocity < e.low || m.velocity > e.high) return at(i, "velocity outside the bound");
                continue;
            }
            if (b.velocity != m.velocity) return at(i, "velocity changed");
            if (e.kind == BoundKind::PitchClass) {
                const int d = m.pitch - b.pitch - k;
                if (d % 12 != 0 || std::abs(d / 12) > e.octaves) return at(i, "not the moved pitch class within the octaves");
            } else {
                const int lo = e.movedRange ? movedLow : e.low, hi = e.movedRange ? movedHigh : e.high;
                if (m.pitch < lo || m.pitch > hi) return at(i, "pitch outside the range");
            }
        }
        return {};
    }
    std::map<Tick, std::set<std::pair<Tick, int>>> onsets;  // onset -> base (duration, velocity)
    for (const auto& b : base) onsets[b.start].insert({b.duration, b.velocity});
    std::set<Tick> seen;
    for (std::size_t i = 0; i < moved.size(); ++i) {
        const Note& m = moved[i];
        const auto it = onsets.find(m.start);
        if (it == onsets.end()) return at(i, "at an onset the base does not have");
        seen.insert(m.start);
        if (!it->second.count({m.duration, m.velocity})) return at(i, "duration or velocity not of the base onset");
        if (m.pitch < e.low || m.pitch > e.high) return at(i, "pitch outside the range");
        if (!chordTone(m)) return at(i, "not a chord tone of the moved chord");
    }
    for (const auto& [t, unused] : onsets)
        if (!seen.count(t)) return tag + "base onset " + std::to_string(t) + " missing from the moved run";
    return {};
}

mg::Json exemptionJson(const Exemption& e, int cases, const std::string& violation) {
    mg::Json j = mg::Json::object();
    j["reason"] = std::string(e.reason);
    j["bound"] = boundText(e);
    j["bound_verdict"] = violation.empty() ? "holds" : "fails";
    j["bound_cases"] = cases;
    if (!violation.empty()) j["bound_violation"] = violation;
    return j;
}

// Audit of the transposition rows: unexplained failure, stale exemption, bound violation, table errors.
std::vector<std::string> auditTransposition(const mttest::Table& t, const std::set<std::string>& catalog,
                                            std::size_t tableSize) {
    std::vector<std::string> out;
    if (tableSize != kExemptionCount)
        out.push_back("exemption table has " + std::to_string(tableSize) + " entries, expected " +
                      std::to_string(kExemptionCount));
    for (const auto& e : kExemptions)
        if (!catalog.count(e.engine)) out.push_back(std::string("exemption names an engine not in the catalog: ") + e.engine);
    for (const auto& [key, v] : t.rows) {
        if (v.relation != "transpose_equivariant") continue;
        const bool exempt = !v.exemption.isNull();
        if (v.verdict() == "fails" && !exempt)
            out.push_back(v.component + ": unexplained transpose_equivariant failure (" + v.counterexample + ")");
        if (exempt && v.verdict() != "fails")
            out.push_back(v.component + ": stale exemption (exact transposition " + v.verdict() + ")");
        if (exempt && v.exemption["bound_verdict"].asString() != "holds")
            out.push_back(v.component + ": bound violation: " + v.exemption["bound_violation"].asString());
    }
    return out;
}

Note note(Tick start, Tick dur, int pitch, int vel) {
    Note n;
    n.start = start;
    n.duration = dur;
    n.pitch = pitch;
    n.velocity = vel;
    return n;
}

// Planted self-tests (FR-003, FR-004): each refusal must fire.
void plantedSelfTests(const mttest::Table& t, const std::set<std::string>& catalog) {
    using mttest::check;
    // Bound violations, one per kind, on a synthetic C major chord.
    Context ctx;
    ChordEvent c;
    c.start = 0;
    c.duration = 1920;
    c.pitchClasses = {0, 4, 7};
    ctx.chords.push_back(c);
    const std::vector<Note> base = {note(0, 480, 60, 80), note(480, 480, 64, 80)};
    const Exemption vel{"planted", "", BoundKind::Velocity, 30, 120, false, 0};
    check(boundViolation(vel, base, {note(0, 480, 62, 80), note(480, 480, 66, 80)}, 2, ctx, 0, 127).empty(),
          "planted: a velocity bound accepts an exact move");
    check(!boundViolation(vel, base, {note(0, 480, 62, 121), note(480, 480, 66, 80)}, 2, ctx, 0, 127).empty(),
          "planted: a velocity outside the bound is refused");
    const Exemption pc{"planted", "", BoundKind::PitchClass, 0, 0, false, 1};
    check(!boundViolation(pc, base, {note(0, 480, 86, 80), note(480, 480, 66, 80)}, 2, ctx, 0, 127).empty(),
          "planted: a pitch two octaves off is refused by a one-octave pitch_class bound");
    check(!boundViolation(pc, base, {note(0, 480, 63, 80), note(480, 480, 66, 80)}, 2, ctx, 0, 127).empty(),
          "planted: a wrong pitch class is refused");
    const Exemption grid{"planted", "", BoundKind::GridRange, 0, 0, true, 0};
    check(!boundViolation(grid, base, {note(0, 480, 90, 80), note(480, 480, 66, 80)}, 2, ctx, 57, 86).empty(),
          "planted: a pitch outside the moved range is refused");
    check(!boundViolation(grid, base, {note(240, 480, 62, 80), note(480, 480, 66, 80)}, 2, ctx, 57, 86).empty(),
          "planted: a moved onset is refused by grid_range");
    const Exemption voicing{"planted", "", BoundKind::Voicing, 40, 76, false, 0};
    check(boundViolation(voicing, base, {note(0, 480, 55, 80), note(0, 480, 64, 80), note(480, 480, 60, 80)}, 2, ctx, 0,
                         127)
              .empty(),
          "planted: a re-voiced chord of chord tones is accepted by voicing");
    check(!boundViolation(voicing, base, {note(0, 480, 62, 80), note(480, 480, 60, 80)}, 2, ctx, 0, 127).empty(),
          "planted: a non chord tone is refused by voicing");
    check(!boundViolation(voicing, base, {note(0, 480, 60, 80)}, 2, ctx, 0, 127).empty(),
          "planted: a missing onset is refused by voicing");
    check(!boundViolation(voicing, base, {note(0, 480, 79, 80), note(480, 480, 60, 80)}, 2, ctx, 0, 127).empty(),
          "planted: a pitch outside the fixed range is refused by voicing");
    // A down stroke of three strings and an up stroke of two over the C major chord.
    const Exemption strum{"planted", "", BoundKind::Strokes, 40, 76, false, 0};
    const std::vector<Note> strums{note(0, 240, 48, 92), note(10, 230, 55, 92), note(20, 220, 64, 92), note(240, 240, 64, 70),
                                   note(250, 230, 60, 70)};
    const auto strumFault = [&](std::vector<Note> m) { return boundViolation(strum, strums, m, 2, ctx, 0, 127); };
    const std::vector<Note> two{note(0, 240, 52, 92), note(10, 230, 60, 92), note(240, 240, 67, 70)};
    check(strumFault(two).empty(), "planted: the same strokes over fewer strings are accepted by strokes");
    const auto with = [&](std::size_t i, Note x) {
        auto m = two;
        m[i] = x;
        return m;
    };
    check(!strumFault({two[0], two[1]}).empty(), "planted: a missing stroke is refused by strokes");
    check(!strumFault(with(2, note(480, 240, 67, 70))).empty(), "planted: a stroke the base does not have is refused by strokes");
    check(!strumFault(with(1, note(15, 225, 60, 92))).empty(), "planted: a note between the strings is refused by strokes");
    check(!strumFault(with(1, note(10, 230, 60, 70))).empty(), "planted: the velocity of another stroke is refused by strokes");
    check(!strumFault(with(1, note(10, 400, 60, 92))).empty(), "planted: another note end is refused by strokes");
    check(!strumFault(with(1, note(10, 230, 62, 92))).empty(), "planted: a non chord tone is refused by strokes");
    check(!strumFault(with(1, note(10, 230, 79, 92))).empty(), "planted: a pitch outside the range is refused by strokes");
    // Audit refusals on copies of the real table.
    check(auditTransposition(t, catalog, kExemptionCount).empty(), "the real table passes the audit");
    {
        mttest::Table p = t;
        p.rows[{"sa_beat_accents", "transpose_equivariant"}].exemption = mg::Json();
        bool found = false;
        for (const auto& s : auditTransposition(p, catalog, kExemptionCount))
            found = found || s.find("unexplained") != std::string::npos;
        check(found, "planted: an unexplained transpose_equivariant failure is refused");
    }
    {
        mttest::Table p = t;
        for (auto& [key, v] : p.rows)
            if (v.relation == "transpose_equivariant" && v.verdict() == "holds") {
                v.exemption = p.rows[{"sa_beat_accents", "transpose_equivariant"}].exemption;
                break;
            }
        bool found = false;
        for (const auto& s : auditTransposition(p, catalog, kExemptionCount))
            found = found || s.find("stale exemption") != std::string::npos;
        check(found, "planted: a stale exemption is refused");
    }
    {
        mttest::Table p = t;
        auto& ex = p.rows[{"xenakis_sieve", "transpose_equivariant"}].exemption;
        ex["bound_verdict"] = "fails";
        ex["bound_violation"] = "planted";
        bool found = false;
        for (const auto& s : auditTransposition(p, catalog, kExemptionCount))
            found = found || s.find("bound violation") != std::string::npos;
        check(found, "planted: a recorded bound violation is refused");
    }
    {
        std::set<std::string> fewer = catalog;
        fewer.erase("riser_build");
        check(!auditTransposition(t, fewer, kExemptionCount).empty(), "planted: an exemption for a missing engine is refused");
        check(!auditTransposition(t, catalog, kExemptionCount + 1).empty(), "planted: a table of the wrong size is refused");
    }
}
}  // namespace

MG_TEST_MAIN_ARGS(r6_mt_engines_check, int argc, char** argv) {
    if (argc < 2) {
        std::printf("usage: r6_mt_engines_check <verdicts.json> [--write]\n");
        return 2;
    }
    const bool write = argc >= 3 && std::string(argv[2]) == "--write";
    const auto& reg = GeneratorRegistry::builtin();
    mttest::Table t;
    t.suite = "engines";
    const auto engines = reg.list();
    t.inputs["engines"] = static_cast<int>(engines.size());
    t.inputs["fixture"] = "catalogFixtureInput, D minor i-VI-III-VII, 8 bars, seed 2026";
    t.inputs["transpositions"] = "+3, -5";
    std::map<std::string, int> boundCases;
    std::map<std::string, std::string> boundViolations;
    std::set<std::string> catalog;
    for (const auto& info : engines) catalog.insert(info.id);

    for (const auto& info : engines) {
        auto& eq = t.at(info.id, "transpose_equivariant");
        auto& reg2 = t.at(info.id, "register_after_transpose");
        if (isDrumEngine(info)) {
            eq.declared = reg2.declared = false;
            eq.reason = reg2.reason = "drum engine: fixed kit pitches, transposition not declared";
            continue;
        }
        const StrategyInput baseIn = catalogFixtureInput(info);
        const auto base = runEngine(reg, info.id, baseIn);
        if (!base.ok()) {
            const std::string why = "base run error " + base.error().code;
            eq.appliedCase(false, why);
            reg2.appliedCase(false, why);
            continue;
        }
        for (int k : kShifts) {
            bool inRange = true;
            for (const auto& n : base.value())
                if (n.pitch + k < 0 || n.pitch + k > 127) inRange = false;
            StrategyInput moved = baseIn;
            moved.ctx = movedContext(baseIn.ctx, k);
            if (!inRange) {
                eq.inapplicableCase("transpose.out_of_range");
            } else {
                moved.low = baseIn.low + k;
                moved.high = baseIn.high + k;
                const auto out = runEngine(reg, info.id, moved);
                if (!out.ok()) {
                    eq.appliedCase(false, "k " + std::to_string(k) + ": error " + out.error().code);
                    if (exemptionFor(info.id)) {  // an exemption never covers an error (MG-884 Edge Cases)
                        ++boundCases[info.id];
                        auto& v = boundViolations[info.id];
                        if (v.empty()) v = info.id + " k " + std::to_string(k) + ": engine error " + out.error().code;
                    }
                } else {
                    const std::string mm = equivarianceMismatch(base.value(), out.value(), k);
                    eq.appliedCase(mm.empty(), mm);
                    if (const Exemption* ex = exemptionFor(info.id)) {
                        ++boundCases[info.id];
                        auto& v = boundViolations[info.id];
                        if (v.empty())
                            v = boundViolation(*ex, base.value(), out.value(), k, moved.ctx, moved.low, moved.high);
                    }
                }
            }
            StrategyInput same = baseIn;
            same.ctx = moved.ctx;
            const auto out2 = runEngine(reg, info.id, same);
            if (!out2.ok()) {
                reg2.appliedCase(false, "k " + std::to_string(k) + ": error " + out2.error().code);
                continue;
            }
            std::string mm;
            for (std::size_t i = 0; i < out2.value().size() && mm.empty(); ++i) {
                const auto& n = out2.value()[i];
                if (n.pitch < same.low || n.pitch > same.high)
                    mm = "k " + std::to_string(k) + ": note " + std::to_string(i) + " " + noteText(n) + " outside [" +
                         std::to_string(same.low) + ", " + std::to_string(same.high) + "]";
            }
            reg2.appliedCase(mm.empty(), mm);
        }
    }
    // MG-884: record and print the exemptions, audit the transposition rows, run the planted refusals.
    for (const auto& e : kExemptions) {
        const auto key = std::make_pair(std::string(e.engine), std::string("transpose_equivariant"));
        if (!t.rows.count(key)) continue;  // missing engine: reported by the audit
        const std::string violation = boundViolations[e.engine];
        t.rows[key].exemption = exemptionJson(e, boundCases[e.engine], violation);
        std::printf("exemption %s transpose_equivariant %s: bound %s (%d cases) - %s\n", e.engine, boundText(e).c_str(),
                    violation.empty() ? "holds" : ("fails: " + violation).c_str(), boundCases[e.engine], e.reason);
    }
    for (const auto& problem : auditTransposition(t, catalog, std::size(kExemptions))) mttest::check(false, problem);
    if (!write) plantedSelfTests(t, catalog);
    return mttest::finish("r6_mt_engines_check", t, argv[1], write);
}
