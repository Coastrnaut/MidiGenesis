// Qt-free branch switch check (MG-382): links only mg_core and runs in every preset including core-only.
// Covers: (1) round trip main -> alternative -> main keeps main's head, content hash and MG-379 undo state, every
// alternative version stays reachable, and resolving a target writes nothing; unknown and archived branches refused;
// (2) the cross-branch guard on every approval path (person's approve with origin, workbench preview, stored session
// candidate, saved candidate of the composer session / assistant) refuses work prepared for another branch even when
// both heads are the same version (0 versions, decisions, events written) and accepts it on its own branch; work without
// an origin keeps the stale rule only; candidate records without a branch keep their exact JSON; (3) pending work per
// branch (sessions, tasks, pending proposals, checkpoint drafts) from one read without writes; (4) the synchronized
// document runs no pass for its session on a foreign branch and, on return, a pass from the last head seen there;
// (5) selection carry against an independent oracle over 1,000 seeded selections.
#include "mg_test_main.h"
#include <algorithm>
#include <cstdio>
#include <optional>
#include <random>
#include <set>
#include <string>

#include "midigenesis/orchestration/edit_sync.h"
#include "midigenesis/orchestration/session_service.h"
#include "midigenesis/timeline/hierarchy.h"
#include "midigenesis/timeline/selection_carry.h"
#include "midigenesis/workspace/branch_switch.h"
#include "midigenesis/workspace/checkpoint_scheduler.h"
#include "midigenesis/workspace/plan_bridge.h"
#include "midigenesis/workspace/request_journal.h"
#include "midigenesis/workspace/workbench_bridge.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)
#define CODE(r, c) ([&](const auto& res_) { return !res_.ok() && res_.error().code == (c); }(r))

