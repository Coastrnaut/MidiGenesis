// MG-363 candidate storage: every validated musical result is persisted before display (exact candidate version on a
// draft branch, canonical patch, content-addressed record with result hash, base revision/token, provenance and
// evaluation); candidates list, load (hash-verified) and are approvable after reopen with transcript retention at zero;
// storing never moves main, is idempotent and refuses quarantined results; corruption is detected. Scripted fixtures
// only (mock labels), nothing is sent anywhere.
#include "mg_test_main.h"
#include <QtTest>

#include <optional>
#include <string>

#include "midigenesis/orchestration/candidate_store.h"
#include "midigenesis/orchestration/session_service.h"
#include "midigenesis/workspace/document_bridge.h"
#include "midigenesis/workspace/workbench_bridge.h"

using namespace mg;
using namespace mg::orch;

namespace {

constexpr Tick kBar = 1920;

Composition song() {
    Composition c;
    c.title = "Candidates";
    c.sections = {{"verse", "verse", 0, 8, 0.5, 0.5, false}, {"chorus", "chorus", 8, 8, 0.7, 0.6, false}};
    Track t;
    t.id = c.allocateId();
    t.name = "Bass";
    t.role = TrackRole::Bass;
    for (int b = 0; b < 16; ++b) {
        Note n;
        n.id = c.allocateId();
        n.start = b * kBar;
        n.duration = kBar / 2;
        n.pitch = 40 + (b % 5);
        t.notes.push_back(n);
    }
    c.tracks.push_back(t);
    return c;
}
StableId noteAt(const Composition& c, int bar) {
    for (const auto& n : c.tracks[0].notes)
        if (n.start == (bar - 1) * kBar) return n.id;
    return 0;
}
NotePatch chorusPatch(const Composition& c) {
    NotePatch p;
    p.add = {NoteAdd{"Bass", 43, 8 * kBar + 960, 480, 100}, NoteAdd{"Bass", 45, 9 * kBar + 960, 480, 96}};
    p.remove = {noteAt(c, 9)};
    p.modify = {NoteModify{noteAt(c, 10), std::nullopt, std::nullopt, std::nullopt, 70}};
    return p;
}
IngestScope scope() { return IngestScope::bars("bass_specialist", 9, 16, {"Bass"}); }
CandidateProvenance prov() { return CandidateProvenance{"bass_specialist", "pp_0123456789abcdef", "qwen/qwen3.8-27b", true}; }
const ws::UtcTime kAt{1700000000000};

struct Workspace {
    ws::MemoryWorkspaceStore store;
    std::optional<ws::WorkspaceService> svc;
    std::optional<ws::DocumentBridge> person;
    ws::TaskId task = ws::processIdGenerator().next<ws::IdKind::Task>().take();
    Workspace() {
        svc.emplace(ws::WorkspaceService::create(store, "song").take());
        person.emplace(ws::DocumentBridge::attach(*svc).take());
        if (!person->edit(song(), "seed").ok()) qFatal("seed failed");
        // Transcript retention zero: transcripts disabled and none stored.
        auto tx = store.write().take();
        if (!tx->putTranscriptSettings(ws::TranscriptSettingsRecord{false, 1, kAt}).ok() || !tx->commit().ok()) qFatal("settings failed");
    }
    ws::Snapshot head() { return svc->snapshot("main").take(); }
    IngestResult accepted() { return checkNotePatch(head().envelope.score, scope(), chorusPatch(head().envelope.score)); }
};

}  // namespace

