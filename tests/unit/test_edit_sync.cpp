// MG-366 manual edit synchronization: after every manual gesture (edit, undo, redo, branch switch) pending tasks and
// candidates are re-evaluated; results prepared on older versions can never overwrite later manual changes (stale
// approval refused, agents never commit to main); disjoint candidates are rebased and approvable with the manual edit
// preserved; colliding ones are staged for review; passes are idempotent and store nothing when read-only.
#include "mg_test_main.h"
#include <QtTest>

#include <optional>
#include <string>

#include "midigenesis/orchestration/edit_sync.h"

using namespace mg;
using namespace mg::orch;

namespace {

constexpr Tick kBar = 1920;
const ws::UtcTime kAt{1700000000000};

Composition song() {
    Composition c;
    c.title = "Sync";
    c.sections = {{"verse", "verse", 0, 8, 0.5, 0.5, false}, {"chorus", "chorus", 8, 8, 0.7, 0.6, false}};
    for (const char* name : {"Bass", "Drums", "Lead"}) {
        Track t;
        t.id = c.allocateId();
        t.name = name;
        for (int b = 0; b < 16; ++b) {
            Note n;
            n.id = c.allocateId();
            n.start = b * kBar;
            n.duration = 480;
            n.pitch = 40;
            t.notes.push_back(n);
        }
        c.tracks.push_back(t);
    }
    return c;
}
Note* noteAt(Composition& c, const char* track, int bar) {
    for (auto& t : c.tracks)
        if (t.name == track)
            for (auto& n : t.notes)
                if (n.start == (bar - 1) * kBar) return &n;
    return nullptr;
}
StableId idAt(Composition c, const char* track, int bar) { return noteAt(c, track, bar)->id; }

struct Fixture {
    ws::MemoryWorkspaceStore store;
    std::optional<ws::WorkspaceService> svc;
    std::optional<SyncedDocument> doc;
    SyncTask bass, drums;
    StoredCandidate bassCand, drumCand;
    Fixture() {
        svc.emplace(ws::WorkspaceService::create(store, "song").take());
        bass = SyncTask{ws::processIdGenerator().next<ws::IdKind::Task>().take(), defaultReadSet("bass", ReadRegion::bars(9, 16)),
                        IngestScope::bars("bass_specialist", 9, 16, {"Bass"}), false};
        drums = SyncTask{ws::processIdGenerator().next<ws::IdKind::Task>().take(), defaultReadSet("rhythm", ReadRegion::bars(1, 8)),
                         IngestScope::bars("rhythm_specialist", 1, 8, {"Drums"}), false};
        doc.emplace(SyncedDocument::attach(*svc, "main", {bass, drums}, ws::processIdGenerator(), [] { return kAt; }).take());
        if (!doc->edit(song(), "seed").ok()) qFatal("seed");
        const auto head = svc->snapshot("main").take();
        NotePatch bp;
        bp.modify = {NoteModify{idAt(head.envelope.score, "Bass", 10), std::nullopt, std::nullopt, std::nullopt, 70}};
        bassCand = storeIngestedCandidate(*svc, ws::processIdGenerator(), bass.task, CandidateProvenance{"bass_specialist", "offline", "native", false}, head,
                                          checkNotePatch(head.envelope.score, bass.scope, bp), kAt)
                       .take();
        NotePatch dp;
        dp.add = {NoteAdd{"Drums", 36, kBar + 960, 120, 100}};
        drumCand = storeIngestedCandidate(*svc, ws::processIdGenerator(), drums.task, CandidateProvenance{"rhythm_specialist", "offline", "native", false},
                                          head, checkNotePatch(head.envelope.score, drums.scope, dp), kAt)
                       .take();
    }
    ws::Snapshot head() { return svc->snapshot("main").take(); }
};

bool hasTask(const std::vector<ws::TaskId>& ids, const ws::TaskId& id) { return std::find(ids.begin(), ids.end(), id) != ids.end(); }

}  // namespace

