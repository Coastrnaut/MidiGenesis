// MG-1581 proposal review guard (CAP-0208). Modes:
//   partial: backlog.cap_0208.ac01_partial_accept_of_clashing_proposal (AC-1, AC-2 merged): a proposal prepared on
//            version 1 changes Keys bars 2 and 5; version 2 changes bar 5; accepting the usable parts applies bar 2 on
//            version 2 (revalidated), keeps the bar-5 part pending, links both to the original hash in one
//            proposal.partial record and names bar 5; all-clash applies nothing; a clean proposal applies whole.
//   scope:   backlog.cap_0208.ac03_regenerate_scope_same_from_menu_and_toolbar: the toolbar's target is the menu's first
//            available target and both paths build equal requests (same target, same range line); no target -> none.
//   brief:   backlog.cap_0208.ac04_brief_plan_conflict_choice_recorded (met by MG-593/MG-674): both values shown, the
//            chosen tempo applied, the metre kept, the decision recorded with actor "user".
//   cell:    backlog.cap_0208.ac05_role_edit_conflict_one_cell: two role edits on Bass bar 3 are one conflict; the
//            chosen one is committed, the other recorded as declined (proposal.declined) with its hash and the actor.
// In-memory workspace, Qt-free, offline.
#include "mg_test_main.h"

#include <cstdio>
#include <cstdlib>
#include <string>
#include <vector>

#include "../orchestration/recheck/plan_brief_common.h"
#include "midigenesis/orchestration/contextual_actions.h"
#include "midigenesis/orchestration/proposal_review.h"
#include "midigenesis/workspace/document_bridge.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)

using namespace mg;
using namespace mg::orch;

