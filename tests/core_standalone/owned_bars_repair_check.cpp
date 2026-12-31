// MG-5404: the program's own repairs of bars whose first note starts a little early. Such a note belongs to the bars that are written
// again: when it goes, that is no change outside them. The early first note of the bar after them is not theirs: changing it is refused.
// Cases: revision, transition, form, return, loop, arms, side, bass, voices, drums, strings, variant (first argument); the second argument is the fixture
// folder. Offline, no Qt, nothing sent, no model.
#include "mg_test_main.h"

#include <algorithm>
#include <cstdio>
#include <fstream>
#include <functional>
#include <optional>
#include <sstream>
#include <string>
#include <utility>
#include <vector>

#include "../../src/orchestration/specialists/revision_checks.h"
#include "midigenesis/core/owned_bars.h"
#include "midigenesis/generators/edit.h"
#include "midigenesis/mgl/compiler.h"
#include "midigenesis/mgl/parser.h"
#include "midigenesis/mgl/transaction.h"
#include "midigenesis/orchestration/autonomous_mode.h"
#include "midigenesis/orchestration/autonomy_loop.h"
#include "midigenesis/orchestration/bass_specialist.h"
#include "midigenesis/orchestration/counterpoint_specialist.h"
#include "midigenesis/orchestration/critique_iteration.h"
#include "midigenesis/orchestration/form_specialist.h"
#include "midigenesis/orchestration/independent_critic.h"
#include "midigenesis/orchestration/inline_correction.h"
#include "midigenesis/orchestration/orchestrator.h"
#include "midigenesis/orchestration/percussion_specialist.h"
#include "midigenesis/orchestration/region_instructions.h"
#include "midigenesis/orchestration/result_ingestion.h"
#include "midigenesis/orchestration/revision_arms.h"
#include "midigenesis/orchestration/revision_specialist.h"
#include "midigenesis/orchestration/state.h"
#include "midigenesis/orchestration/task_assignment.h"
#include "midigenesis/orchestration/transition_specialist.h"
#include "midigenesis/orchestration/variant_jobs.h"
#include "midigenesis/workspace/request_journal.h"
#include "session_mode_fixture.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)

