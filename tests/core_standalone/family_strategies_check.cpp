// MG-1546 (backlog.cap_0184.ac01_family_specific_strategies): brass, guitar and winds name strategies of their own.
//   1. profiles: three families, three own strategies each, no gaps; the profile holds every catalog strategy that serves
//      only that family; no strategy is in two profiles; other roles have no profile;
//   2. planted: a brass profile with only generic strategies, a missing one, a too short one -> one finding each;
//   3. properties of the six new strategies read from their notes (spec User Story 2) for 4/4, 3/4, 6/8 and a register of
//      one octave, five seeds each; same seed = same notes; at least two different results per five seeds;
//   4. the property checks refuse a generic pattern (comp_block) for every strategy;
//   5. refusals: too narrow register; a lab brief with only the role gives the family's strategies;
//   6. a song plays the strategy it is asked to play, without a fallback;
//   7. old picks stay: the form role's contrast proposals (40 seeds per family) and `--engine-family contrast` never choose
//      one of the six by themselves and start from the pick of the old catalog; planted: the grown list picks otherwise.
#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <functional>
#include <map>
#include <optional>
#include <set>
#include <string>
#include <vector>

#include "midigenesis/generators/discovery_lab.h"
#include "midigenesis/generators/engine_limits.h"
#include "midigenesis/generators/family_strategies.h"
#include "midigenesis/generators/instrument_idioms.h"
#include "midigenesis/generators/song.h"
#include "midigenesis/mgl/compiler.h"
#include "midigenesis/mgl/parser.h"
#include "midigenesis/orchestration/form_specialist.h"
#include "mg_test_main.h"

using namespace mg;
using namespace mg::gen;

