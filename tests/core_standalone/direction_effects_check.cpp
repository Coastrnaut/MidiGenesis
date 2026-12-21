// MG-3833 (specs/3833-mg-3833-tension-cadence-realisation-part-2): the report on what each direction of a plan changes, read again here
// from the compiled notes. Argument: ac02 | ac03 | ac04 | ac06 | ac07 | ac08. Each case also gives its check a planted wrong
// report and expects the check to refuse it. Planted plans only; no provider. Prints "direction_effects_check <case>: OK".
#include "mg_test_main.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <map>
#include <optional>
#include <string>
#include <utility>
#include <vector>

#include "midigenesis/mgl/compiler.h"
#include "midigenesis/mgl/direction_effects.h"
#include "midigenesis/mgl/directives.h"
#include "midigenesis/mgl/parser.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)
#define CHECK_MSG(x, msg) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s [%s] (%s:%d)\n", #x, std::string(msg).c_str(), __FILE__, __LINE__); return 1; } } while (0)

using namespace mg;
using namespace mg::mgl;

namespace {

struct Made {
    std::optional<Document> doc;
    CompileResult song;
    DirectionReport report;
    std::string error;
};
Made make(const std::string& text, int rules = 2) {
    Made m;
    auto parsed = parseAny(text);
    for (const auto& d : parsed.diagnostics) m.error += d.code + ": " + d.message + "; ";
    if (!parsed.ok()) return m;
    m.doc = *parsed.document;
    CompileOptions o;
    o.seed = 3;
    o.soundRules = rules;
    m.song = compile(*m.doc, o);
    m.report = directionEffects(*m.doc, o);
    m.error.clear();
    for (const auto& d : m.song.diagnostics)
        if (d.severity == Severity::Error) m.error += d.code + ": " + d.message + "; ";
    return m;
}

const DirectionEffect* at(const DirectionReport& r, const std::string& path) {
    for (const auto& e : r.directions)
        if (e.path == path) return &e;
    return nullptr;
}
bool warned(const DirectionReport& r, const std::string& path) {
    return std::any_of(r.diagnostics.begin(), r.diagnostics.end(), [&](const Diagnostic& d) { return d.code == kNoEffectCode && d.path == path && d.severity == Severity::Warning; });
}

std::string head(const std::string& sections, const std::string& harmony) {
    return "MGL 1\nKEY C_MAJOR\nTEMPO 100\n" + sections + "\n" + harmony + "\n";
}
const std::string kHarmony = "HARMONY main { C | F | G | C }";
const std::string kBass = "TRACK BASS { ENGINE bass_root_fifth; ROLE BASS; REGISTER G1..G3 }\n";
const std::string kKeys = "TRACK KEYS { ENGINE comp_block; ROLE PIANO; REGISTER C3..C6 }\n";
const std::string kLead = "TRACK LEAD { ENGINE contour_arch; ROLE LEAD; REGISTER G3..C6 }\n";
const std::string kDrums = "TRACK DRUMS { ENGINE drums_rock; ROLE DRUMS }\n";

// ---- ac02: directions without effect, beyond TENSION and CADENCE, are listed ----
struct Inert { const char* path; const char* what; };
bool listsAll(const DirectionReport& r, const std::vector<Inert>& inert) {
    return std::all_of(inert.begin(), inert.end(), [&](const Inert& i) {
        const DirectionEffect* e = at(r, i.path);
        return e && e->state == EffectState::NoEffect && !e->changes.any() && !e->reason.empty() && warned(r, i.path);
    });
}
int ac02() {
    // One plan: lead and bass only, so the voicing and the unused theme shape nothing; the values 0.5, 1 and 0 are neutral.
    const std::string plan = head("SECTION A 4 BARS { ENERGY 0.5 }", "HARMONY main { C | F | G | C; VOICING DROP2 }") +
                             "THEME T { MOTIF C5 E5 G5 C5; RHYTHM 1/4 1/4 1/4 1/4; DEVELOPMENT SEQUENTIAL }\n"
                             "TRACK LEAD { ENGINE contour_arch; ROLE LEAD; REGISTER G3..C6; DENSITY 1.0 }\n"
                             "TRACK BASS { ENGINE bass_root_fifth; ROLE BASS; REGISTER G1..G3; VARIATION 0.0 }\n";
    const Made m = make(plan);
    CHECK_MSG(m.song.ok() && m.report.ok, m.error);
    const std::vector<Inert> inert = {{"/sections/0/energy", "neutral energy"}, {"/harmonies/0/voicing", "voicing without a chord part"},
                                      {"/themes/0/development", "theme that no track plays"}, {"/tracks/0/density", "full density"}, {"/tracks/1/variation", "variation 0"}};
    std::fputs(directionText(m.report).c_str(), stdout);
    CHECK(listsAll(m.report, inert));
    // the same ENERGY 0.5 is no neutral value for drums that take the energy as a parameter: then it is an effect, not listed as inert
    const Made drums = make(head("SECTION A 4 BARS { ENERGY 0.5 }", kHarmony) + kDrums);
    CHECK(drums.report.ok && at(drums.report, "/sections/0/energy") && at(drums.report, "/sections/0/energy")->state == EffectState::Acts);
    // nothing else stands in this plan
    CHECK(m.report.directions.size() == inert.size());
    DirectionReport planted = m.report;  // planted: an inert construct is not listed
    planted.directions.erase(planted.directions.begin() + 1);
    CHECK(!listsAll(planted, inert));
    planted = m.report;
    planted.diagnostics.pop_back();  // planted: listed, but without its warning
    CHECK(!listsAll(planted, inert));
    return 0;
}

// ---- ac04: every kind of direction once with and once without effect ----
struct Kind { std::string path, acts, inert; };
std::vector<Kind> kinds() {
    const std::string plain = "SECTION A 4 BARS", band = kBass + kKeys + kLead;
    const auto section = [&](const std::string& s, const std::string& tracks) { return head("SECTION A 4 BARS { " + s + " }", kHarmony) + tracks; };
    const auto track = [&](const std::string& s) { return head(plain, kHarmony) + "TRACK LEAD { ENGINE contour_arch; ROLE LEAD; REGISTER G3..C6; " + s + " }\n"; };
    return {
        {"/sections/0/energy", section("ENERGY 0.9", band), section("ENERGY 0.5", band)},
        {"/sections/0/energy_to", section("ENERGY 0.2 TO 0.9", band), section("ENERGY 0.4 TO 0.4", band)},
        {"/sections/0/tension", section("TENSION 0.9", band), section("TENSION 0.5", band)},
        {"/sections/0/velocity", section("VELOCITY 110", band), ""},
        {"/sections/0/velocity_to", section("VELOCITY 50 TO 110", band), section("VELOCITY 80 TO 80", band)},
        {"/sections/0/ending", section("ENDING HIT", band), ""},
        {"/harmonies/0/cadences/0", head(plain, "HARMONY main { C | F | G | C; CADENCE AUTHENTIC }") + band, head(plain, "HARMONY main { C | F | G | C; CADENCE AUTHENTIC }") + kDrums},
        {"/tracks/0/density", track("DENSITY 0.4"), track("DENSITY 1.0")},
        {"/tracks/0/variation", track("VARIATION 0.8"), track("VARIATION 0.0")},
    };
}
// Each kind has its own assertion: with effect the aspect it is meant for moved, without effect a warning names it.
std::string kindProblem(const DirectionReport& r, const std::string& path, bool acts) {
    const DirectionEffect* e = at(r, path);
    if (!e) return path + " is not listed";
    if (acts) return e->state == EffectState::Acts && e->asMeant && e->changes.notes > 0 && !warned(r, path) ? "" : path + " should act as meant";
    return e->state == EffectState::NoEffect && warned(r, path) ? "" : path + " should be named as without effect";
}
int ac04() {
    for (const Kind& k : kinds()) {
        const Made a = make(k.acts);
        CHECK_MSG(a.song.ok(), k.path + ": " + a.error);
        CHECK_MSG(kindProblem(a.report, k.path, true).empty(), kindProblem(a.report, k.path, true) + "\n" + directionText(a.report));
        if (k.inert.empty()) continue;
        const Made b = make(k.inert);
        CHECK_MSG(b.song.ok(), k.path + ": " + b.error);
        CHECK_MSG(kindProblem(b.report, k.path, false).empty(), kindProblem(b.report, k.path, false) + "\n" + directionText(b.report));
        DirectionReport planted = b.report;  // planted: no warning for a direction without effect
        planted.diagnostics.clear();
        CHECK(!kindProblem(planted, k.path, false).empty());
    }
    return 0;
}

// ---- ac03: the ends of a ramp and the effect of a cadence, not only a count ----
// The energy at one onset, from the notes that both songs have there.
std::optional<double> energyFromNotes(const Composition& with, const Composition& without, Tick tick) {
    double sum = 0;
    int n = 0;
    for (std::size_t t = 0; t < with.tracks.size(); ++t)
        for (const Note& a : with.tracks[t].notes)
            for (const Note& b : without.tracks[t].notes)
                if (a.start == tick && b.start == tick && a.pitch == b.pitch && a.velocity > 1 && a.velocity < 127 && b.velocity > 1 && b.velocity < 127) {
                    sum += 2.0 * a.velocity / b.velocity - 1.5;
                    ++n;
                }
    if (n == 0) return std::nullopt;
    return sum / n;
}
std::string rampProblem(const DirectionReport& r, const Composition& with, const Composition& without) {
    if (r.ramps.size() != 1) return "one ramp expected";
    for (const RampPoint* p : {&r.ramps[0].first, &r.ramps[0].last}) {
        const auto e = energyFromNotes(with, without, p->tick);
        if (!e || !p->measured) return "no energy measured";
        if (std::abs(*e - *p->measured) > 1e-9) return "the report's energy is not the one of the notes";
        if (std::abs(*e - p->planned) > 0.05) return "the energy is not the planned one";
    }
    return "";
}
int ac03() {
    const auto ramp = [&](const std::string& energy) { return head("SECTION A 8 BARS" + energy, kHarmony) + kBass + kKeys + kLead; };
    for (const char* energy : {" { ENERGY 0.2 TO 0.9 }", " { ENERGY 0.8 TO 0.3 }"}) {
        const Made m = make(ramp(energy)), plain = make(ramp(""));
        CHECK_MSG(m.song.ok() && plain.song.ok(), m.error + plain.error);
        const std::string problem = rampProblem(m.report, *m.song.composition, *plain.song.composition);
        CHECK_MSG(problem.empty(), problem + "\n" + directionText(m.report));
        DirectionReport planted = m.report;  // planted: only the count of changed notes is reported
        planted.ramps.clear();
        CHECK(!rampProblem(planted, *m.song.composition, *plain.song.composition).empty());
        planted = m.report;  // planted: the plan's numbers of the start repeated for the end
        planted.ramps[0].last.measured = planted.ramps[0].first.measured;
        CHECK(!rampProblem(planted, *m.song.composition, *plain.song.composition).empty());
    }
    // the cadence: pitches or lengths of the last chord move, and the melody ends on the tonic
    const Made c = make(head("SECTION A 4 BARS", "HARMONY main { C | F | G | C; CADENCE AUTHENTIC }") + kBass + kKeys + kLead);
    CHECK_MSG(c.song.ok(), c.error);
    const DirectionEffect* e = at(c.report, "/harmonies/0/cadences/0");
    CHECK(e && e->asMeant && (e->changes.pitches || e->changes.lengths));
    CHECK(c.report.cadences.size() == 1 && c.report.cadences[0].realised);
    CHECK(c.song.composition->tracks.back().notes.back().pitch % 12 == 0);
    return 0;
}

// ---- ac06: a changed value changes what is meant, or a warning names the direction ----
struct Step { std::string path, from, to; bool moves; };
std::string stepProblem(const Step& s, const NoteChanges& c, const DirectionReport& after) {
    if (s.moves) return c.any() ? "" : s.path + ": nothing moved";
    return !c.any() && warned(after, s.path) ? "" : s.path + ": no change and no warning";
}
int ac06() {
    const auto energy = [&](const std::string& v) { return head("SECTION A 4 BARS { ENERGY " + v + " }", kHarmony) + kBass + kKeys; };
    const auto tension = [&](const std::string& v) { return head("SECTION A 4 BARS { TENSION " + v + " }", kHarmony) + kBass + kKeys; };
    const auto density = [&](const std::string& v) { return head("SECTION A 4 BARS", kHarmony) + "TRACK LEAD { ENGINE contour_arch; ROLE LEAD; REGISTER G3..C6; DENSITY " + v + " }\n"; };
    const auto voicing = [&](const std::string& v) { return head("SECTION A 4 BARS", "HARMONY main { C | F | G | C; VOICING " + v + " }") + kDrums + kBass; };
    const std::vector<Step> steps = {
        {"/sections/0/energy", energy("0.3"), energy("0.8"), true},
        {"/sections/0/tension", tension("0.3"), tension("0.9"), true},
        {"/tracks/0/density", density("0.9"), density("0.3"), true},
        {"/harmonies/0/voicing", voicing("CLOSE"), voicing("DROP2"), false},
    };
    for (const Step& s : steps) {
        const Made a = make(s.from), b = make(s.to);
        CHECK_MSG(a.song.ok() && b.song.ok(), s.path + ": " + a.error + b.error);
        const NoteChanges c = compareNotes(*a.song.composition, *b.song.composition);
        CHECK_MSG(stepProblem(s, c, b.report).empty(), stepProblem(s, c, b.report));
        DirectionReport planted = b.report;  // planted: no change and no diagnostic
        planted.diagnostics.clear();
        CHECK(!stepProblem({s.path, s.from, s.to, s.moves}, NoteChanges{}, planted).empty());
    }
    return 0;
}

// ---- ac07: the chords at bar 16 are heard, not repeated from the plan ----
int ac07() {
    struct Goal { const char *type, *bars, *before, *last; };
    for (const Goal& g : {Goal{"AUTHENTIC", "C | F | G | C", "G", "C"}, Goal{"HALF", "C | Am | F | G", "F", "G"}, Goal{"PLAGAL", "C | G | F | C", "F", "C"},
                          Goal{"DECEPTIVE", "C | F | G | Am", "G", "Am"}}) {
        const Made m = make(head("SECTION A 16 BARS", std::string("HARMONY main { ") + "[ C | F | G | C ] x3 | " + g.bars + "; CADENCE " + g.type + " AT BAR 16 }") + kDrums + kBass + kKeys);
        CHECK_MSG(m.song.ok(), m.error);
        CHECK(m.report.cadences.size() == 1);
        const HeardCadence& c = m.report.cadences[0];
        CHECK_MSG(c.bar == 16 && c.realised && c.confirmed, directionText(m.report));
        CHECK_MSG(c.approach && c.approach->heard == g.before && c.arrival.heard == g.last, directionText(m.report));
        // planted: the notes of bar 16 play another chord; repeating the declared chords would still confirm the cadence
        Composition other = *m.song.composition;
        const Tick from = m.song.cadenceEvidence[0].startTick;
        for (Track& t : other.tracks)
            if (t.role != TrackRole::Drums)
                for (Note& n : t.notes)
                    if (n.start >= from) n.pitch += 1;
        const auto heard = hearCadences(other, m.song.cadenceEvidence);
        CHECK(heard.size() == 1 && !heard[0].realised && !heard[0].confirmed && heard[0].arrival.heard != std::optional<std::string>(g.last));
        CHECK(heard[0].arrival.planned == c.arrival.planned);
        // and nothing at all sounds at bar 16
        for (Track& t : other.tracks) std::erase_if(t.notes, [&](const Note& n) { return n.end() > from; });
        const auto silent = hearCadences(other, m.song.cadenceEvidence);
        CHECK(silent.size() == 1 && !silent[0].realised && !silent[0].arrival.heard);
    }
    return 0;
}

// ---- ac08: tension and energy apart ----
double meanVelocity(const Composition& c) {
    double sum = 0, n = 0;
    for (const Track& t : c.tracks)
        for (const Note& x : t.notes) sum += x.velocity, n += 1;
    return n > 0 ? sum / n : 0;
}
// Tension moves pitches or starts while loudness stays; energy moves loudness while starts and pitches stay.
std::string apartProblem(int rules) {
    const auto song = [&](const char* energy, const char* tension) {
        return make(head(std::string("SECTION A 8 BARS { ENERGY ") + energy + "; TENSION " + tension + " }", kHarmony) + kBass + kKeys + kLead, rules);
    };
    const Made calm = song("0.4", "0.1"), tense = song("0.4", "0.9"), loud = song("0.8", "0.1"), both = song("0.8", "0.9");
    for (const Made* m : {&calm, &tense, &loud, &both})
        if (!m->song.ok()) return "a plan does not compile: " + m->error;
    for (const auto& [a, b] : {std::pair{&calm, &tense}, std::pair{&loud, &both}}) {
        const NoteChanges c = compareNotes(*a->song.composition, *b->song.composition);
        if (!c.pitches && !c.starts) return "tension changes no pitch and no start";
        const double x = meanVelocity(*a->song.composition), y = meanVelocity(*b->song.composition);
        if (std::abs(x - y) > 0.02 * x) return "tension changes the loudness";
    }
    for (const auto& [a, b] : {std::pair{&calm, &loud}, std::pair{&tense, &both}}) {
        const NoteChanges c = compareNotes(*a->song.composition, *b->song.composition);
        if (!c.loudness) return "energy changes no loudness";
        if (c.pitches || c.starts) return "energy changes pitches or starts";
    }
    return "";
}
int ac08() {
    CHECK_MSG(apartProblem(3).empty(), apartProblem(3));
    CHECK(apartProblem(2) == "tension changes the loudness");  // planted: tension follows energy, as in rules 2
    // the mark, and nothing new where no ENERGY stands
    const std::string with = head("SECTION A 4 BARS { ENERGY 0.6; TENSION 0.9 }", kHarmony) + kBass + kKeys, without = head("SECTION A 4 BARS { TENSION 0.9 }", kHarmony) + kBass + kKeys;
    const auto mark = [](const Made& m) {
        const auto it = m.song.composition->metadata.find(kSoundRulesMetadata);
        return it == m.song.composition->metadata.end() ? std::string() : it->second;
    };
    CHECK(mark(make(with, 3)) == "3");
    CHECK(mark(make(with, 2)) != "3");
    CHECK(toJson(*make(without, 3).song.composition) == toJson(*make(without, 2).song.composition));
    // the default is still rules 2
    CHECK(CompileOptions{}.soundRules == 2);
    return 0;
}

}  // namespace

MG_TEST_MAIN_ARGS(direction_effects_check, int argc, char** argv) {
    const std::map<std::string, int (*)()> cases = {{"ac02", ac02}, {"ac03", ac03}, {"ac04", ac04}, {"ac06", ac06}, {"ac07", ac07}, {"ac08", ac08}};
    const std::string name = argc > 1 ? argv[1] : "";
    const auto found = cases.find(name);
    CHECK_MSG(found != cases.end(), "unknown case " + name);
    if (found->second() != 0) return 1;
    std::printf("direction_effects_check %s: OK\n", name.c_str());
    return 0;
}