namespace {
using namespace mg::ws;
using mg::Composition;

Composition song(int tracks = 2, int notes = 8, int offset = 0) {
    Composition c;
    c.title = "Switch";
    for (int k = 0; k < tracks; ++k) {
        mg::Track t;
        t.id = c.allocateId();
        t.name = k == 0 ? "Bass" : "Lead " + std::to_string(k);
        t.role = k == 0 ? mg::TrackRole::Bass : mg::TrackRole::Lead;
        t.channel = static_cast<std::uint8_t>(k);
        for (int i = 0; i < notes; ++i) {
            mg::Note n;
            n.id = c.allocateId();
            n.start = i * 1920;
            n.duration = 480;
            n.pitch = static_cast<std::uint8_t>(40 + 12 * k + (i + offset) % 7);
            t.notes.push_back(n);
        }
        c.tracks.push_back(t);
    }
    return c;
}

struct Counts {
    std::size_t versions = 0, events = 0, decisions = 0, branches = 0;
    bool operator==(const Counts&) const = default;
};
Counts counts(WorkspaceService& s, MemoryWorkspaceStore& store) {
    Counts c;
    auto g = s.graph();
    if (g.ok()) c.versions = g->size();
    auto rd = store.read();
    if (rd.ok()) {
        auto e = rd.value()->events(1000000);
        if (e.ok()) c.events = e->size();
        auto d = rd.value()->decisions(1000000);
        if (d.ok()) c.decisions = d->size();
    }
    auto b = s.branches();
    if (b.ok()) c.branches = b->size();
    return c;
}

bool sameUndo(const UndoState& a, const UndoState& b) {
    return a.undoTarget == b.undoTarget && a.redoTarget == b.redoTarget && a.undoDepth == b.undoDepth && a.redoDepth == b.redoDepth;
}

Composition nudged(const Composition& c, int track, int note, int pitch) {
    Composition e = c;
    e.tracks[static_cast<std::size_t>(track)].notes[static_cast<std::size_t>(note)].pitch = static_cast<std::uint8_t>(pitch);
    return e;
}

int checkRoundTrip() {
    MemoryWorkspaceStore store;
    auto svc = WorkspaceService::create(store, "song").take();
    auto main = DocumentBridge::attach(svc).take();
    CHECK(main.edit(song(), "seed").ok());
    CHECK(main.edit(nudged(main.score(), 0, 1, 45), "edit").ok());
    CHECK(svc.createBranch("Darker chorus", BranchKind::Alternative, "main", Actor::user()).ok());
    const std::string mainToken = main.token();
    const UndoState mainUndo = svc.undoState("main").take();
    CHECK(mainUndo.canUndo());

    const Counts before = counts(svc, store);
    auto target = resolveSwitchTarget(svc, "Darker chorus");
    CHECK(target.ok());
    CHECK(target->branch.name == "Darker chorus" && target->head.token.str() == mainToken);
    CHECK(!target->undo.canUndo() && !target->undo.canRedo());  // a new branch starts with empty stacks (MG-379)
    CHECK(resolveSwitchTarget(svc, target->branch.id.str()).ok());  // by id too
    CHECK(counts(svc, store) == before);                         // resolving writes nothing

    auto alt = DocumentBridge::attach(svc, "Darker chorus").take();
    CHECK(alt.edit(nudged(alt.score(), 1, 2, 70), "alt edit 1").ok());
    CHECK(alt.edit(nudged(alt.score(), 1, 3, 71), "alt edit 2").ok());
    CHECK(alt.undo().ok());
    const std::string altToken = alt.token();
    const UndoState altUndo = svc.undoState("Darker chorus").take();
    CHECK(altUndo.canUndo() && altUndo.canRedo());

    auto back = resolveSwitchTarget(svc, "main");
    CHECK(back.ok());
    CHECK(back->head.token.str() == mainToken);                 // main unchanged by work on the alternative
    CHECK(back->head.envelope.score.tracks[1].notes[2].pitch != 70);
    CHECK(sameUndo(back->undo, mainUndo));                      // main's undo state unchanged
    auto again = resolveSwitchTarget(svc, "Darker chorus");
    CHECK(again.ok() && again->head.token.str() == altToken && sameUndo(again->undo, altUndo));
    auto graph = svc.graph();
    CHECK(graph.ok() && graph->check().ok());

    // Refusals keep everything unchanged.
    const Counts mid = counts(svc, store);
    CHECK(CODE(resolveSwitchTarget(svc, "no such branch"), "ws.switch.unknown"));
    {
        auto tx = std::move(store.write()).take();
        BranchRecord old{processIdGenerator().next<IdKind::Branch>().take(), "retired", BranchKind::Alternative,
                         back->head.revision.id, back->head.revision.id, true, utcNow()};
        CHECK(tx->insertBranch(old).ok());
        CHECK(tx->commit().ok());
    }
    const Counts withRetired = counts(svc, store);
    CHECK(withRetired.branches == mid.branches + 1);
    auto retired = resolveSwitchTarget(svc, "retired");
    CHECK(CODE(retired, "ws.switch.archived"));
    CHECK(retired.error().message.find("retired") != std::string::npos);
    CHECK(counts(svc, store) == withRetired);
    return 0;
}

int checkCrossBranchGuard() {
    MemoryWorkspaceStore store;
    auto svc = WorkspaceService::create(store, "song").take();
    auto main = DocumentBridge::attach(svc).take();
    CHECK(main.edit(song(), "seed").ok());
    CHECK(svc.createBranch("twin", BranchKind::Alternative, "main", Actor::user()).ok());
    auto twin = DocumentBridge::attach(svc, "twin").take();
    CHECK(twin.token() == main.token());  // same version: the token alone cannot tell the branches apart
    CHECK(twin.branchId() != main.branchId());
    const auto mainBranch = main.head().branch;

    // Guard itself.
    CHECK(requireOrigin(mainBranch, std::nullopt).ok());
    CHECK(requireOrigin(mainBranch, mainBranch.id).ok());
    auto refused = requireOrigin(twin.head().branch, mainBranch.id, "main");
    CHECK(!refused.ok() && refused.error().code == "ws.bridge.branch");
    CHECK(refused.error().message.find("main") != std::string::npos && refused.error().message.find("twin") != std::string::npos);

    const Counts before = counts(svc, store);
    // (a) the person's approve of an assistant result prepared on main.
    const Composition proposed = nudged(main.score(), 0, 0, 47);
    auto a = twin.approve(proposed, main.token(), "approve on twin", mainBranch.id);
    CHECK(CODE(a, "ws.bridge.branch"));
    CHECK(twin.lastError() && twin.lastError()->code == "ws.bridge.branch");
    CHECK(CODE(twin.commitEnvelope(envelopeWithScore(twin.head().envelope, proposed, "x").take(), ChangeKind::Approval, main.token(),
                                   "envelope on twin", mainBranch.id),
               "ws.bridge.branch"));

    // (c) saved candidate (composer session / assistant path).
    auto saved = saveCandidate(svc, main.head(), "session/p1", envelopeWithScore(main.head().envelope, proposed, "c").take(), "composer", "c");
    CHECK(saved.ok());
    CHECK(saved->origin == mainBranch.id);
    const Counts afterSaved = counts(svc, store);
    CHECK(CODE(acceptStoredCandidate(twin, saved->revision, saved->hash, main.token(), "saved on twin", saved->origin), "ws.bridge.branch"));

    // (d) stored session candidate (MG-363).
    namespace orch = mg::orch;
    const TaskId task = processIdGenerator().next<IdKind::Task>().take();
    const orch::IngestScope scope = orch::IngestScope::bars("bass_specialist", 1, 8, {"Bass"});
    orch::NotePatch patch;
    patch.modify = {orch::NoteModify{main.score().tracks[0].notes[2].id, 43, std::nullopt, std::nullopt, std::nullopt}};
    auto stored = orch::storeIngestedCandidate(svc, processIdGenerator(), task, orch::CandidateProvenance{"bass_specialist", "offline", "native", false},
                                               main.head(), orch::checkNotePatch(main.score(), scope, patch), UtcTime{1700000000000});
    CHECK(stored.ok());
    CHECK(stored->record.branch && *stored->record.branch == mainBranch.id);
    CHECK(orch::candidateRecordToJson(stored->record).dump().find("\"branch\"") != std::string::npos);
    const Counts afterStored = counts(svc, store);
    CHECK(CODE(orch::approveCandidate(twin, stored->record, "stored on twin"), "ws.bridge.branch"));
    CHECK(counts(svc, store) == afterStored);  // every refusal wrote nothing
    CHECK(afterSaved.decisions == before.decisions);
    CHECK(twin.token() == main.token());       // twin unchanged

    // A record without a branch (stored before MG-382) keeps its exact JSON and stays approvable under the stale rule.
    orch::CandidateRecord legacy = stored->record;
    legacy.branch.reset();
    const std::string legacyJson = orch::candidateRecordToJson(legacy).dump();
    CHECK(legacyJson.find("\"branch\"") == std::string::npos);
    auto reparsed = orch::candidateRecordFromJson(mg::Json::parse(legacyJson).take());
    CHECK(reparsed.ok() && !reparsed->branch && orch::candidateRecordToJson(reparsed.value()).dump() == legacyJson);

    // On its own branch each item is accepted (fresh state each time: approval moves the head).
    CHECK(orch::approveCandidate(main, stored->record, "stored on main").ok());
    CHECK(twin.approve(proposed, twin.token(), "no origin: stale rule only").ok());
    return 0;
}

// (b) the workbench path: a preview computed on main (compiled plan fixture) is refused on a twin branch.
const char* kPlan =
    "MGL 1\nCOMPOSITION \"Branch switch\"\nPPQ 96\nTEMPO 100\nKEY C_MAJOR\nMETER 4/4\nSECTION A 4 BARS\nSECTION B 4 BARS\n"
    "HARMONY { C | Am | F | G }\nTRACK LEAD { ENGINE contour_arch; ROLE lead; REGISTER C5..C6 }\n"
    "TRACK BASS { ENGINE bass_root_fifth; ROLE bass }\n";

int checkWorkbenchGuard() {
    namespace wb = mg::orch::wb;
    MemoryWorkspaceStore store;
    auto svc = WorkspaceService::create(store, "wb").take();
    auto main = DocumentBridge::attach(svc).take();
    CHECK(compilePlan(main, {kPlan, 11, main.token(), "compile"}).ok());
    CHECK(svc.createBranch("twin", BranchKind::Alternative, "main", Actor::user()).ok());
    auto twin = DocumentBridge::attach(svc, "twin").take();
    CHECK(twin.token() == main.token());
    const auto set = wb::offlineProposals(main.score(), 1);
    std::optional<WorkbenchPreview> preview;
    for (const auto& p : set.proposals) {
        auto pv = previewOnWorkspace(svc, main.head(), p);
        if (pv.ok() && pv->saved) {
            preview = std::move(pv).take();
            break;
        }
    }
    CHECK(preview.has_value());
    CHECK(preview->originBranch && *preview->originBranch == main.branchId());
    const Counts before = counts(svc, store);
    CHECK(CODE(acceptPreview(twin, *preview, "preview on twin"), "ws.bridge.branch"));
    CHECK(counts(svc, store) == before);
    CHECK(acceptPreview(main, *preview, "preview on main").ok());
    return 0;
}

int checkPendingWork() {
    MemoryWorkspaceStore store;
    auto svc = WorkspaceService::create(store, "song").take();
    auto main = DocumentBridge::attach(svc).take();
    CHECK(main.edit(song(), "seed").ok());
    CHECK(svc.createBranch("alt", BranchKind::Alternative, "main", Actor::user()).ok());
    // A session targeting the alternative.
    mg::orch::SessionService sessions(store);
    mg::orch::DurableSessionConfig cfg;
    cfg.branch = "alt";
    auto created = sessions.create(cfg, mg::orch::planSongDag({{"a", 1, 8}}).value(), mg::orch::TaskActor::user());
    CHECK(created.ok());
    // A pending proposal of a request journal task in a session targeting the alternative.
    const auto altHead = svc.snapshot("alt").take();
    TaskId journalTask;
    {
        IdGenerator& ids = processIdGenerator();
        auto tx = std::move(store.write()).take();
        const UtcTime t = utcNow();
        WorkspaceSessionRecord js{ids.next<IdKind::Session>().value(), altHead.branch.id, SessionMode::Guided, std::nullopt, "{}",
                                  SessionStatus::Completed, t, t};
        TaskRecord jt{ids.next<IdKind::Task>().value(), js.id, "melody", "", altHead.revision.id, "[]", "[]", "local", 1, 1,
                      TaskStatus::Queued, "", t, t};
        CHECK(tx->insertSession(js).ok());
        CHECK(tx->insertTask(jt).ok());
        CHECK(tx->commit().ok());
        journalTask = jt.id;
    }
    RequestJournal journal(store);
    IntentInput in;
    in.task = journalTask;
    in.reserveMicros = 0;
    in.requestDigest = std::string(64, 'c');
    auto intent = journal.recordIntent(in);
    CHECK(intent.ok());
    CHECK(journal.dispatch(intent->attempt, [](DispatchPermit) { return mg::okStatus(); }).ok());
    ReceiptInput rin;
    rin.attempt = intent->attempt;
    rin.proposed = envelopeFromScore(song(2, 8, 3)).value();
    auto receipt = journal.recordReceipt(rin);
    CHECK(receipt.ok());
    // Drafts checkpointed with the alternative.
    SaveTracker tracker;
    auto cps = CheckpointScheduler::create(svc, "alt", &tracker, {}, 0).take();
    CHECK(cps.setDraft("mgl.source", "MGL 1").ok());
    CHECK(cps.saveNow(0).ok());

    const Counts before = counts(svc, store);
    auto alt = pendingWork(svc, "alt");
    CHECK(alt.ok());
    CHECK(alt->sessions.size() == 1 && alt->sessions.front().id == created->record.id);
    CHECK(!alt->tasks.empty());
    for (const auto& t : alt->tasks) CHECK(t.session == created->record.id);
    CHECK(alt->proposals.size() == 1 && alt->proposals.front().id == receipt->proposal);
    CHECK(alt->checkpoint.has_value() && alt->draftKeys == std::vector<std::string>{"mgl.source"});
    auto mainWork = pendingWork(svc, "main");
    CHECK(mainWork.ok() && mainWork->sessions.empty() && mainWork->tasks.empty() && mainWork->proposals.empty() && mainWork->draftKeys.empty());
    CHECK(CODE(pendingWork(svc, "nope"), "ws.switch.unknown"));
    CHECK(counts(svc, store) == before);  // listing writes nothing
    return 0;
}

int checkSyncHomeBranch() {
    namespace orch = mg::orch;
    MemoryWorkspaceStore store;
    auto svc = WorkspaceService::create(store, "song").take();
    {
        auto b = DocumentBridge::attach(svc).take();
        CHECK(b.edit(song(1, 8), "seed").ok());
    }
    CHECK(svc.createBranch("other", BranchKind::Alternative, "main", Actor::user()).ok());
    orch::SyncTask task{processIdGenerator().next<IdKind::Task>().take(), orch::defaultReadSet("bass", orch::ReadRegion::bars(1, 8)),
                        orch::IngestScope::bars("bass_specialist", 1, 8, {"Bass"}), false};
    auto doc = orch::SyncedDocument::attach(svc, "main", {task}, processIdGenerator(), [] { return UtcTime{1700000000000}; }).take();
    CHECK(doc.homeBranch() == doc.bridge().branchId());
    const auto head = svc.snapshot("main").take();
    orch::NotePatch p;
    p.modify = {orch::NoteModify{head.envelope.score.tracks[0].notes[2].id, 45, std::nullopt, std::nullopt, std::nullopt}};
    auto stored = orch::storeIngestedCandidate(svc, processIdGenerator(), task.task, orch::CandidateProvenance{"bass_specialist", "offline", "native", false},
                                               head, orch::checkNotePatch(head.envelope.score, task.scope, p), UtcTime{1700000000000});
    CHECK(stored.ok());
    auto listed = [&] { return orch::listCandidates(svc, task.task).take().size(); };
    const std::size_t candidates = listed();

    auto away = doc.switchBranch("other");
    CHECK(away.ok() && !away->ran);
    Composition e = doc.bridge().score();
    e.tracks[0].notes[2].pitch = 50;  // collides with the candidate: a pass would stage or rebase it
    auto foreign = doc.edit(e, "edit on other");
    CHECK(foreign.ok() && !foreign->ran);
    CHECK(listed() == candidates);  // nothing rebased onto the other branch

    // While away, main moves (another writer); returning runs a pass from the last head seen on main.
    {
        auto writer = DocumentBridge::attach(svc).take();
        Composition m = writer.score();
        m.tracks[0].notes[5].pitch = 52;  // outside the candidate's note: rebased
        CHECK(writer.edit(m, "main moved").ok());
    }
    auto home = doc.switchBranch("main");
    CHECK(home.ok() && home->ran && home->previousToken == head.token.str());
    CHECK(home->rebased.size() + home->conflicts.size() + home->unchanged.size() >= 1);
    auto noop = doc.switchBranch("main");
    CHECK(noop.ok() && !noop->ran);
    return 0;
}

// ---- selection carry oracle (independent: linear scans, no shared helpers) ----
bool hasTrack(const Composition& c, mg::StableId id) {
    for (const auto& t : c.tracks)
        if (t.id == id) return true;
    return false;
}
bool hasNote(const Composition& c, mg::StableId id) {
    for (const auto& t : c.tracks)
        for (const auto& n : t.notes)
            if (n.id == id) return true;
    return false;
}

int checkSelectionCarry() {
    std::mt19937 rng(382);
    for (int round = 0; round < 1000; ++round) {
        const Composition from = song(3, 6, round % 5);
        Composition to = from;
        // Remove a random track and random notes in the target.
        if (rng() % 3 == 0) to.tracks.erase(to.tracks.begin() + static_cast<long>(rng() % to.tracks.size()));
        for (auto& t : to.tracks)
            for (std::size_t i = t.notes.size(); i-- > 0;)
                if (rng() % 4 == 0) t.notes.erase(t.notes.begin() + static_cast<long>(i));
        mg::tl::SelectionState sel;
        std::vector<mg::StableId> allNotes;
        for (const auto& t : from.tracks) {
            if (rng() % 2) sel.tracks.push_back(t.id);
            for (const auto& n : t.notes) allNotes.push_back(n.id);
        }
        if (rng() % 5 == 0) sel.tracks.push_back(999999);  // never existed
        std::sort(sel.tracks.begin(), sel.tracks.end());
        if (!sel.tracks.empty()) sel.active = sel.tracks[rng() % sel.tracks.size()];
        for (auto id : allNotes)
            if (rng() % 3 == 0) sel.notes.push_back(id);
        std::sort(sel.notes.begin(), sel.notes.end());
        std::vector<mg::StableId> rangeTracks;
        if (rng() % 2) {
            for (const auto& t : from.tracks)
                if (rng() % 2) rangeTracks.push_back(t.id);
            if (rangeTracks.empty()) rangeTracks.push_back(from.tracks.front().id);
            auto tl = mg::tl::Timeline::build(from);
            CHECK(tl.ok());
            const mg::Tick b = static_cast<mg::Tick>(rng() % 4) * 1920;
            auto r = mg::tl::selectTicks(tl.value(), from, b, b + 1920 * (1 + static_cast<mg::Tick>(rng() % 3)), rangeTracks);
            CHECK(r.ok());
            sel.range = r.value();
        }
        const auto carried = mg::tl::carrySelection(sel, to);
        const auto again = mg::tl::carrySelection(sel, to);
        CHECK(carried.kept == again.kept);  // deterministic
        // Oracle.
        std::vector<mg::StableId> keepTracks, keepNotes;
        for (auto id : sel.tracks)
            if (hasTrack(to, id)) keepTracks.push_back(id);
        for (auto id : sel.notes)
            if (hasNote(to, id)) keepNotes.push_back(id);
        CHECK(carried.kept.tracks == keepTracks);
        CHECK(carried.droppedTracks == sel.tracks.size() - keepTracks.size());
        CHECK(carried.kept.notes == keepNotes);
        CHECK(carried.droppedNotes == sel.notes.size() - keepNotes.size());
        const bool activeSurvives = sel.active != 0 && hasTrack(to, sel.active);
        CHECK(carried.kept.active == (activeSurvives ? sel.active : 0));
        CHECK(carried.activeDropped == (sel.active != 0 && !activeSurvives));
        if (sel.range) {
            std::vector<mg::StableId> surviving;
            for (auto id : sel.range->tracks)
                if (hasTrack(to, id)) surviving.push_back(id);
            if (surviving.empty()) {
                CHECK(carried.rangeDropped && !carried.kept.range);
            } else {
                CHECK(!carried.rangeDropped && carried.kept.range);
                CHECK(carried.kept.range->begin == sel.range->begin && carried.kept.range->end == sel.range->end);
                CHECK(carried.kept.range->tracks == surviving);
                for (auto id : carried.kept.range->notes) CHECK(hasNote(to, id));
            }
        } else {
            CHECK(!carried.kept.range && !carried.rangeDropped);
        }
        // Applying the carried state to a shared selection reproduces it.
        mg::tl::SharedSelection shared;
        mg::tl::applyCarried(shared, carried);
        CHECK(mg::tl::selectionStateOf(shared) == carried.kept);
    }
    return 0;
}

}  // namespace

MG_TEST_MAIN(workspace_branch_switch_core_check) {
    if (checkRoundTrip()) return 1;
    if (checkCrossBranchGuard()) return 1;
    if (checkWorkbenchGuard()) return 1;
    if (checkPendingWork()) return 1;
    if (checkSyncHomeBranch()) return 1;
    if (checkSelectionCarry()) return 1;
    std::puts("workspace_branch_switch_check: OK");
    return 0;
}