class EditSyncTest : public QObject {
    Q_OBJECT
private slots:
    void staleResultsCannotOverwriteManualEdits() {
        Fixture f;
        const auto before = f.head();
        Composition edited = f.doc->bridge().score();
        noteAt(edited, "Bass", 10)->pitch = 47;  // the note the bass candidate modifies
        auto rep = f.doc->edit(edited, "fix bass note");
        QVERIFY2(rep.ok(), rep.ok() ? "" : rep.error().message.c_str());
        QVERIFY(rep.value().ran);
        QCOMPARE(rep.value().conflicts.size(), std::size_t(1));
        QCOMPARE(rep.value().conflicts.front().record, f.bassCand.recordHash);
        const auto afterEdit = f.head();
        // Approving the stale candidate is refused; so is the person's bridge approving its score on the old token.
        QCOMPARE(approveCandidate(f.doc->bridge(), f.bassCand.record, "stale").error().code, std::string("ws.service.stale"));
        auto cand = loadCandidate(*f.svc, f.bassCand.recordHash).take();
        QCOMPARE(f.doc->bridge().approve(cand.envelope.score, before.token.str(), "stale").error().code, std::string("ws.service.stale"));
        // An agent can never commit to main, whatever token it holds.
        ws::ChangeRequest agentReq{"main", afterEdit.token.str(), cand.envelope, ws::ChangeKind::AgentPatch, "agent", "", {}};
        QVERIFY(!f.svc->commit(agentReq, ws::Actor::agent("bass_specialist")).ok());
        // The manual edit is still there and main did not move.
        QCOMPARE(f.head().token.str(), afterEdit.token.str());
        Composition now = f.head().envelope.score;
        QCOMPARE(noteAt(now, "Bass", 10)->pitch, 47);
    }

    void gesturesReevaluatePendingWork() {
        Fixture f;
        // A verse edit: disjoint from the chorus bass candidate, colliding with the verse drums candidate.
        Composition edited = f.doc->bridge().score();
        noteAt(edited, "Drums", 2)->pitch = 38;
        auto rep = f.doc->edit(edited, "verse drums");
        QVERIFY2(rep.ok(), rep.ok() ? "" : rep.error().message.c_str());
        const auto& r = rep.value();
        QCOMPARE(r.rebased.size(), std::size_t(1));
        QCOMPARE(r.rebased.front().first, f.bassCand.recordHash);
        QCOMPARE(r.conflicts.size(), std::size_t(1));
        QCOMPARE(r.conflicts.front().record, f.drumCand.recordHash);
        QVERIFY(hasTask(r.staleTasks, f.drums.task) && !hasTask(r.staleTasks, f.bass.task));
        QCOMPARE(f.doc->lastReport()->headToken, f.head().token.str());
        // Undo the verse edit: a new version equal in content to the original; pending work is evaluated again.
        auto undo = f.doc->undo();
        QVERIFY2(undo.ok(), undo.ok() ? "" : undo.error().message.c_str());
        QVERIFY(undo.value().ran);
        QCOMPARE(undo.value().rebased.size(), std::size_t(2));  // the rebased bass candidate and the drums candidate
        QVERIFY(undo.value().conflicts.empty());
        // Redo it again.
        auto redo = f.doc->redo();
        QVERIFY(redo.ok() && redo.value().ran);
        QCOMPARE(redo.value().conflicts.size(), std::size_t(1));
        // Approve the current bass candidate: the manual drum edit and the bass change are both kept.
        std::optional<StoredCandidate> current;
        const auto bassCandidates = listCandidates(*f.svc, f.bass.task).take();
        for (const auto& c : bassCandidates)
            if (c.record.baseRevision == f.head().revision.id) current = c;
        QVERIFY(current.has_value());
        auto committed = approveCandidate(f.doc->bridge(), current->record, "approve bass");
        QVERIFY2(committed.ok(), committed.ok() ? "" : committed.error().message.c_str());
        Composition now = f.head().envelope.score;
        QCOMPARE(noteAt(now, "Drums", 2)->pitch, 38);
        QCOMPARE(noteAt(now, "Bass", 10)->velocity, 70);
    }