class CandidateStoreTest : public QObject {
    Q_OBJECT
private slots:
    void storesExactCandidateBeforeDisplay() {
        Workspace w;
        const auto base = w.head();
        const auto r = w.accepted();
        QVERIFY(r.outcome == IngestOutcome::Accepted);
        auto stored = storeIngestedCandidate(*w.svc, ws::processIdGenerator(), w.task, prov(), base, r, kAt);
        QVERIFY2(stored.ok(), stored.ok() ? "" : stored.error().message.c_str());
        const auto& rec = stored.value().record;
        QVERIFY(stored.value().created);
        QCOMPARE(rec.task, w.task);
        QCOMPARE(rec.provenance, prov());
        QCOMPARE(rec.baseRevision, base.revision.id);
        QCOMPARE(rec.baseToken, base.token.str());
        QCOMPARE(rec.resultHash, r.resultHash);
        QVERIFY(rec.candidateBranch.rfind(kCandidateBranchStem, 0) == 0);
        QCOMPARE(rec.evaluation.added, std::size_t(2));
        QCOMPARE(rec.evaluation.removed, std::size_t(1));
        QCOMPARE(rec.evaluation.modified, std::size_t(1));
        QVERIFY(!rec.evaluation.footprint.empty());
        QVERIFY(rec.evaluation.metricsAvailable && !rec.evaluation.baseMetrics.empty());
        QCOMPARE(rec.evaluation.baseMetrics.size(), rec.evaluation.candidateMetrics.size());
        // Main never moves; the candidate sits on a draft branch with exactly the candidate score.
        QCOMPARE(w.head().token.str(), base.token.str());
        const auto draft = w.svc->snapshot(rec.candidateBranch).take();
        QCOMPARE(draft.branch.kind, ws::BranchKind::Draft);
        QVERIFY(toJson(draft.envelope.score).dump() == toJson(*r.candidate).dump());
        QCOMPARE(draft.token.contentHash, rec.candidateHash);
        // Idempotent: storing again returns the same record and writes nothing.
        const auto branches = w.svc->branches().take().size();
        auto again = storeIngestedCandidate(*w.svc, ws::processIdGenerator(), w.task, prov(), base, r, kAt);
        QVERIFY(again.ok() && !again.value().created);
        QCOMPARE(again.value().recordHash, stored.value().recordHash);
        QCOMPARE(w.svc->branches().take().size(), branches);
        // The record holds no prompt or transcript material.
        const auto bytes = w.store.read().take()->blobs().get(stored.value().recordHash).take();
        QVERIFY(bytes.find("Walking") == std::string::npos && bytes.find("transcript") == std::string::npos);
    }

    void refusals() {
        Workspace w;
        const auto base = w.head();
        IngestResult bad = checkNotePatch(base.envelope.score, IngestScope::bars("x", 1, 2, {"Bass"}), chorusPatch(base.envelope.score));
        QVERIFY(bad.outcome == IngestOutcome::Quarantined);
        const auto branches = w.svc->branches().take().size();
        auto q = storeIngestedCandidate(*w.svc, ws::processIdGenerator(), w.task, prov(), base, bad, kAt);
        QVERIFY(!q.ok());
        QCOMPARE(q.error().code, std::string("cand.not_accepted"));
        auto nullTask = storeIngestedCandidate(*w.svc, ws::processIdGenerator(), ws::TaskId{}, prov(), base, w.accepted(), kAt);
        QCOMPARE(nullTask.error().code, std::string("cand.task"));
        CandidateProvenance noRole = prov();
        noRole.role.clear();
        QCOMPARE(storeIngestedCandidate(*w.svc, ws::processIdGenerator(), w.task, noRole, base, w.accepted(), kAt).error().code,
                 std::string("cand.provenance"));
        StagedCandidateCheck invalid;
        QCOMPARE(storeStagedCandidate(*w.svc, ws::processIdGenerator(), w.task, prov(), base, invalid, kAt).error().code,
                 std::string("cand.not_accepted"));
        w.store.setReadOnly(true);
        QVERIFY(!storeIngestedCandidate(*w.svc, ws::processIdGenerator(), w.task, prov(), base, w.accepted(), kAt).ok());
        w.store.setReadOnly(false);
        QCOMPARE(w.svc->branches().take().size(), branches);
        QVERIFY(listCandidates(*w.svc, w.task).take().empty());
    }

