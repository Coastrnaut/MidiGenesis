// MG-365 conflict resolution: a stored candidate checked against later versions is rebased (same patch by stable ids,
// all ingestion checks rerun, stored on the current base; the person's approval keeps the intervening change) when
// nothing collides, and staged for review with reasons (write, id, read, lock, constraint, plan, track, recheck) when
// something does; concurrent proposals on one base conflict on writes, ids and read dependencies. Records are
// append-only and idempotent; nothing is merged automatically.
#include "mg_test_main.h"
#include <QtTest>

#include <functional>
#include <optional>
#include <string>

#include "midigenesis/orchestration/conflict_resolution.h"
#include "midigenesis/workspace/document_bridge.h"

using namespace mg;
using namespace mg::orch;

namespace {

constexpr Tick kBar = 1920;
const ws::UtcTime kAt{1700000000000};

Composition song() {
    Composition c;
    c.title = "Conflicts";
    c.sections = {{"verse", "verse", 0, 8, 0.5, 0.5, false}, {"chorus", "chorus", 8, 8, 0.7, 0.6, false}};
    for (int b = 0; b < 16; ++b) {
        ChordEvent ch;
        ch.start = b * kBar;
        ch.duration = kBar;
        ch.symbol = "C";
        ch.pitchClasses = {0, 4, 7};
        c.chords.push_back(ch);
    }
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
StableId idAt(const Composition& c, const char* track, int bar) {
    Composition copy = c;
    return noteAt(copy, track, bar)->id;
}
IngestScope chorusBass() { return IngestScope::bars("bass_specialist", 9, 16, {"Bass"}); }
ReadSet bassReads() { return defaultReadSet("bass", ReadRegion::bars(9, 16)); }
bool has(const std::vector<ConflictReason>& rs, const std::string& kind, const std::string& detail = {}) {
    for (const auto& r : rs)
        if (r.kind == kind && r.detail.find(detail) != std::string::npos) return true;
    return false;
}
std::string all(const std::vector<ConflictReason>& rs) {
    std::string s;
    for (const auto& r : rs) s += r.kind + ":" + r.detail + "; ";
    return s;
}

struct Fixture {
    ws::MemoryWorkspaceStore store;
    std::optional<ws::WorkspaceService> svc;
    std::optional<ws::DocumentBridge> person;
    ws::TaskId task = ws::processIdGenerator().next<ws::IdKind::Task>().take();
    StoredCandidate cand;
    ws::Snapshot base;
    Fixture() {
        svc.emplace(ws::WorkspaceService::create(store, "song").take());
        person.emplace(ws::DocumentBridge::attach(*svc).take());
        if (!person->edit(song(), "seed").ok()) qFatal("seed");
        auto env = person->head().envelope;
        env.constraints = {IntentConstraint{"tempo", ConstraintKind::Tempo, "120", false, kUserAuthor, ""}};
        if (!person->commitEnvelope(env, ws::ChangeKind::Constraints, person->token(), "tempo").ok()) qFatal("constraints");
        base = svc->snapshot("main").take();
        NotePatch p;
        p.modify = {NoteModify{idAt(base.envelope.score, "Bass", 10), std::nullopt, std::nullopt, std::nullopt, 70}};
        p.add = {NoteAdd{"Bass", 43, 10 * kBar + 960, 240, 90}};
        const auto r = checkNotePatch(base.envelope.score, chorusBass(), p);
        if (r.outcome != IngestOutcome::Accepted) qFatal("candidate invalid");
        cand = storeIngestedCandidate(*svc, ws::processIdGenerator(), task, CandidateProvenance{"bass_specialist", "offline", "native", false}, base, r, kAt)
                   .take();
    }
    // The person edits main.
    void edit(const std::function<void(Composition&)>& f) {
        Composition c = person->score();
        f(c);
        auto r = person->edit(c, "manual edit");
        if (!r.ok()) qFatal("edit failed: %s", r.error().message.c_str());
    }
    ws::Snapshot head() { return svc->snapshot("main").take(); }
    Result<RebaseOutcome> rebase(const ReadSet& reads = bassReads()) {
        return rebaseCandidate(*svc, ws::processIdGenerator(), task, reads, chorusBass(), cand, head(), kAt);
    }
};

}  // namespace

class ConflictResolutionTest : public QObject {
    Q_OBJECT
private slots:
    void disjointCandidateIsRebasedAndApprovable() {
        Fixture f;
        f.edit([](Composition& c) { noteAt(c, "Drums", 2)->pitch = 38; });  // verse drums: disjoint
        auto out = f.rebase();
        QVERIFY2(out.ok(), out.ok() ? "" : out.error().message.c_str());
        QVERIFY2(out.value().kind == RebaseKind::Rebased, all(out.value().reasons).c_str());
        const auto& nc = *out.value().rebased;
        QCOMPARE(nc.record.baseRevision, f.head().revision.id);
        QCOMPARE(nc.record.resultHash, f.cand.record.resultHash);
        QVERIFY(nc.recordHash != f.cand.recordHash);
        QCOMPARE(listCandidates(*f.svc, f.task).take().size(), std::size_t(2));  // the original stays as history
        QCOMPARE(supersededRecords(f.store, f.task).take(), std::vector<std::string>{f.cand.recordHash});
        // Idempotent.
        const auto events = f.store.read().take()->events(1000).take().size();
        auto again = f.rebase();
        QVERIFY(again.ok() && again.value().kind == RebaseKind::Rebased && again.value().rebased->recordHash == nc.recordHash);
        QCOMPARE(f.store.read().take()->events(1000).take().size(), events);
        // The person approves the rebased candidate: the drum edit and the bass changes are both there.
        auto committed = approveCandidate(*f.person, nc.record, "approve rebased");
        QVERIFY2(committed.ok(), committed.ok() ? "" : committed.error().message.c_str());
        Composition now = f.head().envelope.score;
        QCOMPARE(noteAt(now, "Drums", 2)->pitch, 38);
        QCOMPARE(noteAt(now, "Bass", 10)->velocity, 70);
        // The original (old base) can no longer be approved: stale.
        QCOMPARE(approveCandidate(*f.person, f.cand.record, "old").error().code, std::string("ws.service.stale"));
        // Unchanged head: nothing to do.
        Fixture g;
        auto same = g.rebase();
        QVERIFY(same.ok() && same.value().kind == RebaseKind::Unchanged);
    }