    // MG-382: the session's work belongs to its own branch; switching to another branch runs no pass there.
    void branchSwitchKeepsSessionWorkOnItsBranch() {
        Fixture f;
        const auto seed = f.head();
        QVERIFY(f.svc->createBranch("alt", ws::BranchKind::Alternative, seed.revision.id.str(), ws::Actor::user()).ok());
        Composition edited = f.doc->bridge().score();
        noteAt(edited, "Lead", 12)->pitch = 50;
        QVERIFY(f.doc->edit(edited, "lead").ok());
        auto sw = f.doc->switchBranch("alt");
        QVERIFY2(sw.ok(), sw.ok() ? "" : sw.error().message.c_str());
        QVERIFY(!sw.value().ran);
        QCOMPARE(f.doc->bridge().branch(), std::string("alt"));
        QCOMPARE(sw.value().headToken, f.svc->snapshot("alt").take().token.str());
    }

    void syncTasksFromADurableSession() {
        ws::MemoryWorkspaceStore store;
        auto svc = ws::WorkspaceService::create(store, "song").take();
        DurableSessionConfig cfg;
        cfg.branch = "main";
        auto session = SessionService(store).create(cfg, planSongDag({{"chorus", 9, 16}}).take(), TaskActor::user()).take();
        const auto tasks = syncTasksFor(session);
        QCOMPARE(tasks.size(), session.tasks.size());
        for (std::size_t i = 0; i < tasks.size(); ++i) {
            QCOMPARE(tasks[i].task, session.tasks[i].record.id);
            QVERIFY(tasks[i].reads == readSetFor(session.tasks[i]));
            QCOMPARE(tasks[i].scope.role, session.tasks[i].assignment.role);
            QVERIFY(!tasks[i].final);
        }
    }

    void passesAreIdempotentSafeAndReadOnlyAware() {
        Fixture f;
        const auto before = f.head();
        Composition edited = f.doc->bridge().score();
        noteAt(edited, "Drums", 3)->pitch = 39;
        QVERIFY(f.doc->edit(edited, "drums").ok());
        const auto head = f.head();
        const auto events = f.store.read().take()->events(10000).take().size();
        const auto branches = f.svc->branches().take().size();
        auto again = synchronize(*f.svc, ws::processIdGenerator(), f.doc->tasks(), before, head, kAt);
        QVERIFY(again.ok() && again.value().ran);
        QCOMPARE(f.store.read().take()->events(10000).take().size(), events);  // nothing new
        QCOMPARE(f.svc->branches().take().size(), branches);
        QCOMPARE(f.head().token.str(), head.token.str());  // a pass never moves a branch
        // No new version: no pass.
        auto none = synchronize(*f.svc, ws::processIdGenerator(), f.doc->tasks(), head, head, kAt);
        QVERIFY(none.ok() && !none.value().ran);
        // A refused gesture (locked material) runs no pass.
        Composition lockedEdit = f.doc->bridge().score();
        noteAt(lockedEdit, "Lead", 1)->locked = true;
        QVERIFY(f.doc->edit(lockedEdit, "lock").ok());
        const auto lastToken = f.doc->lastReport()->headToken;
        Composition change = f.doc->bridge().score();
        noteAt(change, "Lead", 1)->pitch = 70;
        QVERIFY(!f.doc->edit(change, "change locked").ok());
        QCOMPARE(f.doc->lastReport()->headToken, lastToken);
        // Read-only: computed, nothing stored.
        Fixture g;
        const auto b2 = g.head();
        Composition e2 = g.doc->bridge().score();
        noteAt(e2, "Drums", 2)->pitch = 30;
        QVERIFY(g.doc->bridge().edit(e2, "plain edit").ok());  // without a pass
        const auto h2 = g.head();
        const auto ev2 = g.store.read().take()->events(10000).take().size();
        g.store.setReadOnly(true);
        auto ro = synchronize(*g.svc, ws::processIdGenerator(), g.doc->tasks(), b2, h2, kAt);
        QVERIFY2(ro.ok(), ro.ok() ? "" : ro.error().message.c_str());
        QVERIFY(ro.value().ran && !ro.value().stored);
        QCOMPARE(ro.value().conflicts.size(), std::size_t(1));
        g.store.setReadOnly(false);
        QCOMPARE(g.store.read().take()->events(10000).take().size(), ev2);
    }
};

MG_QTEST_GUILESS_MAIN(test_edit_sync, EditSyncTest)
#include "test_edit_sync.moc"