    void stagedProposalIsRecordedWithoutNewBranch() {
        Workspace w;
        const auto base = w.head();
        const auto r = w.accepted();
        // As song.propose does: a candidate version on its own draft branch.
        auto env = ws::envelopeWithScore(base.envelope, *r.candidate, "agent proposal").take();
        auto saved = ws::saveCandidate(*w.svc, base, "assistant/c", env, "assistant", "proposal").take();
        auto verdict = ingestToolRun(*w.svc, base, scope(), {}, {}, {StagedCandidateRef{"song.propose", saved.revision.str(), saved.branch, saved.hash, base.token.str()}});
        QVERIFY(verdict.ok() && verdict.staged.size() == 1);
        const auto branches = w.svc->branches().take().size();
        auto stored = storeStagedCandidate(*w.svc, ws::processIdGenerator(), w.task, prov(), base, verdict.staged.front(), kAt);
        QVERIFY2(stored.ok(), stored.ok() ? "" : stored.error().message.c_str());
        QCOMPARE(w.svc->branches().take().size(), branches);
        QCOMPARE(stored.value().record.candidateRevision, saved.revision);
        QCOMPARE(stored.value().record.resultHash, r.resultHash);
    }

    void availableAfterReopenWithoutTranscripts() {
        Workspace w;
        const auto base = w.head();
        auto stored = storeIngestedCandidate(*w.svc, ws::processIdGenerator(), w.task, prov(), base, w.accepted(), kAt).take();
        // A second task's candidate is not listed for the first task.
        auto other = ws::processIdGenerator().next<ws::IdKind::Task>().take();
        NotePatch p2;
        p2.add = {NoteAdd{"Bass", 50, 12 * kBar, 240, 80}};
        QVERIFY(storeIngestedCandidate(*w.svc, ws::processIdGenerator(), other, prov(), base, checkNotePatch(base.envelope.score, scope(), p2), kAt).ok());
        // Reopen: a new service on the same store; transcripts disabled and none exist.
        auto reopened = ws::WorkspaceService::open(w.store).take();
        auto rd = w.store.read().take();
        QVERIFY(!rd->transcriptSettings().take()->enabled);
        QVERIFY(rd->transcriptList().take().empty());
        auto list = listCandidates(reopened, w.task).take();
        QCOMPARE(list.size(), std::size_t(1));
        QCOMPARE(list.front().recordHash, stored.recordHash);
        QVERIFY(list.front().record == stored.record);
        auto loaded = loadCandidate(reopened, stored.recordHash);
        QVERIFY2(loaded.ok(), loaded.ok() ? "" : loaded.error().message.c_str());
        QCOMPARE(notePatchHash(loaded.value().patch), stored.record.resultHash);
        QCOMPARE(ws::envelopeHash(loaded.value().envelope), stored.record.candidateHash);
        // The person approves: main advances to exactly the candidate content.
        auto person = ws::DocumentBridge::attach(reopened).take();
        auto committed = approveCandidate(person, stored.record, "approve bass");
        QVERIFY2(committed.ok(), committed.ok() ? "" : committed.error().message.c_str());
        QCOMPARE(committed.value().token.contentHash, stored.record.candidateHash);
        // A candidate prepared on the old base is now stale and stays available.
        auto second = listCandidates(reopened, other).take();
        QCOMPARE(second.size(), std::size_t(1));
        auto stale = approveCandidate(person, second.front().record, "approve other");
        QVERIFY(!stale.ok());
        QCOMPARE(stale.error().code, std::string("ws.service.stale"));
        QVERIFY(loadCandidate(reopened, second.front().recordHash).ok());
    }