namespace {

constexpr Tick B = 1920;  // 4/4 at 480 ppq

Composition seedSong() {
    Composition c;
    c.title = "review";
    Section s;
    s.label = "a";
    s.type = "verse";
    s.startBar = 0;
    s.bars = 8;
    c.sections = {s};
    const char* names[] = {"Bass", "Keys"};
    const TrackRole roles[] = {TrackRole::Bass, TrackRole::Piano};
    const int programs[] = {33, 0}, pitches[] = {40, 60};
    for (int t = 0; t < 2; ++t) {
        Track tr;
        tr.id = c.allocateId();
        tr.name = names[t];
        tr.role = roles[t];
        tr.channel = t;
        tr.program = programs[t];
        for (int bar = 0; bar < 8; ++bar) {
            Note n;
            n.id = c.allocateId();
            n.start = bar * B;
            n.duration = 480;
            n.pitch = pitches[t];
            n.velocity = 90;
            tr.notes.push_back(n);
        }
        c.tracks.push_back(tr);
    }
    return c;
}

const Note& noteAt(const Composition& c, const std::string& track, int bar0) {
    for (const auto& t : c.tracks)
        if (t.name == track)
            for (const auto& n : t.notes)
                if (n.start == bar0 * B) return n;
    std::abort();
}

std::vector<ws::EventRecord> eventsOf(ws::MemoryWorkspaceStore& store, const std::string& kind) {
    std::vector<ws::EventRecord> out;
    auto rd = std::move(store.read()).take();
    for (const auto& e : rd->events(100000).value())
        if (e.kind == kind) out.push_back(e);
    return out;
}

int partial() {
    ws::MemoryWorkspaceStore store;
    ws::IdGenerator ids;
    auto svc = ws::WorkspaceService::create(store, "review", ids).take();
    auto person = ws::DocumentBridge::attach(svc).take();
    CHECK(person.edit(seedSong(), "seed").ok());
    const ws::RevisionEnvelope v1 = svc.snapshot("main").value().envelope;
    const StableId bar2 = noteAt(v1.score, "Keys", 1).id, bar5 = noteAt(v1.score, "Keys", 4).id;

    // Version 2: the person changes Keys bar 5.
    Composition v2 = v1.score;
    for (auto& t : v2.tracks)
        for (auto& n : t.notes)
            if (n.id == bar5) n.pitch = 62;
    CHECK(person.edit(v2, "edit bar 5").ok());

    NotePatch proposal;
    proposal.modify = {NoteModify{bar2, std::nullopt, std::nullopt, std::nullopt, 100}, NoteModify{bar5, 64, std::nullopt, std::nullopt, std::nullopt}};

    // Every part clashes: nothing applied, bar 5 named.
    {
        NotePatch only5;
        only5.modify = {proposal.modify[1]};
        const auto before = svc.snapshot("main").value().revision.id;
        auto r = acceptNonClashingParts(svc, ids, "main", v1, only5, ws::Actor{}, ws::UtcTime{1700000000000});
        CHECK(!r.ok() && r.error().code == "review.all_clash" && r.error().message.find("bar 5") != std::string::npos);
        CHECK(svc.snapshot("main").value().revision.id == before);
        std::printf("all clash refused: %s\n", r.error().message.c_str());
    }

    auto r = acceptNonClashingParts(svc, ids, "main", v1, proposal, ws::Actor{}, ws::UtcTime{1700000001000});
    CHECK(r.ok());
    const PartialAccept& pa = r.value();
    CHECK(pa.split.usable.modify.size() == 1 && pa.split.usable.modify[0].id == bar2);
    CHECK(pa.split.clashing.modify.size() == 1 && pa.split.clashing.modify[0].id == bar5);
    CHECK(pa.split.clashBars == std::vector<int>{5});
    CHECK(pa.split.message.find("bar 5") != std::string::npos);
    CHECK(pa.split.sourceHash == notePatchHash(proposal));
    std::printf("partial: %s; reasons: %s\n", pa.split.message.c_str(), pa.split.reasons.front().c_str());
    const Composition head = svc.snapshot("main").value().envelope.score;
    CHECK(noteAt(head, "Keys", 1).velocity == 100);  // applied
    CHECK(noteAt(head, "Keys", 4).pitch == 62);       // the person's change stands; the clashing part was not applied
    const auto recs = eventsOf(store, kProposalPartialEvent);
    CHECK(recs.size() == 1);
    Json p = Json::parse(recs[0].payload).value();
    CHECK(p["source"].asString() == pa.split.sourceHash && p["applied"].asString() == pa.appliedHash);
    CHECK(notePatchFromJson(p["pending"]).value() == pa.split.clashing);
    CHECK(p["actor"].asString() == "user" && p["revision"].asString() == pa.commit.revision.str());

    // A clean proposal on the current version applies whole.
    NotePatch clean;
    clean.modify = {NoteModify{noteAt(head, "Bass", 6).id, std::nullopt, std::nullopt, std::nullopt, 70}};
    auto all = acceptNonClashingParts(svc, ids, "main", svc.snapshot("main").value().envelope, clean, ws::Actor{}, ws::UtcTime{1700000002000});
    CHECK(all.ok() && all.value().split.clashing.empty() && all.value().split.message.empty());
    CHECK(noteAt(svc.snapshot("main").value().envelope.score, "Bass", 6).velocity == 70);
    return 0;
}

int scope() {
    const Composition s = seedSong();
    // A bar range without notes chosen, and a context with chosen notes.
    EditorContext ranged;
    ranged.surface = ContextSurface::Timeline;
    ranged.fromBar = 3;
    ranged.toBar = 4;
    EditorContext noted;
    noted.notes = {noteAt(s, "Keys", 2).id, noteAt(s, "Keys", 3).id};
    for (const EditorContext& ctx : {ranged, noted}) {
        const auto avail = contextTargets(s, ctx);
        const auto t = toolbarTarget(avail);
        CHECK(t.has_value());
        // The menu lists selection, section, track in this order; its first enabled Regenerate entry:
        ContextTargetKind menuFirst = ContextTargetKind::Track;
        for (const auto& a : avail)
            if (a.available) {
                menuFirst = a.kind;
                break;
            }
        CHECK(*t == menuFirst);
        const auto menu = contextActionRequest(ctx, ContextActionKind::Regenerate, menuFirst, 7);
        const auto tool = contextActionRequest(ctx, ContextActionKind::Regenerate, *t, 7);
        CHECK(contextRequestToJson(menu).dump() == contextRequestToJson(tool).dump());
        auto tm = resolveContextTarget(s, menu.context, menu.target);
        auto tt = resolveContextTarget(s, tool.context, tool.target);
        CHECK(tm.ok() && tt.ok() && tm.value().label == tt.value().label);
        CHECK(contextRangeText(s, tm.value()) == contextRangeText(s, tt.value()));
        std::printf("menu and toolbar: %s (%s)\n", contextActionLabel(menu.action, menu.target).c_str(), contextRangeText(s, tm.value()).c_str());
    }
    CHECK(!toolbarTarget(contextTargets(s, EditorContext{})).has_value());
    return 0;
}

int brief() {
    const PlanDraft base = r6pb::brief();
    ws::MemoryWorkspaceStore store;
    ws::IdGenerator ids;
    auto song = ws::WorkspaceService::create(store, "brief-plan", ids).take();
    SongSessionPlanner planner(song, ids, r6pb::StepClock{});
    ai::ScriptedModelProvider p("scripted-planner", ai::claudeCapabilities(), {r6pb::reply("```mgl\n" + r6pb::plan("140", "4/4") + "```")});
    auto out = planner.run(p, base, "brief-hash");
    CHECK(out.ok() && out.value().divergences.size() == 2);
    // Review shows both values.
    const std::string shown = divergenceText(out.value().divergences[0]);
    std::printf("shown: %s\n", shown.c_str());
    CHECK(shown.find("140") != std::string::npos && shown.find("84") != std::string::npos);
    // The person chooses the plan's tempo; the metre keeps the brief.
    SessionService sessions(song.store(), ids, r6pb::StepClock{});
    DurableSessionConfig cfg;
    cfg.branch = "main";
    auto adopted = planner.adoptAndStart(out.value().attempt, out.value().draft, std::vector<std::string>{"tempo"}, cfg, sessions, TaskActor::user(), true);
    CHECK(adopted.ok());
    auto view = planner.attempt(out.value().attempt).take();
    CHECK(view && view->planValueDecisions.size() == 2);
    CHECK(view->planValueDecisions[0].field == "tempo" && view->planValueDecisions[0].decision == kDecisionPlanAccepted);
    CHECK(view->planValueDecisions[1].field == "meter" && view->planValueDecisions[1].decision == kDecisionBriefKept);
    // Who decided is recorded.
    int recorded = 0;
    {
        auto rd = std::move(store.read()).take();
        for (const auto& e : rd->events(100000).value())
            if (e.kind == kLlmPlanAdoptedEvent) {
                Json j = Json::parse(e.payload).value();
                CHECK(j["actor"].asString() == "user");
                ++recorded;
            }
    }
    CHECK(recorded == 1);
    return 0;
}

int cell() {
    ws::MemoryWorkspaceStore store;
    ws::IdGenerator ids;
    auto svc = ws::WorkspaceService::create(store, "cell", ids).take();
    auto person = ws::DocumentBridge::attach(svc).take();
    CHECK(person.edit(seedSong(), "seed").ok());
    const ws::RevisionEnvelope base = svc.snapshot("main").value().envelope;
    const Note bar3 = noteAt(base.score, "Bass", 2);
    ConcurrentProposal a, b;
    a.id = "bass_role";
    a.patch.modify = {NoteModify{bar3.id, std::nullopt, std::nullopt, std::nullopt, 70}};
    b.id = "arranger_role";
    b.patch.add = {NoteAdd{"Bass", 45, 2 * B + 960, 480, 80}};
    const std::vector<ConcurrentProposal> props{a, b};
    const auto conflicts = roleEditConflicts(base, props, IngestScope::song("review"));
    CHECK(conflicts.size() == 1);  // one conflict naming both edits
    CHECK(conflicts[0].first == "bass_role" && conflicts[0].second == "arranger_role" && !conflicts[0].reasons.empty());
    std::printf("one conflict: %s vs %s (%s %s)\n", conflicts[0].first.c_str(), conflicts[0].second.c_str(), conflicts[0].reasons[0].kind.c_str(),
                conflicts[0].reasons[0].detail.c_str());

    auto bad = chooseRoleEdit(svc, ids, "main", conflicts[0], props, "nobody", ws::Actor{}, ws::UtcTime{1700000000000});
    CHECK(!bad.ok() && bad.error().code == "review.unknown_edit");
    CHECK(eventsOf(store, kProposalDeclinedEvent).empty());

    auto choice = chooseRoleEdit(svc, ids, "main", conflicts[0], props, "arranger_role", ws::Actor{}, ws::UtcTime{1700000001000});
    CHECK(choice.ok());
    const Composition head = svc.snapshot("main").value().envelope.score;
    CHECK(noteAt(head, "Bass", 2).velocity == 90);  // the declined edit is not applied
    bool added = false;
    for (const auto& t : head.tracks)
        if (t.name == "Bass")
            for (const auto& n : t.notes) added = added || (n.start == 2 * B + 960 && n.pitch == 45);
    CHECK(added);  // the chosen edit is applied
    const auto recs = eventsOf(store, kProposalDeclinedEvent);
    CHECK(recs.size() == 1);
    Json p = Json::parse(recs[0].payload).value();
    CHECK(p["chosen"].asString() == "arranger_role" && p["declined"].asString() == "bass_role");
    CHECK(p["declinedHash"].asString() == notePatchHash(a.patch) && p["actor"].asString() == "user");
    return 0;
}

}  // namespace

MG_TEST_MAIN_ARGS(proposal_review_check, int argc, char** argv) {
    const std::string mode = argc > 1 ? argv[1] : "";
    int rc = 2;
    if (mode == "partial") rc = partial();
    else if (mode == "scope") rc = scope();
    else if (mode == "brief") rc = brief();
    else if (mode == "cell") rc = cell();
    else std::fprintf(stderr, "unknown mode '%s'\n", mode.c_str());
    if (rc == 0) std::printf("proposal_review_check %s: OK\n", mode.c_str());
    return rc;
}
