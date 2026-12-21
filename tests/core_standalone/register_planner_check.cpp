// MG-638 Qt-free whole-mix register planner check: links only mg_core and runs in every preset including core-only.
// Usage: register_planner_check <tests/fixtures/mgl/register_planner> ; prints "register_planner_check: OK" on success.
#include "mg_test_main.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <map>
#include <optional>
#include <sstream>
#include <string>
#include <type_traits>
#include <vector>

#include "midigenesis/analysis/analysis.h"
#include "midigenesis/arrange/register_planner.h"
#include "midigenesis/generators/math.h"
#include "midigenesis/mgl/ast.h"
#include "midigenesis/mgl/compiler.h"
#include "midigenesis/mgl/format.h"
#include "midigenesis/mgl/parser.h"
#include "midigenesis/mgl/register_plan.h"
#include "midigenesis/theory/theory.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)
#define CHECK_MSG(x, msg) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s [%s] (%s:%d)\n", #x, std::string(msg).c_str(), __FILE__, __LINE__); return 1; } } while (0)

namespace fs = std::filesystem;
using namespace mg;

namespace {

std::string readFile(const fs::path& p) {
    std::ifstream in(p, std::ios::binary);
    std::ostringstream ss;
    ss << in.rdbuf();
    return ss.str();
}

std::optional<mgl::Document> parseFile(const fs::path& p) {
    auto r = mgl::parseAny(readFile(p));
    if (!r.ok()) return std::nullopt;
    return *r.document;
}

Track makeTrack(StableId id, const std::string& name, TrackRole role, int program, int channel) {
    Track t;
    t.id = id;
    t.name = name;
    t.role = role;
    t.program = program;
    t.channel = channel;
    return t;
}

void addNote(Composition& c, Track& t, Tick start, Tick dur, int pitch) {
    Note n;
    n.id = c.allocateId();
    n.start = start;
    n.duration = dur;
    n.pitch = pitch;
    t.notes.push_back(n);
}

// Pad and keys sounding the same middle notes over a low bass: every pad/keys note collides.
Composition crowdedScore() {
    Composition c;
    c.nextId = 100;
    Track bass = makeTrack(1, "BASS", TrackRole::Bass, 33, 0);
    Track pad = makeTrack(2, "PAD", TrackRole::Pad, 89, 1);
    Track keys = makeTrack(3, "KEYS", TrackRole::Piano, 0, 2);
    Track drums = makeTrack(4, "DRUMS", TrackRole::Drums, 0, 9);
    const Tick bar = 4 * c.timeMap.ppq();
    const int padPitches[] = {57, 60, 64};
    const int keyPitches[] = {58, 62, 65};
    for (int b = 0; b < 8; ++b) {
        addNote(c, bass, b * bar, bar, 33 + (b % 2) * 2);
        for (int p : padPitches) addNote(c, pad, b * bar, bar, p);
        for (int k = 0; k < 4; ++k) addNote(c, keys, b * bar + k * bar / 4, bar / 4, keyPitches[k % 3]);
        addNote(c, drums, b * bar, bar / 8, 60);  // drums at the pad's pitch never count
    }
    c.tracks = {bass, pad, keys, drums};
    return c;
}

double metricValue(const Composition& c) {
    const auto ms = analysis::computeMetrics(c);
    const auto m = analysis::findMetric(ms, "arrangement.register_collisions");
    return m && !m->unknown ? m->value : -1.0;
}

bool insideGate(const Track& t) {
    const auto& p = *theory::instrumentForTrack(t.role, t.program).profile;
    for (const auto& n : t.notes)
        if (n.pitch < p.low || n.pitch > p.high) return false;
    return true;
}

int median(const Track& t) {
    std::vector<int> p;
    for (const auto& n : t.notes) p.push_back(n.pitch);
    std::sort(p.begin(), p.end());
    return p.empty() ? 0 : p[p.size() / 2];
}

const mgl::PlanTrackBand* trackNamed(const mgl::RegisterPlan& p, const std::string& name) {
    for (const auto& t : p.tracks)
        if (t.name == name) return &t;
    return nullptr;
}

bool registerPlanJsonSame(const mgl::RegisterPlan& p) {
    const Json j = mgl::registerPlanJson(p);
    return j["sectionsAfter"].dump() == j["sectionsBefore"].dump() && j["outsideSectionsAfter"].dump() == j["outsideSectionsBefore"].dump();
}

}  // namespace