    void orphanedDraftVersionIsLinked() {
        // A crash after the draft version was saved but before the record transaction: the version exists, no record.
        Workspace w;
        const auto base = w.head();
        const auto r = w.accepted();
        auto env = ws::candidateEnvelope(base.envelope, *r.candidate, "candidate of bass_specialist").take();
        auto orphan = ws::saveCandidate(*w.svc, base, std::string(kCandidateBranchStem) + "bass_specialist", env, "bass_specialist", "x").take();
        QVERIFY(listCandidates(*w.svc, w.task).take().empty());  // never reported as a saved candidate
        const auto branches = w.svc->branches().take().size();
        auto stored = storeIngestedCandidate(*w.svc, ws::processIdGenerator(), w.task, prov(), base, r, kAt);
        QVERIFY(stored.ok() && stored.value().created);
        QCOMPARE(w.svc->branches().take().size(), branches);  // linked, not duplicated
        QCOMPARE(stored.value().record.candidateRevision, orphan.revision);
    }

    void durableTaskRowsAreRequiredWhenAsked() {
        Workspace w;
        DurableSessionConfig cfg;
        cfg.branch = "main";
        auto session = SessionService(w.store).create(cfg, planSongDag({{"chorus", 9, 16}}).take(), TaskActor::user()).take();
        const SessionTaskView* bassTask = nullptr;
        for (const auto& t : session.tasks)
            if (t.kind == TaskKind::Bass) bassTask = &t;
        QVERIFY(bassTask);
        const CandidateStoreOptions strict{true};
        CandidateProvenance p = prov();
        p.role = bassTask->record.role;
        auto ok = storeIngestedCandidate(*w.svc, ws::processIdGenerator(), bassTask->record.id, p, w.head(), w.accepted(), kAt, strict);
        QVERIFY2(ok.ok(), ok.ok() ? "" : ok.error().message.c_str());
        QCOMPARE(storeIngestedCandidate(*w.svc, ws::processIdGenerator(), w.task, p, w.head(), w.accepted(), kAt, strict).error().code,
                 std::string("cand.task"));
        CandidateProvenance wrongRole = p;
        wrongRole.role = "independent_critic";
        QCOMPARE(storeIngestedCandidate(*w.svc, ws::processIdGenerator(), bassTask->record.id, wrongRole, w.head(), w.accepted(), kAt, strict).error().code,
                 std::string("cand.provenance"));
    }

    void corruptionIsDetected() {
        Workspace w;
        auto stored = storeIngestedCandidate(*w.svc, ws::processIdGenerator(), w.task, prov(), w.head(), w.accepted(), kAt).take();
        QVERIFY(w.store.corruptBlobForTest(stored.record.patchHash, "{\"add\":[],\"modify\":[],\"remove\":[1]}"));
        QVERIFY(!loadCandidate(*w.svc, stored.recordHash).ok());
        Workspace w2;
        auto s2 = storeIngestedCandidate(*w2.svc, ws::processIdGenerator(), w2.task, prov(), w2.head(), w2.accepted(), kAt).take();
        QVERIFY(w2.store.corruptBlobForTest(s2.recordHash, "{}"));
        QVERIFY(!loadCandidate(*w2.svc, s2.recordHash).ok());
        QVERIFY(!listCandidates(*w2.svc, w2.task).ok());
        QVERIFY(!loadCandidate(*w2.svc, "not-a-hash").ok());
    }

    void recordJsonRoundTrip() {
        Workspace w;
        auto stored = storeIngestedCandidate(*w.svc, ws::processIdGenerator(), w.task, prov(), w.head(), w.accepted(), kAt).take();
        const Json j = candidateRecordToJson(stored.record);
        QCOMPARE(j["schema"].asString(), std::string(kCandidateRecordSchema));
        QVERIFY(candidateRecordFromJson(j).value() == stored.record);
        Json broken = j;
        broken["schema"] = Json("mg.candidate/9");
        QCOMPARE(candidateRecordFromJson(broken).error().code, std::string("cand.record"));
    }
};

MG_QTEST_GUILESS_MAIN(test_candidate_store, CandidateStoreTest)
#include "test_candidate_store.moc"