    void conflictsAreStagedForReview() {
        struct Case {
            const char* name;
            std::function<void(Composition&)> edit;
            const char* kind;
            const char* detail;
            std::optional<ReadSet> reads;
        };
        ReadSet planReads = bassReads();
        planReads.plan = true;
        const std::vector<Case> cases = {
            {"same cell", [](Composition& c) {
                 Note n;
                 n.id = c.allocateId();
                 n.start = 10 * kBar + 120;
                 n.duration = 120;
                 n.pitch = 47;
                 c.tracks[0].notes.push_back(n);
             }, "write", "Bass@11", std::nullopt},
            {"same stable id", [](Composition& c) { noteAt(c, "Bass", 10)->pitch = 41; }, "id", "note:", std::nullopt},
            {"read harmony", [](Composition& c) { c.chords[11].symbol = "Am"; c.chords[11].root = 9; }, "read", "harmony", std::nullopt},
            {"removed note", [](Composition& c) {
                 auto& v = c.tracks[0].notes;
                 v.erase(std::remove_if(v.begin(), v.end(), [](const Note& n) { return n.start == 9 * kBar; }), v.end());
             }, "id", "missing", std::nullopt},
            {"new lock", [](Composition& c) { noteAt(c, "Bass", 13)->locked = true; }, "lock", "note:", std::nullopt},
            {"plan (sections)", [](Composition& c) { c.sections[1].energy = 0.9; }, "plan", "plan", planReads},
        };
        for (const auto& k : cases) {
            Fixture f;
            f.edit(k.edit);
            const std::size_t candidates = listCandidates(*f.svc, f.task).take().size();
            auto out = f.rebase(k.reads.value_or(bassReads()));
            QVERIFY2(out.ok(), k.name);
            QVERIFY2(out.value().kind == RebaseKind::Conflict, k.name);
            QVERIFY2(has(out.value().reasons, k.kind, k.detail), (std::string(k.name) + ": " + all(out.value().reasons)).c_str());
            QVERIFY2(!out.value().rebased && out.value().recorded, k.name);
            QCOMPARE(listCandidates(*f.svc, f.task).take().size(), candidates);  // nothing stored
            auto recs = conflictRecords(f.store, f.task).take();
            QCOMPARE(recs.size(), std::size_t(1));
            QCOMPARE(recs.front().record, f.cand.recordHash);
            QVERIFY(f.rebase(k.reads.value_or(bassReads())).ok());
            QCOMPARE(conflictRecords(f.store, f.task).take().size(), std::size_t(1));  // idempotent
            auto reopened = ws::WorkspaceService::open(f.store).take();  // staged conflicts survive a reopen
            QCOMPARE(conflictRecords(reopened.store(), f.task).take().size(), std::size_t(1));
        }
        // Constraint change.
        Fixture f;
        auto env = f.person->head().envelope;
        env.constraints.front().value = "132";
        QVERIFY(f.person->commitEnvelope(env, ws::ChangeKind::Constraints, f.person->token(), "tempo").ok());
        auto out = f.rebase();
        QVERIFY(out.ok() && out.value().kind == RebaseKind::Conflict && has(out.value().reasons, "constraint", "tempo"));
        // A failed recheck: the chorus section is locked (not in the reads), so the replayed patch breaks a lock.
        Fixture g;
        g.edit([](Composition& c) { c.sections[1].locked = true; });
        auto rc = g.rebase(ReadSet{});
        QVERIFY(rc.ok() && rc.value().kind == RebaseKind::Conflict);
        QVERIFY2(has(rc.value().reasons, "recheck", "ingest.lock"), all(rc.value().reasons).c_str());
    }