namespace {
using namespace mg;

constexpr Tick kBar = 384;  // PPQ 96, 4/4
std::string fixtures;

std::optional<mgl::Project> compiled(const std::string& text) {
    const auto parsed = mgl::parseText(text);
    if (!parsed.ok()) return std::nullopt;
    mgl::CompileOptions o;
    o.seed = 3;
    auto made = mgl::compile(*parsed.document, o);
    if (!made.ok()) return std::nullopt;
    return mgl::Project{*parsed.document, *made.composition};
}
std::string fixtureText() {
    std::ifstream in(fixtures + "/mgl/transaction/project.mgl", std::ios::binary);
    std::stringstream text;
    text << in.rdbuf();
    std::string s = text.str();
    s.erase(std::remove(s.begin(), s.end(), '\r'), s.end());
    return s;
}
// Sections of four bars; bar 4 closes on the tonic. One melody.
std::optional<mgl::Project> melody(bool third = true) {
    return compiled("MGL 1\nPPQ 96\nKEY C_MAJOR\nMETER 4/4\nSECTION A 4 BARS { ENERGY 0.3 }\nSECTION B 4 BARS { ENERGY 0.8 }\n" +
                    std::string(third ? "SECTION C 4 BARS { ENERGY 0.5 }\n" : "") +
                    "HARMONY main { C | Am | F | C }\nTRACK LEAD { ENGINE contour_arch; ROLE lead; REGISTER C5..C6 }\n");
}
Track& track(Composition& c, const std::string& name) {
    return *std::find_if(c.tracks.begin(), c.tracks.end(), [&](const Track& t) { return t.name == name; });
}
bool holds(Composition& c, const std::string& name, const Note& n) {
    const auto& notes = track(c, name).notes;
    return std::find(notes.begin(), notes.end(), n) != notes.end();
}
// A first note of 1-based `bar` that starts 2 ticks early.
Note plant(Composition& c, const std::string& name, int bar, int pitch) {
    Note n;
    n.id = c.allocateId();
    n.start = (bar - 1) * kBar - 2;
    n.duration = 60;
    n.pitch = pitch;
    track(c, name).notes.push_back(n);
    track(c, name).sortEvents();
    return n;
}
bool regenerate(mgl::Project& p, const std::string& name, int bar, std::uint64_t seed = 7) {
    mgl::TxOp op;
    op.kind = mgl::TxOpKind::RegeneratePhrase;
    op.track = name;
    op.from = op.to = bar;
    op.seed = seed;
    mgl::Transaction tx;
    tx.baseRevision = mgl::revisionOf(p);
    tx.ops.push_back(op);
    return mgl::applyTransaction(p, tx).ok;
}
bool says(const std::vector<std::string>& lines, const std::string& what) {
    for (const auto& l : lines) std::printf("  dropped: %s\n", l.c_str());
    return std::any_of(lines.begin(), lines.end(), [&](const std::string& l) { return l.find(what) != std::string::npos; });
}

// ---------------- the specialists ----------------
int revision() {
    auto base = compiled(fixtureText());
    CHECK(base);
    const Note own = plant(base->score, "BASS", 2, 47), next = plant(base->score, "BASS", 3, 47);
    mgl::Project after = *base;
    CHECK(regenerate(after, "BASS", 2) && !holds(after.score, "BASS", own) && holds(after.score, "BASS", next));
    CHECK(orch::detail::outsideUnchanged(base->score, after.score, "BASS", kBar, 2 * kBar));
    Composition wrong = after.score;
    for (auto& n : track(wrong, "BASS").notes)
        if (n.id == next.id) n.pitch = 48;
    CHECK(!orch::detail::outsideUnchanged(base->score, wrong, "BASS", kBar, 2 * kBar));

    // The specialist: no attempt on a bar with an early first note is thrown away as a change outside it.
    const auto snap = orch::buildSnapshot(*base, {}, 1, 0);
    orch::CriticReport report;
    orch::CriticFinding f;
    f.id = "melody.range_usage@bar1";
    f.metric = "melody.range_usage";
    f.kind = "bar";
    f.bar = 2;
    f.bars = 1;
    f.deviation = 1;
    for (const auto& n : track(base->score, "BASS").notes)
        if (n.start >= kBar && n.start < 2 * kBar) f.noteIds.push_back(n.id);
    report.findings = {f};
    const auto res = orch::proposeRevisions(snap, report);
    for (const auto& r : res.rejected) std::printf("  rejected %s: %s\n", r.candidate.c_str(), r.reason.c_str());
    CHECK(res.candidates.size() + res.rejected.size() > 0);  // it was tried
    CHECK(std::none_of(res.rejected.begin(), res.rejected.end(), [](const auto& r) { return r.reason == "notes outside the window changed"; }));
    return 0;
}

int transition() {
    auto base = melody(false);
    CHECK(base);
    const Note own = plant(base->score, "LEAD", 4, 73), next = plant(base->score, "LEAD", 5, 75);
    orch::TrRequest q;
    q.into = "B";
    q.track = "LEAD";
    q.candidates = 2;
    const auto res = orch::proposeTransitions(orch::buildSnapshot(*base, {}, 1, 0), q);
    CHECK(!says(res.dropped, "notes outside the window changed") && !says(res.dropped, "or the window"));
    CHECK(res.ok() && !res.candidates.empty());
    mgl::Project p = *base;
    auto tx = res.candidates.front().transaction;
    tx.baseRevision = mgl::revisionOf(p);
    CHECK(mgl::applyTransaction(p, tx).ok);
    CHECK(!holds(p.score, "LEAD", own) && holds(p.score, "LEAD", next));
    for (const auto& n : res.candidates.front().notes) CHECK(n.id != next.id);  // it is not a note of the window
    return 0;
}

int form() {
    auto base = melody();
    CHECK(base);
    const Note own = plant(base->score, "LEAD", 5, 73), next = plant(base->score, "LEAD", 9, 75);
    orch::FormRequest q;
    q.device = "contrast";
    q.section = "B";
    q.reference = "A";
    q.track = "LEAD";
    q.candidates = 1;
    const auto res = orch::proposeForm(orch::buildSnapshot(*base, {}, 1, 0), q);
    CHECK(!says(res.dropped, "notes outside the target section changed"));
    CHECK(res.ok() && !res.candidates.empty());
    mgl::Project p = *base;
    auto tx = res.candidates.front().transaction;
    tx.baseRevision = mgl::revisionOf(p);
    CHECK(mgl::applyTransaction(p, tx).ok);
    CHECK(!holds(p.score, "LEAD", own) && holds(p.score, "LEAD", next));
    return 0;
}

// The next section's early first note is out of the bass register. A line for this section is not measured by it.
int bass() {
    const auto plain = compiled(fixtureText());
    CHECK(plain);
    orch::BassRequest q;
    q.section = "A";
    const auto was = orch::proposeBassLines(orch::buildSnapshot(*plain, {}, 1, 0), q);
    CHECK(was.ok() && !was.candidates.empty());
    mgl::Project early = *plain;
    const Note next = plant(early.score, "BASS", 3, 90);
    const auto res = orch::proposeBassLines(orch::buildSnapshot(early, {}, 1, 0), q);
    CHECK(!says(res.dropped, "notes outside the register"));
    CHECK(res.ok() && !res.candidates.empty());
    for (const auto& c : res.candidates)
        for (const auto& n : c.notes) CHECK(n.id != next.id);
    return 0;
}

const char* kEnsemble =
    "MGL 1\nPPQ 96\nTEMPO 90\nKEY C_MAJOR\nMETER 4/4\nSECTION A 4 BARS\nSECTION B 4 BARS\nHARMONY main { C | Am | F | G }\n"
    "TRACK LEAD { ENGINE contour_arch; ROLE lead; REGISTER C5..C6; SECTIONS B }\nTRACK STRINGS { ENGINE cpx_second_species; ROLE strings; REGISTER C3..C6 }\n"
    "TRACK DRUMS { ENGINE drums_rock; ROLE drums; CHANNEL 10 }\n";
template <class Candidates>
bool lacks(const Candidates& candidates, const std::vector<Note>& planted) {
    for (const auto& c : candidates)
        for (const auto& n : c.notes)
            for (const auto& p : planted)
                if (n.id == p.id) return false;
    return true;
}

// Two voices for section A. Section B opens with a chord of three early notes: that is no third voice of A.
int voices() {
    auto base = compiled(kEnsemble);
    CHECK(base);
    orch::CpRequest q;
    q.track = "STRINGS";
    q.section = "A";
    const auto was = orch::proposeCounterpoint(orch::buildSnapshot(*base, {}, 1, 0), q);
    CHECK(was.ok());
    says(was.dropped, "");
    std::vector<Note> next;
    for (const int pitch : {49, 54, 85}) next.push_back(plant(base->score, "STRINGS", 5, pitch));
    const auto res = orch::proposeCounterpoint(orch::buildSnapshot(*base, {}, 1, 0), q);
    // One engine (cpx_invertible_octave) gives A no two voices in the plain song either. The early chord adds no refusal of its own.
    says(res.dropped, "");
    CHECK(res.dropped == was.dropped);
    CHECK(res.ok() && !res.candidates.empty() && res.candidates.size() == was.candidates.size() && lacks(res.candidates, next));
    return 0;
}

// A groove for section A. The early first hit of section B is on no drum key: A's groove can still be played.
int drums() {
    auto base = compiled(kEnsemble);
    CHECK(base);
    orch::PercRequest q;
    q.section = "A";
    CHECK(orch::proposeGrooves(orch::buildSnapshot(*base, {}, 1, 0), q).ok());
    const Note next = plant(base->score, "DRUMS", 5, 90);
    const auto res = orch::proposeGrooves(orch::buildSnapshot(*base, {}, 1, 0), q);
    CHECK(!says(res.dropped, "perc.unmapped_key"));
    CHECK(res.ok() && !res.candidates.empty());
    for (const auto& c : res.candidates)
        for (const auto& n : c.hits) CHECK(n.id != next.id);
    return 0;
}

// Strings for section A. The first note of B is out of their range; and the lead, which is silent in A, opens B a little early at the
// height of the strings: neither says anything about A.
int strings() {
    const auto plain = compiled(kEnsemble);
    CHECK(plain);
    orch::OrcRequest q;
    q.track = "STRINGS";
    q.section = "A";
    const auto was = orch::proposeOrchestration(orch::buildSnapshot(*plain, {}, 1, 0), q);
    CHECK(was.ok() && !was.candidates.empty());
    mgl::Project high = *plain;
    const Note next = plant(high.score, "STRINGS", 5, 120);
    const auto res = orch::proposeOrchestration(orch::buildSnapshot(high, {}, 1, 0), q);
    CHECK(!says(res.dropped, "orc.range"));
    CHECK(res.ok() && !res.candidates.empty() && lacks(res.candidates, {next}));

    std::vector<int> pitches;
    for (const auto& n : was.candidates.front().notes) pitches.push_back(n.pitch);
    std::sort(pitches.begin(), pitches.end());
    mgl::Project lead = *plain;
    plant(lead.score, "LEAD", 5, pitches[pitches.size() / 2]);
    const auto beside = orch::proposeOrchestration(orch::buildSnapshot(lead, {}, 1, 0), q);
    CHECK(!says(beside.dropped, "orc.masking"));
    CHECK(beside.ok() && beside.candidates.size() == was.candidates.size());
    return 0;
}

// A returning section and an open ending are plan revisions: the song is made again and compared outside the section.
int formReturn() {
    for (const std::string device : {"return", "open"}) {
        const auto plain = melody();
        CHECK(plain);
        orch::FormRequest q;
        q.device = device;
        q.section = "B";
        if (device == "return") {
            q.reference = "A";
            q.track = "LEAD";
        }
        const auto was = orch::proposeForm(orch::buildSnapshot(*plain, {}, 1, 0), q);
        std::printf("  %s without early notes: %s %s\n", device.c_str(), was.error.code.c_str(), was.error.message.c_str());
        CHECK(was.ok());  // the material suits the device
        mgl::Project early = *plain;
        plant(early.score, "LEAD", 5, 73);
        const auto res = orch::proposeForm(orch::buildSnapshot(early, {}, 1, 0), q);
        std::printf("  %s with an early first note: %s %s\n", device.c_str(), res.error.code.c_str(), res.error.message.c_str());
        CHECK(res.ok());
        // The early first note of the section after it is lost when the song is made again: refused.
        plant(early.score, "LEAD", 9, 75);
        const auto lost = orch::proposeForm(orch::buildSnapshot(early, {}, 1, 0), q);
        CHECK(!lost.ok() && lost.error.code == "orch.form.infeasible");
    }
    return 0;
}

// ---------------- the autonomous loop ----------------
class Bar2 : public orch::FaultLocator {
public:
    std::function<bool()> beforeRepair;  // what the person does before a repair
    bool done = true;
    std::string name() const override { return "bar2"; }
    std::optional<orch::LocatedFault> locate(const orch::LoopEvaluation&) override {
        if (beforeRepair && !beforeRepair()) done = false;
        orch::LocatedFault f;
        f.checkId = "located.00";
        f.track = "BASS";
        f.fromBar = f.toBar = 2;
        return f;
    }
};
// The code of the second repair. The first one leaves bar 2 with two notes, the first of them early. If asked, the person locks this
// note in the draft before the second repair (the loop itself may not lock anything).
int secondRepair(bool locked, std::string& code) {
    ws::MemoryWorkspaceStore store;
    ws::IdGenerator ids;
    ws::WorkspaceService song = ws::WorkspaceService::create(store, "auto", ids).take();
    auto person = ws::DocumentBridge::attach(song);
    CHECK(person.ok() && person.value().edit(mgtest::modeSong(), "seed").ok());
    CHECK(song.createBranch("draft-auto", ws::BranchKind::Draft, "main", ws::Actor::user()).ok());
    orch::SessionService sessions(store, ids, mgtest::StepClock{});
    ws::RequestJournal journal(store, ids, mgtest::StepClock{});
    orch::AutonomousMode autonomy(song, sessions, journal, ids, mgtest::StepClock{});
    const auto sid = mgtest::createModeSession(sessions, ws::SessionMode::Autonomous, "draft-auto");
    CHECK(sid.ok() && autonomy.start(sid.value(), {10, 3600, 0}, orch::AcceptancePolicy::StageValid, orch::TaskActor::user(), "run").ok());
    Bar2 locator;
    orch::LoopOptions o;
    o.planText = fixtureText();
    const std::string chordLock = "; LOCK BAR 2";  // the draft holds no locked chord, and the loop may not lock one
    const auto lockAt = o.planText.find(chordLock);
    CHECK(lockAt != std::string::npos);
    o.planText.erase(lockAt, chordLock.size());
    o.located = {{"BASS", 2, 2, "note_count", 127, 0, 0}};  // bar 2 is to be empty: fewer notes are better, the bass engine never gets there
    o.maxIterations = 2;
    o.locator = &locator;
    o.candidateHook = [&](mgl::Project& p, int iteration) {
        if (iteration != 1) return;
        auto& notes = track(p.score, "BASS").notes;
        std::erase_if(notes, [](const Note& n) { return n.start >= kBar && n.start < 2 * kBar; });
        Note second;
        second.id = p.score.allocateId();
        second.start = kBar + 192;
        second.duration = 90;
        second.pitch = 45;
        notes.push_back(second);
        plant(p.score, "BASS", 2, 45);
    };
    int locks = 0;
    if (locked)
        locator.beforeRepair = [&] {
            auto draft = ws::DocumentBridge::attach(song, "draft-auto");
            if (!draft.ok()) return false;
            Composition c = draft.value().score();
            const int before = locks;
            for (auto& t : c.tracks)
                for (auto& n : t.notes)
                    if (t.name == "BASS" && n.start == kBar - 2 && !n.locked) {
                        n.locked = true;
                        ++locks;
                    }
            return locks == before || draft.value().edit(c, "lock").ok();
        };
    orch::AutonomyLoop loop(song, sessions, autonomy);
    const auto r = loop.run(sid.value(), o);
    if (!r.ok()) std::printf("  %s: %s\n", r.error().code.c_str(), r.error().message.c_str());
    CHECK(r.ok() && locator.done && locks == (locked ? 1 : 0));
    bool kept = false, repaired = false;
    for (const auto& s : r->steps) {
        std::printf("  %d %s code=%s reason=%s\n", s.iteration, s.kind.c_str(), s.code.c_str(), s.reason.c_str());
        if (s.iteration == 1 && s.kind == "select") kept = s.code.empty();
        if (s.iteration == 2 && s.kind == "repair") {
            repaired = true;
            code = s.code;
        }
    }
    CHECK(kept && repaired);  // the song with the early first note is the one that the second repair works on
    return 0;
}
int loop() {
    std::string code;
    if (secondRepair(false, code)) return 1;
    CHECK(code.empty());  // not span_leak
    if (secondRepair(true, code)) return 1;
    CHECK(code == "lock");
    return 0;
}

// ---------------- the located repair arm and the count of side damage ----------------
int arms() {
    auto start = compiled(fixtureText());
    CHECK(start);
    orch::LocatedConstraint c{"BASS", 2, 2, "note_count", 127, 0, 0};
    const auto natural = orch::constraintDistance(c, start->plan, start->score);
    CHECK(natural.ok() && natural.value() > 0);
    c.lo = c.hi = natural.value();
    const Note own = plant(start->score, "BASS", 2, 47), next = plant(start->score, "BASS", 3, 47);
    CHECK(orch::constraintDistance(c, start->plan, start->score).value() == 1);  // its own early note counts, the next bar's does not
    orch::ArmOptions o;
    o.rounds = 1;
    auto rec = orch::runArm(orch::RevisionArm::LocatedRepair, "early", *start, c, o);
    CHECK(rec.ok() && rec.value().rounds.size() == 1);
    std::printf("  round 1: %s distance %d\n", rec.value().rounds[0].refusal.c_str(), rec.value().rounds[0].distance);
    CHECK(rec.value().rounds[0].refusal.empty() && rec.value().rounds[0].accepted && rec.value().satisfied);
    CHECK(!holds(rec.value().best->score, "BASS", own) && holds(rec.value().best->score, "BASS", next));
    o.candidateHook = [&](Composition& song) {
        for (auto& n : track(song, "BASS").notes)
            if (n.id == next.id) n.pitch = 48;
    };
    rec = orch::runArm(orch::RevisionArm::LocatedRepair, "early", *start, c, o);
    CHECK(rec.ok() && rec.value().rounds[0].refusal == "span_leak");
    return 0;
}

int side() {
    auto base = compiled(fixtureText());
    CHECK(base);
    plant(base->score, "BASS", 2, 47);
    const Note next = plant(base->score, "BASS", 3, 47);
    mgl::Project after = *base;
    CHECK(regenerate(after, "BASS", 2));
    CHECK(orch::iterationCollateralNotes(base->score, after.score, "BASS", 2, 1) == 0);
    for (auto& n : track(after.score, "BASS").notes)
        if (n.id == next.id) n.pitch = 48;
    CHECK(orch::iterationCollateralNotes(base->score, after.score, "BASS", 2, 1) == 1);
    return 0;
}

// ---------------- what a role drafts and what a person corrects ----------------
int variant() {
    auto base = compiled(fixtureText());
    CHECK(base);
    const Note own = plant(base->score, "BASS", 2, 47), next = plant(base->score, "BASS", 3, 47);
    orch::TaskAssignment a;
    a.role = "bass_specialist";
    a.scope.region.song = false;
    a.scope.region.fromBar = a.scope.region.toBar = 2;
    a.scope.tracks = {"BASS"};
    orch::VariantWork w;
    w.base.envelope.score = base->score;
    w.tracks = {"BASS"};
    w.scope = orch::ingestScopeOf(a);
    w.seed = 7;
    const auto product = orch::nativeVariantGenerator()(w);
    CHECK(product.ok());
    const auto r = orch::ingestRoleResultJson(base->score, w.scope, product.value().roleResult);
    for (const auto& i : r.issues) std::printf("  %s %s: %s\n", i.code.c_str(), i.path.c_str(), i.message.c_str());
    CHECK(r.outcome == orch::IngestOutcome::Accepted && r.candidate);
    Composition made = *r.candidate;
    CHECK(!holds(made, "BASS", own) && holds(made, "BASS", next));
    // The same change for bar 3 alone, and a change of bar 3's early first note for bar 2: refused.
    a.scope.region.fromBar = a.scope.region.toBar = 3;
    CHECK(orch::ingestRoleResultJson(base->score, orch::ingestScopeOf(a), product.value().roleResult).outcome == orch::IngestOutcome::Quarantined);
    orch::NotePatch other;
    other.remove = {next.id};
    CHECK(orch::checkNotePatch(base->score, w.scope, other).outcome == orch::IngestOutcome::Quarantined);

    // A correction of every note of bar 2 leaves bar 3's early first note alone. It was refused as a whole because of that note.
    orch::RegionInstruction in;
    in.text = "softer";
    in.fromBar = in.toBar = 2;
    in.tracks = {"BASS"};
    const auto soft = orch::nativeCorrectionPatch(base->score, in, {orch::NativeCorrectionKind::Velocity, -10});
    CHECK(soft.ok() && !soft.value().patch.modify.empty());
    const auto checked = orch::checkInstructionPatch(base->score, in, soft.value().patch);
    CHECK(checked.outcome == orch::IngestOutcome::Accepted && checked.candidate);
    Composition softer = *checked.candidate;
    CHECK(holds(softer, "BASS", next));
    return 0;
}

}  // namespace

MG_TEST_MAIN_ARGS(owned_bars_repair_check, int argc, char** argv) {
    const std::string name = argc > 1 ? argv[1] : "";
    fixtures = argc > 2 ? argv[2] : "";
    const std::vector<std::pair<std::string, int (*)()>> cases{{"revision", revision}, {"transition", transition}, {"form", form},
                                                               {"return", formReturn}, {"loop", loop},             {"arms", arms},
                                                               {"side", side},         {"bass", bass},             {"voices", voices},
                                                               {"drums", drums},       {"strings", strings},       {"variant", variant}};
    for (const auto& [id, run] : cases) {
        if (id != name) continue;
        if (run()) return 1;
        std::printf("owned_bars_repair_check %s: OK\n", name.c_str());
        return 0;
    }
    std::fprintf(stderr, "owned_bars_repair_check: unknown case '%s'\n", name.c_str());
    return 2;
}