namespace {

int failures = 0;
void check(bool ok, const std::string& what) {
    if (ok) return;
    ++failures;
    std::fprintf(stderr, "FAIL %s\n", what.c_str());
}

StrategyInput input(int tonic, const char* scale, int num, int den, const std::vector<std::string>& prog, int low, int high) {
    StrategyInput in;
    in.ctx.timeMap.setMeter(0, num, den);
    in.ctx.key = {tonic, scale};
    for (int b = 0; b < 8; ++b) {
        const std::string& roman = prog[static_cast<std::size_t>(b) % prog.size()];
        const auto chord = theory::romanToChord(roman, in.ctx.key).value();
        ChordEvent e;
        e.start = in.ctx.timeMap.barToTick(b);
        e.duration = in.ctx.timeMap.ticksPerBar(b);
        e.roman = roman;
        e.root = chord.root;
        e.pitchClasses = chord.pitchClasses();
        in.ctx.chords.push_back(e);
    }
    in.startBar = 0;
    in.bars = 8;
    in.low = low;
    in.high = high;
    return in;
}

struct Where {
    int bar;
    Tick inBar, beat, half, barLength;
};
Where where(const StrategyInput& in, Tick t) {
    const auto p = in.ctx.timeMap.tickToBar(t);
    const Tick beat = in.ctx.timeMap.ticksPerBeat(p.bar);
    return {p.bar, p.tickInBar, beat, beat / 2, in.ctx.timeMap.ticksPerBar(p.bar)};
}
bool chordTone(const StrategyInput& in, Tick t, int pitch) {
    const auto& pcs = in.ctx.chordAt(t)->pitchClasses;
    return std::find(pcs.begin(), pcs.end(), pitch % 12) != pcs.end();
}
std::map<Tick, std::vector<Note>> byStart(const std::vector<Note>& notes) {
    std::map<Tick, std::vector<Note>> out;
    for (const auto& n : notes) out[n.start].push_back(n);
    return out;
}
std::vector<int> pitchesOf(const std::vector<Note>& notes) {
    std::vector<int> v;
    for (const auto& n : notes) v.push_back(n.pitch);
    std::sort(v.begin(), v.end());
    return v;
}
// Scale notes from a to b, counted: 1 = neighbours.
int scaleSteps(const StrategyInput& in, int a, int b) {
    int n = 0;
    for (int p = std::min(a, b) + 1; p <= std::max(a, b); ++p) n += theory::inScale(p, in.ctx.key.tonic, in.ctx.scale()) ? 1 : 0;
    return n;
}

// Each property check returns the first fault, empty when the notes have the property.
using Property = std::function<std::string(const StrategyInput&, const std::vector<Note>&)>;

std::string closeBlocks(const StrategyInput& in, const std::vector<Note>& notes) {
    for (const auto& [t, chord] : byStart(notes)) {
        const auto p = pitchesOf(chord);
        if (p.size() < 2 || p.size() > 3) return "a chord without two or three parts";
        for (int x : p)
            if (!chordTone(in, t, x)) return "a part outside the chord";
        for (int x = p.front(); x <= p.back(); ++x)
            if (chordTone(in, t, x) && theory::inScale(x, in.ctx.key.tonic, in.ctx.scale()) && !std::count(p.begin(), p.end(), x)) return "the parts are not neighbours";
        for (const auto& n : chord)
            if (n.duration != chord.front().duration) return "the parts do not end together";
    }
    return "";
}

std::string chorale(const StrategyInput& in, const std::vector<Note>& notes) {
    if (auto s = closeBlocks(in, notes); !s.empty()) return s;
    std::set<int> bars;
    for (const auto& n : notes) {
        const auto w = where(in, n.start);
        bars.insert(w.bar);
        if (w.inBar + n.duration > w.barLength - w.half) return "no breath before the bar line";
        if (n.duration < w.barLength - w.half) return "a chord is not held";  // one chord per bar in these inputs
    }
    return bars.size() == 8 ? "" : "a bar without a chord";
}

std::string sectionHits(const StrategyInput& in, const std::vector<Note>& notes) {
    if (auto s = closeBlocks(in, notes); !s.empty()) return s;
    std::map<int, std::set<Tick>> attacks;
    for (const auto& [t, chord] : byStart(notes)) {
        const auto w = where(in, t);
        attacks[w.bar].insert(w.inBar);
        if (chord.front().duration > w.half) return "a hit longer than half a beat";
    }
    for (int b = 0; b < 8; ++b) {
        const auto w = where(in, in.ctx.barTick(b));
        const auto& a = attacks[b];
        if (std::none_of(a.begin(), a.end(), [&](Tick t) { return t % w.beat == w.half; })) return "a bar without an attack off the beat";
        if (static_cast<Tick>(a.size()) * w.half > w.barLength / 2) return "more than half of a bar sounds";
        if (b >= 2 && a != attacks[b - 2]) return "the rhythm does not repeat every two bars";
    }
    return "";
}

std::string picked(const StrategyInput& in, const std::vector<Note>& notes) {
    std::map<int, std::set<int>> shapes;
    std::map<int, std::vector<int>> thumb, fingers;
    for (const auto& [t, group] : byStart(notes)) {
        const auto w = where(in, t);
        if (group.size() != 1) return "more than one string at a time";
        if (w.inBar % w.half != 0) return "a note off the half beats";
        shapes[w.bar].insert(group.front().pitch);
        (w.inBar % w.beat == 0 ? thumb : fingers)[w.bar].push_back(group.front().pitch);
    }
    for (int b = 0; b < 8; ++b) {
        const auto w = where(in, in.ctx.barTick(b));
        const std::vector<int> shape(shapes[b].begin(), shapes[b].end());
        if (thumb[b].size() + fingers[b].size() != static_cast<std::size_t>(w.barLength / w.half)) return "a half beat without a note";
        if (shape.size() < 3 || !ii::fingerable(shape)) return "a hand cannot hold the notes of a bar";
        for (std::size_t i = 0; i < thumb[b].size(); ++i)
            if (thumb[b][i] != shape[i % 2]) return "the thumb does not alternate the two lowest notes";
        for (int p : fingers[b])
            if (p <= shape[1]) return "a finger plays a thumb string";
    }
    for (std::size_t i = 0; i < notes.size(); ++i)
        for (std::size_t j = i + 1; j < notes.size(); ++j)
            if (notes[j].start < notes[i].end() && notes[j].pitch == notes[i].pitch) return "a string sounds twice at once";
    return "";
}

std::string strummed(const StrategyInput& in, const std::vector<Note>& notes) {
    // Strokes: notes in time order; a new stroke starts with a note on a half beat.
    std::vector<std::vector<Note>> strokes;
    for (const auto& n : notes) {
        const auto w = where(in, n.start);
        if (w.inBar % w.half == 0) strokes.push_back({});
        if (strokes.empty()) return "a string before the first stroke";
        if (w.inBar % w.half >= w.half / 2) return "a string too late for its stroke";
        strokes.back().push_back(n);
    }
    std::map<int, int> down, up;
    std::vector<int> shape;
    for (const auto& s : strokes) {
        const auto w = where(in, s.front().start);
        const bool isDown = w.inBar % w.beat == 0;
        for (std::size_t i = 1; i < s.size(); ++i) {
            if (s[i].start <= s[i - 1].start) return "strings of a stroke sound at once";
            if ((s[i].pitch > s[i - 1].pitch) != isDown) return "a stroke in the wrong direction";
        }
        if (isDown) {
            ++down[w.bar];
            shape = pitchesOf(s);
            if (shape.size() < 3 || !ii::fingerable(shape)) return "a hand cannot hold the chord";
            for (int p : shape)
                if (!chordTone(in, s.front().start, p)) return "a string outside the chord";
        } else {
            ++up[w.bar];
            if (pitchesOf(s) != std::vector<int>(shape.end() - 3, shape.end())) return "an up stroke is not the three highest strings";
        }
    }
    for (int b = 0; b < 8; ++b) {
        const auto w = where(in, in.ctx.barTick(b));
        if (down[b] != static_cast<int>(w.barLength / w.beat)) return "a beat without a down stroke";
        if (up[b] < 1) return "a bar without an up stroke";
    }
    return "";
}

std::string runs(const StrategyInput& in, const std::vector<Note>& notes) {
    std::map<int, std::vector<Note>> bars;
    for (const auto& n : notes) bars[where(in, n.start).bar].push_back(n);
    for (int b = 0; b < 8; ++b) {
        const auto& v = bars[b];
        if (v.empty() || v.front().start != in.ctx.barTick(b)) return "a bar without a held note on its first beat";
        const auto w = where(in, v.front().start);
        if (!chordTone(in, v.front().start, v.front().pitch)) return "a held note outside the chord";
        if (b == 7) return v.size() == 1 ? "" : "notes after the last held note";
        if (v.size() < 2 || v.size() > 5) return "a run without one to four notes";
        if (v[1].start - v[0].end() < w.half) return "no breath before the run";
        for (std::size_t i = 1; i < v.size(); ++i) {
            const Note& next = i + 1 < v.size() ? v[i + 1] : bars[b + 1].front();
            if (v[i].duration != w.beat / 4 || v[i].end() != next.start) return "a run that is not quick and joined";
            if (scaleSteps(in, v[i].pitch, next.pitch) != 1) return "a run that does not move by step";
        }
    }
    return "";
}

std::string thirds(const StrategyInput& in, const std::vector<Note>& notes) {
    std::vector<Note> uppers;
    for (const auto& [t, pair] : byStart(notes)) {
        const auto p = pitchesOf(pair);
        if (p.size() != 2 || p[1] - p[0] < 3 || p[1] - p[0] > 9) return "the players are not a third to a sixth apart";
        if (pair[0].duration != pair[1].duration) return "the players do not move together";
        const auto w = where(in, t);
        const Note upper = pair[0].pitch == p[1] ? pair[0] : pair[1];
        if (!uppers.empty() && where(in, uppers.back().start).bar == w.bar && scaleSteps(in, uppers.back().pitch, upper.pitch) != 1) return "the upper player leaps inside a bar";
        if ((w.bar % 2 == 1) && w.inBar + upper.duration > w.barLength - w.half) return "no breath after two bars";
        uppers.push_back(upper);
    }
    return uppers.empty() ? "no notes" : "";
}

struct Case {
    const char* id;
    TrackRole role;
    Property holds;
};
const std::vector<Case>& cases() {
    static const std::vector<Case> all = {
        {"ii_brass_chorale", TrackRole::Brass, chorale},      {"ii_brass_section_hits", TrackRole::Brass, sectionHits}, {"ii_picked_guitar", TrackRole::Guitar, picked},
        {"ii_strummed_guitar", TrackRole::Guitar, strummed},  {"ii_wind_runs", TrackRole::Winds, runs},                 {"ii_wind_thirds", TrackRole::Winds, thirds},
    };
    return all;
}

void profiles() {
    const auto& reg = GeneratorRegistry::builtin();
    std::set<std::string> seen;
    check(fam::familyProfiles().size() == 3, "three family profiles");
    for (const auto& p : fam::familyProfiles()) {
        for (const auto& gap : fam::familyProfileGaps(p, reg)) check(false, gap);
        check(p.strategies.size() == 3, p.name + " has three strategies");
        check(p.name == roleName(p.role), p.name + " is the name of its role");
        std::set<std::string> own;
        for (const auto& s : reg.list())
            if (s.roles == std::vector<TrackRole>{p.role}) own.insert(s.id);
        check(own == std::set<std::string>(p.strategies.begin(), p.strategies.end()), p.name + ": the profile names every strategy written for the family");
        for (const auto& id : p.strategies) check(seen.insert(id).second, id + " is in one profile only");
        std::printf("%s:", p.name.c_str());
        for (const auto& id : p.strategies) std::printf(" %s", id.c_str());
        std::printf("\n");
    }
    check(!fam::familyProfile(TrackRole::Bass) && !fam::familyProfile(TrackRole::Lead), "other roles have no profile");

    fam::FamilyProfile planted{TrackRole::Brass, "brass", {"comp_block", "chord_tone_weighted"}};
    const auto found = fam::familyProfileGaps(planted, reg);
    check(found.size() == 2 && found[0].find("'comp_block' is generic") != std::string::npos && found[1].find("'chord_tone_weighted' is generic") != std::string::npos,
          "planted: a brass profile of generic strategies is refused, one finding each");
    planted.strategies = {"ii_brass_chorale", "no_such_strategy"};
    check(fam::familyProfileGaps(planted, reg).size() == 1, "planted: a strategy that is not in the catalog is refused");
    planted.strategies = {"ii_brass_chorale"};
    check(fam::familyProfileGaps(planted, reg).size() == 1, "planted: a profile of one strategy is refused");
}

void properties() {
    const auto& reg = GeneratorRegistry::builtin();
    struct Named {
        const char* name;
        StrategyInput in;
    };
    const std::vector<Named> inputs = {
        {"4/4", input(2, "minor", 4, 4, {"i", "VI", "III", "VII"}, 48, 84)},
        {"3/4", input(4, "major", 3, 4, {"I", "IV", "V", "I"}, 48, 84)},
        {"6/8", input(2, "minor", 6, 8, {"i", "VI", "III", "VII"}, 48, 84)},
        {"one octave", input(2, "minor", 4, 4, {"i", "VI", "III", "VII"}, 60, 72)},
    };
    for (const auto& c : cases()) {
        for (const auto& named : inputs) {
            StrategyInput in = named.in;
            in.role = c.role;
            const std::string what = std::string(c.id) + " in " + named.name;
            std::set<std::string> different;
            for (std::uint64_t seed = 1; seed <= 5; ++seed) {
                const auto a = reg.run(c.id, in, RandomStream(seed)), b = reg.run(c.id, in, RandomStream(seed));
                if (!a || !b) {
                    check(false, what + ": " + (a ? b : a).error().message);
                    break;
                }
                const auto& notes = a.value();
                check(catalogFingerprint(notes) == catalogFingerprint(b.value()), what + ": the same seed gives the same notes");
                different.insert(catalogFingerprint(notes));
                for (const auto& n : notes) {
                    const bool inside = n.start >= 0 && n.duration > 0 && n.end() <= in.ctx.barTick(8) && n.pitch >= in.low && n.pitch <= in.high;
                    check(inside, what + ": every note is inside the bars and the register");
                    check(theory::inScale(n.pitch, in.ctx.key.tonic, in.ctx.scale()), what + ": every note is in the key");
                }
                const auto fault = c.holds(in, notes);
                check(fault.empty(), what + ", seed " + std::to_string(seed) + ": " + fault);
            }
            check(different.size() >= 2, what + ": five seeds give at least two results");
        }
        StrategyInput in = inputs[0].in;
        in.role = TrackRole::Chords;
        const auto generic = reg.run("comp_block", in, RandomStream(1));
        check(generic && !c.holds(in, generic.value()).empty(), std::string(c.id) + ": the check refuses the generic comp_block");
        in = inputs[0].in;
        in.role = c.role;
        in.high = in.low + 7;
        const auto narrow = reg.run(c.id, in, RandomStream(1));
        check(!narrow && narrow.error().code == "idiom.infeasible", std::string(c.id) + ": a register under an octave is refused");
    }
}

void labAndSong() {
    for (const auto& p : fam::familyProfiles()) {
        LabBrief brief;
        brief.id = "family";
        brief.question = "q";
        brief.hypothesis = "h";
        brief.author = "test";
        LabTarget target;
        target.metric = "rhythm.syncopation";
        target.origin = "explicit";
        brief.targets = {target};
        brief.space.role = p.role;
        brief.space.seeds = {1};
        const auto report = runLabCycle(brief);
        if (!report) {
            check(false, "lab cycle for " + p.name + ": " + report.error().message);
        } else {
            std::set<std::string> tried;
            for (const auto& c : report.value().candidates) tried.insert(c.strategy);
            check(tried == std::set<std::string>(p.strategies.begin(), p.strategies.end()), "a lab brief with only the role " + p.name + " tries the family's strategies");
        }

        ComposeRequest r;
        r.title = "Family";
        r.preset = "progressive_trance";
        r.sections = {{"drop", "drop", 4, 0.8}};
        r.seed = 7;
        r.roles = {TrackRole::Bass, p.role};
        r.strategyOverride[p.role] = p.strategies.front();
        const auto song = composeSong(r);
        if (!song) {
            check(false, "song with " + p.name + ": " + song.error().message);
            continue;
        }
        const auto& tracks = song.value().tracks;
        const auto t = std::find_if(tracks.begin(), tracks.end(), [&](const Track& x) { return x.role == p.role; });
        check(t != tracks.end() && t->engine == p.strategies.front() && !t->notes.empty(), "the song's " + p.name + " plays " + p.strategies.front());
    }
}

void oldPicksStay(TrackRole role, const std::string& mg247) {
    const auto& reg = GeneratorRegistry::builtin();
    const std::string name = roleName(role);
    // `--engine-family contrast` before MG-1546: the MG-247 strategy, and no pick when the track already plays it.
    check(familyEngine(reg, EngineFamily::Contrast, role, "comp_block") == std::optional<std::string>(mg247), name + ": first contrast pick");
    check(!familyEngine(reg, EngineFamily::Contrast, role, mg247), name + ": second contrast pick");

    auto plan = mgl::parseText("MGL 1\nPPQ 96\nKEY C_MAJOR\nMETER 4/4\nSECTION A 4 BARS\nSECTION B 4 BARS\nHARMONY { C | Am | F | G }\n"
                               "TRACK PART { ENGINE comp_block; ROLE " + name + "; REGISTER C3..C5 }\n");
    check(plan.ok(), name + ": plan");
    if (!plan.ok()) return;
    mgl::Project project;
    project.plan = *plan.document;
    auto compiled = mgl::compile(project.plan);
    check(compiled.ok(), name + ": compile");
    if (!compiled.ok()) return;
    project.score = *compiled.composition;
    auto state = orch::CompositionState::create(project);
    check(state.ok(), name + ": state");
    if (!state.ok()) return;

    std::vector<std::string> before, grown;  // what the form role may choose for a contrast on this track
    for (const auto& s : reg.list()) {
        if (std::find(s.roles.begin(), s.roles.end(), role) == s.roles.end()) continue;
        if (s.category == "form" || s.category == "transition" || s.id == "comp_block") continue;
        grown.push_back(s.id);
        if (!fam::pickedOnlyByName(s.id)) before.push_back(s.id);
    }
    check(grown.size() == before.size() + 2 && !before.empty(), name + ": two strategies are picked only by name");
    int moved = 0;
    for (std::uint64_t seed = 1; seed <= 40; ++seed) {
        orch::FormRequest q;
        q.device = "contrast";
        q.section = "B";
        q.reference = "A";
        q.track = "PART";
        q.candidates = 1;
        orch::RoleContext ctx;
        ctx.seed = seed;
        const auto r = orch::proposeForm(*state.state->current(), q, ctx);
        std::vector<std::string> tried = r.dropped;  // "<strategy> seed <n>: <reason>"
        for (const auto& c : r.candidates) tried.push_back(c.strategy + " seed");
        const std::string first = before[static_cast<std::size_t>(seed % before.size())];
        bool startsAsBefore = false, onlyOld = !tried.empty();
        for (const auto& t : tried) {
            const std::string id = t.substr(0, t.find(' '));
            startsAsBefore = startsAsBefore || id == first;
            onlyOld = onlyOld && !fam::pickedOnlyByName(id);
        }
        check(startsAsBefore && onlyOld, name + ": form proposal, seed " + std::to_string(seed));
        moved += grown[static_cast<std::size_t>(seed % grown.size())] != first ? 1 : 0;
    }
    check(moved > 0, name + ": the planted grown list picks otherwise");
}

}  // namespace

MG_TEST_MAIN(family_strategies_check) {
    profiles();
    properties();
    labAndSong();
    oldPicksStay(TrackRole::Brass, "ii_brass_call_response");
    oldPicksStay(TrackRole::Guitar, "ii_guitar_voicing");
    oldPicksStay(TrackRole::Winds, "ii_wind_breath");
    if (failures) {
        std::fprintf(stderr, "family_strategies_check: %d failure(s)\n", failures);
        return 1;
    }
    std::printf("family_strategies_check: OK\n");
    return 0;
}
