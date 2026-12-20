// Qt-free song workspace guard checks (MG-2181), one case per acceptance line, over the memory reference store:
//   atomic    AC-1: an edit whose commit fails after every write was staged leaves the head, its score hash, the
//             history, the events and the save status (failed, never saved) unchanged, on main and on a draft branch
//             (the approval path is MG-338's core.workspace_atomic_standalone)
//   origin    AC-2: checkpoint origin verified / other_session / missing_session / unknown; the periodic writer records
//             its session; nothing is restored by the classification
//   restore   AC-3: restoring version 2 of 4 gives exactly version 2's score and content hash; draft edits leave main
//             unchanged until promotion
//   clashes   AC-4: two parallel jobs on separate tracks a minor ninth apart are reported as cross-role clashes with
//             bars; a clash already in the base song is not; non-clashing jobs report none; the digest ignores the list
//   ack       AC-5 (core part): a failed commit returns an error (no acknowledgement), the save status never reaches
//             saved, and every earlier acknowledged version is still there (the SQLite part is test_no_ack_before_flush)
// Work functions are local mocks; no provider and no network.
#include "mg_test_main.h"
#include <cstdio>
#include <optional>
#include <string>
#include <vector>

#include "midigenesis/orchestration/parallel_roles.h"
#include "midigenesis/workspace/candidate_promotion.h"
#include "midigenesis/workspace/checkpoint_origin.h"
#include "midigenesis/workspace/checkpoint_scheduler.h"
#include "midigenesis/workspace/document_bridge.h"
#include "midigenesis/workspace/durability.h"
#include "midigenesis/workspace/revision_restore.h"
#include "midigenesis/workspace/workbench_bridge.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)