    void trackRemovedIsAConflict() {
        const Composition base = song();
        NotePatch p;
        p.add = {NoteAdd{"Bass", 43, 10 * kBar, 240, 90}};
        const auto r = checkNotePatch(base, chorusBass(), p);
        QVERIFY(r.candidate);
        Composition head = base;
        head.tracks.erase(head.tracks.begin());
        auto reasons = conflictsBetween(ws::envelopeFromScore(base).take(), ws::envelopeFromScore(*r.candidate).take(), ReadSet{},
                                        ws::envelopeFromScore(head).take());
        QVERIFY2(has(reasons, "track", "Bass"), all(reasons).c_str());
        // A disjoint pure check is empty.
        Composition other = base;
        noteAt(other, "Drums", 2)->pitch = 38;
        QVERIFY(conflictsBetween(ws::envelopeFromScore(base).take(), ws::envelopeFromScore(*r.candidate).take(), bassReads(),
                                 ws::envelopeFromScore(other).take())
                    .empty());
    }

    void readOnlyComputesWithoutStoring() {
        Fixture f;
        f.edit([](Composition& c) { noteAt(c, "Bass", 10)->pitch = 41; });
        f.store.setReadOnly(true);
        auto out = f.rebase();
        QVERIFY(out.ok() && out.value().kind == RebaseKind::Conflict && !out.value().recorded);
        f.store.setReadOnly(false);
        QVERIFY(conflictRecords(f.store, f.task).take().empty());
    }

    void concurrentProposalsWithReads() {
        const Composition c = song();
        const auto base = ws::envelopeFromScore(c).take();
        const IngestScope any = IngestScope::song("x");
        ConcurrentProposal lead{"lead", {}, ReadSet{}};
        lead.patch.modify = {NoteModify{idAt(c, "Lead", 10), 62, std::nullopt, std::nullopt, std::nullopt}};
        ConcurrentProposal bass{"bass", {}, bassReads()};  // reads every track's notes in 9..16
        bass.patch.add = {NoteAdd{"Bass", 43, 12 * kBar, 240, 90}};
        ConcurrentProposal drums{"drums", {}, defaultReadSet("rhythm", ReadRegion::bars(1, 8))};
        drums.patch.add = {NoteAdd{"Drums", 36, kBar, 120, 100}};
        ConcurrentProposal sameId{"same-id", {}, ReadSet{}};
        sameId.patch.modify = {NoteModify{idAt(c, "Lead", 10), std::nullopt, std::nullopt, std::nullopt, 50}};
        ConcurrentProposal broken{"broken", {}, ReadSet{}};
        broken.patch.add = {NoteAdd{"Bass", 200, kBar, 240, 90}};
        const auto d = mergeWithReads(base, {lead, bass, drums, sameId, broken}, any);
        QCOMPARE(d.size(), std::size_t(5));
        QVERIFY(d[0].kept);
        QVERIFY(!d[1].kept && d[1].conflictsWith == "lead" && has(d[1].reasons, "read", "Lead@10"));
        QVERIFY(d[2].kept);
        QVERIFY(!d[3].kept && has(d[3].reasons, "id", "note:"));
        QVERIFY(!d[4].kept && !d[4].invalid.empty());
        // Deterministic.
        const auto again = mergeWithReads(base, {lead, bass, drums, sameId, broken}, any);
        for (std::size_t i = 0; i < d.size(); ++i) QVERIFY(d[i].kept == again[i].kept && d[i].reasons == again[i].reasons);
    }
};

MG_QTEST_GUILESS_MAIN(test_conflict_resolution, ConflictResolutionTest)
#include "test_conflict_resolution.moc"