MG_TEST_MAIN_ARGS(register_planner_check, int argc, char** argv) {
    if (argc < 2) {
        std::fprintf(stderr, "usage: register_planner_check <fixture dir>\n");
        return 2;
    }
    const fs::path dir = argv[1];

    // ---- lanes ----
    CHECK(arrange::registerLanes().size() == 4);
    CHECK(arrange::laneForRole(TrackRole::Bass).id == "low");
    CHECK(arrange::laneForRole(TrackRole::Lead).id == "melody");
    CHECK(arrange::laneForRole(TrackRole::Arpeggio).id == "high");
    CHECK(arrange::laneForRole(TrackRole::Pad).id == "mid");
    CHECK(arrange::bandText({45, 67}) == "A2..G4");

    // ---- MG-2009: the windows live in theory; the arrange names are the same entities with the same values ----
    static_assert(std::is_same_v<arrange::RegisterBand, theory::RegisterBand>);
    CHECK(&arrange::roleWindow == &theory::roleWindow);
    CHECK(&arrange::bandText == &theory::bandText);
    CHECK(&arrange::isPitchedTrack == &theory::isPitchedTrack);
    CHECK(theory::bandText(theory::RegisterBand{}).empty());
    for (TrackRole role : {TrackRole::Bass, TrackRole::Lead, TrackRole::Winds, TrackRole::Brass, TrackRole::Pad, TrackRole::Strings,
                           TrackRole::Arpeggio, TrackRole::Piano, TrackRole::Chords, TrackRole::Guitar, TrackRole::Other,
                           TrackRole::Drums, TrackRole::Percussion}) {
        theory::RegisterBand want{45, 79};
        if (role == TrackRole::Bass) want = {28, 52};
        if (role == TrackRole::Lead || role == TrackRole::Winds || role == TrackRole::Brass) want = {55, 81};
        if (role == TrackRole::Pad || role == TrackRole::Strings) want = {45, 91};
        if (role == TrackRole::Arpeggio) want = {52, 91};
        CHECK_MSG(theory::roleWindow(role) == want, roleName(role));
        Track t;
        t.role = role;
        CHECK_MSG(theory::isPitchedTrack(t) == (role != TrackRole::Drums && role != TrackRole::Percussion), roleName(role));
    }

    // ---- score: collision measure equals the product metric ----
    const Composition score = crowdedScore();
    const auto stats = arrange::registerCollisions(score);
    CHECK(stats.pitchedNotes == 8 + 24 + 32);
    CHECK(stats.collidingNotes == 24 + 32);
    CHECK(std::abs(stats.rate - metricValue(score)) < 1e-12);
    CHECK(!stats.pairs.empty());

    // ---- score: proposal lowers collisions, apply reproduces it, gate range, bass lowest ----
    const auto plan = arrange::planScoreRegisters(score);
    CHECK(plan.changed);
    CHECK(plan.after.collidingNotes < plan.before.collidingNotes);
    CHECK(plan.before.collidingNotes == stats.collidingNotes);
    CHECK(!plan.overlapsBefore.empty());
    for (const auto& t : plan.tracks) CHECK(t.shift % 12 == 0 && t.shift >= -24 && t.shift <= 24);
    const Composition applied = arrange::applyScoreRegisterPlan(score, plan);
    CHECK(arrange::registerCollisions(applied).collidingNotes == plan.after.collidingNotes);
    CHECK(std::abs(arrange::registerCollisions(applied).rate - metricValue(applied)) < 1e-12);
    for (const auto& t : applied.tracks)
        if (arrange::isPitchedTrack(t)) CHECK_MSG(insideGate(t), t.name);
    for (const auto& t : applied.tracks)
        if (arrange::isPitchedTrack(t) && t.role != TrackRole::Bass) CHECK(median(applied.tracks[0]) <= median(t));
    for (const auto& t : plan.tracks)
        if (t.shift != 0) {
            const auto w = arrange::roleWindow(t.role);
            const int m = median(applied.tracks[t.track]);
            CHECK_MSG(m >= w.low && m <= w.high, t.name);
        }
    {  // a move that would leave the role window is never proposed: keys already high can only go down or stay
        Composition high = crowdedScore();
        for (auto& n : high.tracks[2].notes) n.pitch += 12;           // keys median 74 (window A2..G5 = 45..79)
        for (auto& n : high.tracks[1].notes) n.pitch += 12;           // pad collides with keys up there
        const auto p = arrange::planScoreRegisters(high);
        for (const auto& t : p.tracks) {
            const auto w = arrange::roleWindow(t.role);
            if (t.shift != 0) CHECK_MSG(median(high.tracks[t.track]) + t.shift >= w.low && median(high.tracks[t.track]) + t.shift <= w.high, t.name);
        }
    }
    CHECK(applied.tracks[3].notes == score.tracks[3].notes);  // drums untouched
    CHECK(toJson(score).dump() == toJson(crowdedScore()).dump());  // input untouched
    CHECK(arrange::scoreRegisterPlanJson(plan).dump() == arrange::scoreRegisterPlanJson(arrange::planScoreRegisters(score)).dump());

    // ---- score: locks ----
    {
        Composition locked = crowdedScore();
        locked.tracks[1].locked = true;  // PAD
        const auto p = arrange::planScoreRegisters(locked);
        for (const auto& t : p.tracks)
            if (t.name == "PAD") CHECK(t.fixed && t.shift == 0 && t.fixedReason == "track locked");
        const auto a = arrange::applyScoreRegisterPlan(locked, p);
        CHECK(a.tracks[1].notes == locked.tracks[1].notes);
        CHECK(p.changed);  // keys can still move

        locked.tracks[2].notes[5].locked = true;  // KEYS has a locked note
        const auto q = arrange::planScoreRegisters(locked);
        for (const auto& t : q.tracks)
            if (t.name == "KEYS") CHECK(t.fixed && t.shift == 0 && t.fixedReason == "has locked notes");
        // bass alone may not climb into the middle: nothing to gain, so no change
        CHECK(!q.changed);
        CHECK(toJson(arrange::applyScoreRegisterPlan(locked, q)).dump() == toJson(locked).dump());
    }

    // ---- score: empty and drums-only ----
    {
        Composition empty;
        const auto p = arrange::planScoreRegisters(empty);
        CHECK(!p.changed && p.before.rate == 0.0 && p.tracks.empty());
        Composition drums = crowdedScore();
        drums.tracks = {drums.tracks[3]};
        CHECK(arrange::registerCollisions(drums).pitchedNotes == 0);
    }

    // ---- plan: compiled fixture collision equals the metric ----
    auto crowded = parseFile(dir / "crowded.mgl");
    CHECK(crowded);
    {
        mgl::CompileOptions o;
        o.seed = 1;
        auto r = mgl::compile(*crowded, o);
        CHECK(r.ok());
        CHECK(std::abs(arrange::registerCollisions(*r.composition).rate - metricValue(*r.composition)) < 1e-12);
        for (std::size_t i = 0; i < crowded->tracks.size(); ++i) CHECK(r.composition->tracks[i].name == crowded->tracks[i].name);
    }

    // ---- plan: crowded fixture gets a layout that lowers collisions; input unchanged ----
    const std::string before = mgl::dumpCanonical(*crowded);
    const auto rp = mgl::planRegisters(*crowded);
    std::printf("%s\n", mgl::formatRegisterPlan(rp, "crowded.mgl").c_str());
    CHECK_MSG(rp.ok(), rp.errorCode);
    CHECK(mgl::dumpCanonical(*crowded) == before);
    CHECK(rp.seeds.size() == 3 && rp.beforeRates.size() == 3 && rp.afterRates.size() == 3);
    CHECK(rp.changed);
    CHECK(rp.afterMean < rp.beforeMean);
    CHECK(rp.chosen != "current");
    CHECK(!rp.overlapsBefore.empty());
    CHECK(rp.proposed.has_value() && !rp.proposedText.empty());
    for (const auto& t : rp.tracks) {
        if (!t.suggested) continue;
        const auto& st = crowded->tracks[t.track];
        const auto& gate = *theory::instrumentForTrack(t.role, st.program.value_or(theory::defaultInstrumentFor(t.role).program)).profile;
        CHECK_MSG(t.suggested->low >= gate.low && t.suggested->high <= gate.high, t.name);
    }
    std::size_t changedTracks = 0;
    for (const char* name : {"BASS", "KEYS", "PAD", "ARP", "LEAD"}) {
        CHECK_MSG(trackNamed(rp, name), name);
        if (rp.chosen.rfind("lanes", 0) == 0) CHECK_MSG(trackNamed(rp, name)->suggested, name);  // a role layout bands every engine track
        changedTracks += trackNamed(rp, name)->changed ? 1 : 0;
    }
    CHECK(changedTracks > 0);
    CHECK(rp.candidates.size() == 5);
    CHECK(trackNamed(rp, "DRUMS") == nullptr);
    // FR-003: the lanes candidate separates the sustained keys and pad
    {
        const mgl::PlanCandidate* lanes = nullptr;
        for (const auto& c : rp.candidates)
            if (c.name == "lanes") lanes = &c;
        CHECK(lanes && lanes->compiled);
        std::optional<arrange::RegisterBand> keys, pad;
        for (const auto& [i, b] : lanes->bands) {
            if (crowded->tracks[i].name == "KEYS") keys = b;
            if (crowded->tracks[i].name == "PAD") pad = b;
        }
        CHECK(keys && pad);
        const int overlap = std::min(keys->high, pad->high) - std::max(keys->low, pad->low);
        const int narrow = std::min(keys->high - keys->low, pad->high - pad->low);
        CHECK_MSG(double(overlap) <= 0.5 * double(narrow), arrange::bandText(*keys) + " vs " + arrange::bandText(*pad));
    }
    // the proposal parses, and planning it again starts from the suggested numbers
    {
        auto again = mgl::planRegistersFromSource(rp.proposedText);
        CHECK_MSG(again.ok(), again.errorCode);
        CHECK(std::abs(again.beforeMean - rp.afterMean) < 1e-12);
        CHECK(again.afterMean <= again.beforeMean);
    }
    CHECK(mgl::registerPlanJson(rp).dump() == mgl::registerPlanJson(mgl::planRegisters(*crowded)).dump());

    // ---- plan: an already layered plan is never made worse ----
    {
        auto layered = parseFile(dir / "layered.mgl");
        CHECK(layered);
        const auto p = mgl::planRegisters(*layered);
        std::printf("%s\n", mgl::formatRegisterPlan(p, "layered.mgl").c_str());
        CHECK(p.ok());
        CHECK(p.afterMean <= p.beforeMean);
        if (p.changed) CHECK(p.afterMean < p.beforeMean);
        else CHECK(p.chosen == "current" && p.proposedText == *mgl::formatText(*layered).text);
    }

    // ---- plan: theme tracks are fixed ----
    {
        auto theme = parseFile(dir / "theme_only.mgl");
        CHECK(theme);
        const auto p = mgl::planRegisters(*theme);
        CHECK_MSG(p.ok(), p.errorCode);
        const auto* vox = trackNamed(p, "VOX");
        CHECK(vox && vox->fixed && vox->fixedReason == "theme track" && !vox->suggested);
        CHECK(!p.changed);
        CHECK(p.beforeMean == 0.0);
    }

    // ---- plan: errors ----
    {
        auto p = mgl::planRegistersFromSource(readFile(dir / "broken.mgl"));
        CHECK(p.errorCode == "registers.parse" && !p.diagnostics.empty() && !p.proposed);
        auto bad = *crowded;
        bad.tracks[1].engine = "no_such_engine";
        CHECK(mgl::planRegisters(bad).errorCode == "registers.invalid");
        mgl::RegisterPlanOptions none;
        none.seeds = {};
        CHECK(mgl::planRegisters(*crowded, none).errorCode == "registers.seeds");
        mgl::RegisterPlanOptions four;
        four.seeds = {1, 2, 3, 4};
        CHECK(mgl::planRegisters(*crowded, four).errorCode == "registers.seeds");
    }

    // ---- convergence (T023-T025): failing candidates, no pitched parts, a current plan that does not compile ----
    {
        // Test registry: the documented catalogue plus two lead engines. "lead_fails" always fails; "lead_low_only"
        // works only while the band stays at or below C5, so layouts that lift the lead fail to compile.
        gen::GeneratorRegistry reg;
        gen::registerBuiltinStrategies(reg);
        gen::StrategyInfo always{"lead_fails", "Always fails", 1, "melody", {TrackRole::Lead}, "test engine", "original", {}};
        CHECK(reg.add(always, [](const gen::StrategyInput&, RandomStream&) -> Result<std::vector<Note>> {
                     return Result<std::vector<Note>>::fail("test.engine_failed", "test engine always fails");
                 }).ok());
        gen::StrategyInfo lowOnly{"lead_low_only", "Low lead only", 1, "melody", {TrackRole::Lead}, "test engine", "original", {}};
        CHECK(reg.add(lowOnly, [](const gen::StrategyInput& in, RandomStream&) -> Result<std::vector<Note>> {
                     if (in.high > 72) return Result<std::vector<Note>>::fail("test.too_high", "test engine refuses bands above C5");
                     std::vector<Note> notes;
                     for (int b = 0; b < in.bars; ++b) {
                         Note n;
                         n.start = in.ctx.barTick(in.startBar + b);
                         n.duration = in.ctx.barTick(in.startBar + b + 1) - n.start;
                         n.pitch = std::clamp(60, in.low, in.high);
                         notes.push_back(n);
                     }
                     return notes;
                 }).ok());
        mgl::RegisterPlanOptions o;
        o.registry = &reg;

        // T025: the current plan does not compile -> registers.compile, no proposal.
        auto failing = *crowded;
        for (auto& t : failing.tracks)
            if (t.name == "LEAD") t.engine = "lead_fails";
        auto pf = mgl::planRegisters(failing, o);
        CHECK_MSG(pf.errorCode == "registers.compile", pf.errorCode);
        CHECK(!pf.proposed && pf.proposedText.empty() && !pf.changed);

        // T023: a candidate that fails to compile is listed with its failure and never chosen.
        auto low = *crowded;
        for (auto& t : low.tracks)
            if (t.name == "LEAD") {
                t.engine = "lead_low_only";
                t.registerLow = "C3";
                t.registerHigh = "C5";
            }
        const std::string lowBefore = mgl::dumpCanonical(low);
        auto pl = mgl::planRegisters(low, o);
        CHECK_MSG(pl.ok(), pl.errorCode);
        CHECK(mgl::dumpCanonical(low) == lowBefore);
        bool sawFailure = false;
        for (const auto& c : pl.candidates)
            if (!c.compiled) {
                sawFailure = true;
                CHECK_MSG(!c.failure.empty(), c.name);
                CHECK_MSG(pl.chosen != c.name, c.name);
            }
        CHECK(sawFailure);
        CHECK(pl.afterMean <= pl.beforeMean);

        // T024: a plan without pitched parts is ok, unchanged, with a note.
        auto drumsOnly = *crowded;
        drumsOnly.tracks.erase(std::remove_if(drumsOnly.tracks.begin(), drumsOnly.tracks.end(),
                                              [](const mgl::TrackStmt& t) { return t.name != "DRUMS"; }),
                               drumsOnly.tracks.end());
        auto pd = mgl::planRegisters(drumsOnly);
        CHECK_MSG(pd.ok(), pd.errorCode);
        CHECK(!pd.changed && pd.chosen == "current" && pd.tracks.empty() && pd.beforeMean == 0.0);
        CHECK(std::any_of(pd.notes.begin(), pd.notes.end(), [](const std::string& n) { return n.find("no pitched parts") != std::string::npos; }));
    }

    // ---- MG-2591: realised collisions per section ----
    {
        auto sumOf = [](const arrange::SectionBreakdown& b) {
            std::size_t n = b.outsideSections;
            for (const auto& s : b.sections) n += s.collidingNotes;
            return n;
        };
        auto pairSums = [](const arrange::SectionBreakdown& b) {
            std::map<std::pair<std::string, std::string>, std::size_t> m;
            for (const auto& s : b.sections)
                for (const auto& q : s.pairs) m[{q.a, q.b}] += q.notes;
            return m;
        };
        // Score level: a composition without sections puts every colliding note outside; with two sections the
        // partition adds up, and the pair counts add up to the song's pair totals.
        Composition secScore = crowdedScore();
        const auto total = arrange::registerCollisions(secScore);
        auto none = arrange::registerCollisionsBySection(secScore);
        CHECK(none.sections.empty() && none.outsideSections == total.collidingNotes);
        Section s1, s2;
        s1.label = "A";
        s1.startBar = 0;
        s1.bars = 4;
        s2.label = "B";
        s2.startBar = 4;
        s2.bars = 4;
        secScore.sections = {s1, s2};
        const auto two = arrange::registerCollisionsBySection(secScore);
        CHECK(two.sections.size() == 2 && two.outsideSections == 0);
        CHECK(sumOf(two) == total.collidingNotes && total.collidingNotes > 0);
        CHECK(two.sections[0].collidingNotes > 0 && two.sections[1].collidingNotes > 0);
        std::size_t pitched = 0;
        for (const auto& s : two.sections) {
            pitched += s.pitchedNotes;
            CHECK(s.rate == (s.pitchedNotes ? double(s.collidingNotes) / double(s.pitchedNotes) : 0.0));
            for (std::size_t i = 1; i < s.pairs.size(); ++i) CHECK(s.pairs[i - 1].notes >= s.pairs[i].notes);
        }
        CHECK(pitched == total.pitchedNotes);
        std::map<std::pair<std::string, std::string>, std::size_t> songPairs;
        for (const auto& q : total.pairs) songPairs[{secScore.tracks[q.a].name, secScore.tracks[q.b].name}] += q.total();
        CHECK(pairSums(two) == songPairs);
        CHECK(std::abs(metricValue(secScore) - total.rate) < 1e-12);  // the metric is unchanged by the breakdown

        // Plan level: on every fixture that plans, the secBefore/after breakdowns add up to the compiled songs' totals.
        std::size_t planned = 0;
        for (const char* name : {"crowded.mgl", "layered.mgl", "theme_only.mgl"}) {
            auto doc = parseFile(dir / name);
            CHECK_MSG(doc.has_value(), name);
            mgl::RegisterPlanOptions o;
            o.seeds = {1};
            auto pl = mgl::planRegisters(*doc, o);
            if (!pl.ok()) continue;
            mgl::CompileOptions co;
            co.seed = 1;
            co.engineFallback = false;
            auto secBefore = mgl::compile(*doc, co);
            CHECK_MSG(secBefore.ok(), name);
            CHECK_MSG(sumOf(pl.sectionsBefore) == arrange::registerCollisions(*secBefore.composition).collidingNotes, name);
            CHECK_MSG(pl.sectionsBefore.sections.size() == secBefore.composition->sections.size(), name);
            if (pl.changed) {
                auto after = mgl::compile(*pl.proposed, co);
                CHECK_MSG(after.ok(), name);
                CHECK_MSG(sumOf(pl.sectionsAfter) == arrange::registerCollisions(*after.composition).collidingNotes, name);
            } else {
                CHECK_MSG(sumOf(pl.sectionsAfter) == sumOf(pl.sectionsBefore), name);
                CHECK_MSG(registerPlanJsonSame(pl), name);
            }
            const Json j = mgl::registerPlanJson(pl);
            CHECK_MSG(j["sectionsBefore"].isArray() && j["sectionsBefore"].size() == pl.sectionsBefore.sections.size(), name);
            CHECK_MSG(j["sectionsAfter"].isArray() && j["outsideSectionsBefore"].isNumber(), name);
            const std::string text = mgl::formatRegisterPlan(pl, "plan");
            CHECK_MSG(text.find("plan: section " + pl.sectionsBefore.sections.front().section + " notes=") != std::string::npos, name);
            CHECK_MSG((text.find("plan: section after ") != std::string::npos) == pl.changed, name);
            ++planned;
        }
        CHECK(planned >= 2);

        // Planted: the second section has a single pitched part, so it reports 0 while the crowded first reports some.
        const char* kTwo =
            "MGL 1\nCOMPOSITION \"Two sections\"\nKEY A_MINOR\nTEMPO 100\nMETER 4/4\n"
            "SECTION FULL 4 BARS { TYPE VERSE; HARMONY loop }\nSECTION THIN 4 BARS { TYPE BRIDGE; HARMONY loop }\n"
            "HARMONY loop { Am | F | C | G }\n"
            "TRACK PAD { ENGINE pad_voice_led; ROLE PAD; REGISTER C3..C5; SECTIONS FULL }\n"
            "TRACK KEYS { ENGINE comp_broken; ROLE PIANO; REGISTER C3..C5; SECTIONS FULL }\n"
            "TRACK BASS { ENGINE bass_octave; ROLE BASS; REGISTER E1..E2 }\n";
        auto planted = mgl::parseAny(kTwo);
        CHECK(planted.ok());
        mgl::RegisterPlanOptions o1;
        o1.seeds = {1};
        auto pp = mgl::planRegisters(*planted.document, o1);
        CHECK_MSG(pp.ok(), pp.errorCode);
        CHECK(pp.sectionsBefore.sections.size() == 2);
        CHECK(pp.sectionsBefore.sections[0].section == "FULL" && pp.sectionsBefore.sections[0].collidingNotes > 0);
        CHECK(pp.sectionsBefore.sections[1].section == "THIN" && pp.sectionsBefore.sections[1].collidingNotes == 0);
        CHECK(pp.sectionsBefore.sections[1].pitchedNotes > 0 && pp.sectionsBefore.sections[1].pairs.empty());
        std::printf("register_planner_check: sections FULL colliding=%zu THIN colliding=%zu\n", pp.sectionsBefore.sections[0].collidingNotes,
                    pp.sectionsBefore.sections[1].collidingNotes);
    }

    std::puts("register_planner_check: OK");
    return 0;
}