namespace {
using namespace mg;
using namespace mg::ws;
constexpr Tick kBar = 1920;

Composition song(int seed) {
    Composition c;
    c.title = "Guards";
    c.sections = {{"a", "verse", 0, 8, 0.5, 0.5, false}};
    for (const char* name : {"Lead", "Bass", "Keys"}) {
        Track t;
        t.id = c.allocateId();
        t.name = name;
        c.tracks.push_back(t);
    }
    for (int i = 0; i < 4; ++i) {
        Note n;
        n.id = c.allocateId();
        n.start = i * 480;
        n.duration = 240;
        n.pitch = 60 + ((i + seed) % 7);
        n.velocity = 90;
        c.tracks[0].notes.push_back(n);
    }
    return c;
}

std::size_t eventCount(WorkspaceStore& store) {
    auto rd = store.read();
    if (!rd.ok()) return 999999;
    auto ev = rd.value()->events(100000);
    return ev.ok() ? ev.value().size() : 999999;
}

std::size_t historyLength(WorkspaceService& svc, const std::string& branch) {
    auto h = svc.history(branch, 100000);
    return h.ok() ? h.value().size() : 999999;
}

int caseAtomic() {
    MemoryWorkspaceStore store;
    auto svc = WorkspaceService::create(store, "atomic").take();
    auto person = DocumentBridge::attach(svc).take();
    CHECK(person.edit(song(0), "v1").ok());
    const Snapshot before = svc.snapshot("main").take();
    const std::size_t events = eventCount(store), versions = historyLength(svc, "main");
    SaveTracker tracker;
    tracker.markPending();
    tracker.beginSave();
    store.failNextCommitForTest();  // every write of the edit is staged, then commit() fails
    auto r = person.edit(song(1), "v2 fails");
    tracker.finish(r);
    CHECK(!r.ok());
    const Snapshot after = svc.snapshot("main").take();
    CHECK(after.revision.id.str() == before.revision.id.str());
    CHECK(after.revision.scoreHash == before.revision.scoreHash);
    CHECK(after.revision.envelopeHash == before.revision.envelopeHash);
    CHECK(eventCount(store) == events && historyLength(svc, "main") == versions);
    CHECK(tracker.view().state == SaveState::Failed && tracker.view().commits == 0);
    // A draft branch: a failed candidate save leaves main and the draft unchanged.
    auto draftBase = svc.snapshot("main").take();
    auto env = candidateEnvelope(draftBase.envelope, song(2), "draft one");
    CHECK(env.ok());
    auto saved = saveCandidate(svc, draftBase, "guards/draft", env.value(), "arranger", "draft one");
    CHECK(saved.ok());
    const Snapshot draftBefore = svc.snapshot(saved->branch).take();
    const std::size_t events2 = eventCount(store);
    auto draftBridge = DocumentBridge::attach(svc, saved->branch);
    CHECK(draftBridge.ok());
    store.failNextCommitForTest();
    CHECK(!draftBridge->edit(song(3), "draft edit fails").ok());
    CHECK(svc.snapshot(saved->branch).take().revision.envelopeHash == draftBefore.revision.envelopeHash);
    CHECK(svc.snapshot("main").take().revision.envelopeHash == before.revision.envelopeHash);
    CHECK(eventCount(store) == events2);
    std::puts("atomic: injected commit failure after staging leaves head, hashes, history, events unchanged; save status failed");
    return 0;
}

int caseOrigin() {
    MemoryWorkspaceStore store;
    auto svc = WorkspaceService::create(store, "origin").take();
    auto person = DocumentBridge::attach(svc).take();
    CHECK(person.edit(song(0), "v1").ok());
    const Snapshot head = svc.snapshot("main").take();
    auto& ids = processIdGenerator();
    const UtcTime t = utcNow();
    WorkspaceSessionRecord s1{ids.next<IdKind::Session>().value(), head.branch.id, SessionMode::Guided, std::nullopt, "{}",
                              SessionStatus::Active, t, t};
    WorkspaceSessionRecord s2 = s1;
    s2.id = ids.next<IdKind::Session>().value();
    {
        auto tx = store.write();
        CHECK(tx.ok());
        CHECK(tx.value()->insertSession(s1).ok() && tx.value()->insertSession(s2).ok() && tx.value()->commit().ok());
    }
    // The periodic writer records its session.
    CheckpointOptions opts;
    opts.session = s1.id;
    auto sched = CheckpointScheduler::create(svc, "main", nullptr, opts, 0);
    CHECK(sched.ok());
    CHECK(sched->setDraft("mgl.source", "song draft").ok());
    auto written = sched->saveNow(1000);
    CHECK(written.ok() && written->session && written->session->str() == s1.id.str());
    auto latest = svc.latestCheckpoint("main");
    CHECK(latest.ok() && latest.value() && latest.value()->record.session &&
          latest.value()->record.session->str() == s1.id.str());
    auto rd = store.read();
    CHECK(rd.ok());
    auto v = classifyCheckpointOrigin(*rd.value(), latest.value()->record, s1.id);
    CHECK(v.ok() && v->kind == CheckpointOriginKind::Verified && v->verified());
    auto other = classifyCheckpointOrigin(*rd.value(), latest.value()->record, s2.id);
    CHECK(other.ok() && other->kind == CheckpointOriginKind::OtherSession && !other->verified());
    CHECK(other->sentence.find("another session") != std::string::npos);
    auto none = classifyCheckpointOrigin(*rd.value(), latest.value()->record, std::nullopt);
    CHECK(none.ok() && none->kind == CheckpointOriginKind::OtherSession);
    // A plain checkpoint of the person (no session): unknown.
    auto plain = svc.checkpoint("main", CheckpointReason::Manual, std::string("x"), Actor::user());
    CHECK(plain.ok() && !plain->session);
    auto rd2 = store.read();
    auto unknown = classifyCheckpointOrigin(*rd2.value(), plain.value(), s1.id);
    CHECK(unknown.ok() && unknown->kind == CheckpointOriginKind::Unknown && !unknown->sentence.empty());
    // A record naming a session this song does not hold (read only; the store would refuse to store it).
    CheckpointRecord foreign = plain.value();
    foreign.session = ids.next<IdKind::Session>().value();
    auto missing = classifyCheckpointOrigin(*rd2.value(), foreign, foreign.session);
    CHECK(missing.ok() && missing->kind == CheckpointOriginKind::MissingSession && !missing->verified());
    // Names.
    CHECK(checkpointOriginKindName(CheckpointOriginKind::OtherSession) == "other_session");
    CHECK(checkpointOriginKindName(CheckpointOriginKind::MissingSession) == "missing_session");
    // The classification wrote nothing: the head is unchanged.
    CHECK(svc.snapshot("main").take().revision.id.str() == head.revision.id.str());
    std::puts("origin: verified, other_session, missing_session and unknown classified; scheduler records its session");
    return 0;
}

int caseRestore() {
    MemoryWorkspaceStore store;
    auto svc = WorkspaceService::create(store, "restore").take();
    auto person = DocumentBridge::attach(svc).take();
    std::vector<Snapshot> versions;
    for (int i = 1; i <= 4; ++i) {
        CHECK(person.edit(song(i), "v" + std::to_string(i)).ok());
        versions.push_back(svc.snapshot("main").take());
    }
    auto restored = restoreVersion(person, versions[1].revision.id.str(), "back to two");
    CHECK(restored.ok());
    const Snapshot now = svc.snapshot("main").take();
    CHECK(now.revision.id.str() == restored->revision.str());
    CHECK(now.revision.scoreHash == versions[1].revision.scoreHash);
    CHECK(now.revision.envelopeHash == versions[1].revision.envelopeHash);
    // Draft isolation: two draft edits, main unchanged; then promotion brings the draft content to main.
    const Snapshot mainBefore = now;
    auto env = candidateEnvelope(mainBefore.envelope, song(5), "draft one");
    CHECK(env.ok());
    auto saved = saveCandidate(svc, mainBefore, "guards/draft", env.value(), "arranger", "draft one");
    CHECK(saved.ok());
    auto draft = DocumentBridge::attach(svc, saved->branch);
    CHECK(draft.ok());
    CHECK(draft->edit(song(6), "draft two").ok());
    const Snapshot mainAfter = svc.snapshot("main").take();
    CHECK(mainAfter.revision.id.str() == mainBefore.revision.id.str());
    CHECK(mainAfter.revision.scoreHash == mainBefore.revision.scoreHash);
    // Promote the first (assistant) candidate version.
    auto staged = stagePromotion(svc, "main", saved->revision.str(), saved->hash);
    CHECK(staged.ok());
    CHECK(person.refresh().ok());
    auto promoted = commitPromotion(person, staged.value(), "promote draft");
    CHECK(promoted.ok());
    CHECK(svc.snapshot("main").take().revision.scoreHash == encodeEnvelope(env.value()).value().score.hash);
    std::puts("restore: version 2 restored exactly; draft edits invisible on main until promotion");
    return 0;
}

orch::RoleJob job(const std::string& key, const std::string& role, const std::string& track, int from, int to, int pitch) {
    orch::RoleJob j;
    j.key = key;
    j.task = processIdGenerator().next<IdKind::Task>().take();
    j.role = role;
    j.kind = orch::JobKind::Generation;
    j.scope = orch::IngestScope::bars(role, from, to, {track});
    j.mock = true;
    j.work = [track, from, to, pitch](const Snapshot&, orch::SharedBudget&) -> Result<Json> {
        orch::NotePatch p;
        for (int b = from; b <= to; ++b) p.add.push_back(orch::NoteAdd{track, pitch, (b - 1) * kBar, 960, 90});
        return orch::roleResultDocument("adds notes", {}, p);
    };
    return j;
}

void addPlan(orch::TaskGraph& g, const std::string& key, orch::TaskKind kind) {
    orch::PlannedTask t;
    t.key = key;
    t.kind = kind;
    t.region = orch::TaskRegion::wholeSong();
    t.role = std::string(orch::roleForTaskKind(kind));
    (void)g.addTask(t);
}

Composition clashSong(bool baseClash) {
    Composition c;
    c.sections = {{"a", "verse", 0, 8, 0.5, 0.5, false}};
    for (const char* name : {"Lead", "Bass", "Keys", "Pad"}) {
        Track t;
        t.id = c.allocateId();
        t.name = name;
        c.tracks.push_back(t);
    }
    if (baseClash) {  // bar 8: Keys and Pad a minor second apart, both in the base song
        for (int pitch : {64, 65}) {
            Note n;
            n.id = c.allocateId();
            n.start = 7 * kBar;
            n.duration = 960;
            n.pitch = pitch;
            n.velocity = 80;
            c.tracks[pitch == 64 ? 2 : 3].notes.push_back(n);
        }
    }
    return c;
}

int caseClashes() {
    MemoryWorkspaceStore store;
    auto svc = WorkspaceService::create(store, "clashes").take();
    auto person = DocumentBridge::attach(svc).take();
    CHECK(person.edit(clashSong(true), "seed").ok());
    const Snapshot base = svc.snapshot("main").take();
    orch::TaskGraph plan;
    addPlan(plan, "bass", orch::TaskKind::Bass);
    addPlan(plan, "melody", orch::TaskKind::Motif);
    // Bass C3 (48) and lead C#4 (61): 13 semitones, a minor ninth -> clash, bars 1-2.
    orch::SharedBudget budget;
    auto r = orch::runParallelBatch(svc, processIdGenerator(), plan, base,
                                    {job("bass", "bass_specialist", "Bass", 1, 2, 48), job("melody", "melody_specialist", "Lead", 1, 2, 61)},
                                    budget);
    CHECK(r.ok());
    for (const auto& j : r->jobs) CHECK(j.outcome == orch::JobOutcome::Merged);
    CHECK(r->mergedHash.has_value());
    CHECK(r->crossRoleClashes.size() == 2);
    for (std::size_t i = 0; i < 2; ++i) {
        const auto& c = r->crossRoleClashes[i];
        CHECK(c.finding.bar == static_cast<int>(i) + 1 && c.finding.beat == 1);
        CHECK((c.finding.partA == "Lead" && c.finding.partB == "Bass") || (c.finding.partA == "Bass" && c.finding.partB == "Lead"));
        CHECK((c.jobA == "bass" && c.jobB == "melody") || (c.jobA == "melody" && c.jobB == "bass"));
        CHECK(c.finding.partA != "Keys" && c.finding.partB != "Keys");  // the base clash in bar 8 is not new
    }
    // The digest does not depend on the list.
    orch::BatchReport copy = r.value();
    copy.crossRoleClashes.clear();
    CHECK(copy.digest() == r->digest());
    // Non-clashing jobs (bass C3, lead E4: a major tenth) report none.
    orch::SharedBudget budget2;
    auto quiet = orch::runParallelBatch(svc, processIdGenerator(), plan, base,
                                        {job("bass", "bass_specialist", "Bass", 1, 2, 48), job("melody", "melody_specialist", "Lead", 1, 2, 64)},
                                        budget2);
    CHECK(quiet.ok() && quiet->mergedHash.has_value() && quiet->crossRoleClashes.empty());
    std::puts("clashes: bass/lead minor ninth reported in bars 1 and 2 with both jobs; base clash and consonant batch not reported");
    return 0;
}

int caseAck() {
    MemoryWorkspaceStore store;
    auto svc = WorkspaceService::create(store, "ack").take();
    auto person = DocumentBridge::attach(svc).take();
    SaveTracker tracker;
    std::vector<std::string> acknowledged;
    for (int i = 1; i <= 3; ++i) {
        tracker.markPending();
        tracker.beginSave();
        auto r = person.edit(song(i), "v" + std::to_string(i));
        tracker.finish(r);
        CHECK(r.ok() && tracker.view().state == SaveState::Saved);
        acknowledged.push_back(r->revision.str());
    }
    tracker.markPending();
    tracker.beginSave();
    store.failNextCommitForTest();  // the flush fails
    auto failed = person.edit(song(9), "not acknowledged");
    tracker.finish(failed);
    CHECK(!failed.ok());
    CHECK(tracker.view().state == SaveState::Failed && tracker.view().commits == 3);
    CHECK(!tracker.criticalPersistenceAvailable());
    // Reopen the workspace on the same store: every acknowledged version is there, nothing else.
    auto reopened = WorkspaceService::open(store);
    CHECK(reopened.ok());
    auto hist = reopened->history("main", 100);
    CHECK(hist.ok());
    for (const auto& id : acknowledged) {
        bool found = false;
        for (const auto& h : hist.value()) found = found || h.record.id.str() == id;
        CHECK(found);
    }
    CHECK(reopened->snapshot("main").take().revision.id.str() == acknowledged.back());
    std::puts("ack: a failed commit is never acknowledged; the three acknowledged versions remain, head is the last one");
    return 0;
}

}  // namespace

MG_TEST_MAIN_ARGS(workspace_guards_check, int argc, char** argv) {
    const std::string which = argc > 1 ? argv[1] : "all";
    int rc = 0;
    if (which == "atomic" || which == "all") rc |= caseAtomic();
    if (which == "origin" || which == "all") rc |= caseOrigin();
    if (which == "restore" || which == "all") rc |= caseRestore();
    if (which == "clashes" || which == "all") rc |= caseClashes();
    if (which == "ack" || which == "all") rc |= caseAck();
    if (rc) return 1;
    std::printf("workspace_guards_check %s: OK\n", which.c_str());
    return 0;
}
