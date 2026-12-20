// MG-560 crash after candidate commit. Two candidate paths are killed (TerminateProcess) right after the durable write
// and before any view refresh, on real SQLite song folders, then reopened as the studio does:
//  A. provider result (tests/fault/fault_dispatch_child.cpp): the bass_specialist answer arrived through the real
//     provider factory chain and RequestJournal::recordReceipt stored it as candidate + pending proposal;
//       receipt-committed  killed right after its COMMIT statement ran (inside recordReceipt, before it returned)
//       receipt-returned   killed after recordReceipt returned, before anything showed it
//     -> the proposal is available on reopen with exactly the stored hashes, the studio's recovery summary lists it,
//        the request is not offered for retry (it completed), the transport attempt count stays 1 and the ledger
//        charged exactly one request: no paid regeneration.
//  B. role candidate (tests/fault/fault_candidate_child.cpp): MG-363 storeIngestedCandidate in a guided session;
//       killed before and after the COMMIT of every write transaction of the store, and after it returned
//     -> the candidate exists exactly once or (before its commit) not at all; once stored it appears in the MG-454
//        approval inbox when the task waits for approval, without generating anything again.
// Sensitivity: a missing candidate, a duplicated candidate and a resend are reported. Process-kill simulation only; no
// power cut (MG-351 owner step). Scripted, labelled mocks only.
#include "mg_test_main.h"
#include <QDir>
#include <QTemporaryDir>
#include <QtTest>

#include <set>
#include <string>
#include <vector>

#include "fault_harness.h"
#include "fault_oracle.h"
#include "fault_pipeline.h"
#include "fault_session_setup.h"
#include "midigenesis/workspace/request_journal.h"

using namespace mg;
using namespace mg::fault;

namespace {

std::string u8(const QString& s) { return s.toUtf8().toStdString(); }

std::unique_ptr<ws::SqliteWorkspaceStore> openSong(const std::string& folder) {
    auto s = ws::SqliteWorkspaceStore::open(dbPath(folder));
    if (!s.ok()) qFatal("open failed: %s", s.error().code.c_str());
    return std::move(s).take();
}

// Provider-result oracle: exactly one pending proposal whose candidate holds `envelopeHash`, the attempt completed and
// not pending a decision, one transport attempt, one charged request.
std::vector<std::string> receiptViolations(const std::string& folder, const std::string& envelopeHash, int transport) {
    std::vector<std::string> v;
    auto store = openSong(folder);
    ws::RequestJournal journal(*store);
    auto available = journal.availableProposals(10);
    if (!available.ok() || available.value().size() != 1) {
        v.push_back("expected exactly one available proposal, found " + std::to_string(available.ok() ? available.value().size() : 0));
    } else {
        auto p = journal.proposal(available.value().front().id);
        if (!p.ok()) v.push_back("the stored proposal does not decode: " + p.error().code);
        else if (p.value().envelopeHash != envelopeHash) v.push_back("the stored candidate is not the received result");
    }
    auto pending = journal.pendingDecisions(10);
    if (!pending.ok() || !pending.value().empty()) v.push_back("the completed request is offered for retry");
    if (transportAttempts(folder) != transport) v.push_back("transport attempts changed: the result was requested again");
    auto usage = ws::ProviderBudgetLedger(*store).usage(kBudget);
    if (!usage.ok() || usage.value().requests != 1) v.push_back("charged requests differ from one");
    return v;
}

std::vector<orch::StoredCandidate> candidatesOf(ws::WorkspaceStore& store, const std::string& session, const char* key) {
    ws::IdGenerator ids;
    auto song = ws::WorkspaceService::open(store, ids);
    if (!song.ok()) return {};
    orch::SessionService sessions(store, ids, mgtest::StepClock{});
    auto sid = ws::SessionId::parse(session);
    if (!sid.ok()) return {};
    auto task = mgtest::taskId(sessions, sid.value(), key);
    auto list = orch::listCandidates(song.value(), task);
    return list.ok() ? list.value() : std::vector<orch::StoredCandidate>{};
}

}  // namespace

class TestCrashAfterCandidate : public QObject {
    Q_OBJECT

    ChildRun runChild(const char* program, const char* name, const QTemporaryDir& dir, const QStringList& args, std::string& folder) {
        folder = u8(dir.filePath(QStringLiteral("song")));
        QDir().mkpath(QString::fromStdString(folder));
        return runToReady(QString::fromLatin1(program), QStringList{QString::fromLatin1(name), QString::fromStdString(folder)} + args);
    }

    void receiptPoint(const QString& point) {
        QTemporaryDir dir;
        std::string folder;
        const ChildRun r = runChild(MG_FAULT_DISPATCH_CHILD, MG_FAULT_DISPATCH_CHILD_PROGRAM, dir, {point}, folder);
        QVERIFY2(r.ok, qPrintable(r.why));
        QVERIFY(!r.acks.empty());
        const Json& ack = r.acks.back();  // acknowledged just before the receipt: response validated, envelope known
        const std::string envelope = ack["proposedEnvelopeHash"].asString();
        QVERIFY(!envelope.empty());
        QCOMPARE(transportAttempts(folder), 1);
        auto v = receiptViolations(folder, envelope, 1);
        QVERIFY2(v.empty(), qPrintable(joined(v)));
        // Nothing else moved: song, versions and locks are as acknowledged.
        {
            auto store = openSong(folder);
            auto fp = crashFingerprint(*store, ack["session"].asString(), kBudget).value();
            const auto c = canonicalViolations(ack, fp, {"attempts", "tasks", "proposals", "candidates"});
            QVERIFY2(c.empty(), qPrintable(joined(c)));
        }
        const StudioReopen re = reopenInStudio(QString::fromStdString(folder));
        QVERIFY2(re.ok, qPrintable(re.error));
        QCOMPARE(re.transportAttemptsDelta, std::uint64_t{0});
        QCOMPARE(re.pendingProposals, std::size_t{1});
        QCOMPARE(re.pendingDecisions, std::size_t{0});
        QVERIFY2(re.summary.contains(QStringLiteral("1 proposal(s) wait for your review")), qPrintable(re.summary));
        v = receiptViolations(folder, envelope, 1);
        QVERIFY2(v.empty(), qPrintable(joined(v)));
        qInfo("MG-560 point=%s proposals=1 attempts_after_reopen=%d charged_requests=1 summary=\"%s\"", qPrintable(point),
              transportAttempts(folder), qPrintable(re.summary));
    }

private slots:
    // MG-1938: book this check's injected faults (recovered when the check passed).
    void cleanup() { mg::fault::faultTallyCheckEnd(QTest::currentTestFailed()); }
    // MG-1938: the fault recovery record for backlog.cap_0392.ac01_fault_recovery_tally.
    void cleanupTestCase() { mg::fault::faultTallyWrite("test_crash_after_candidate"); }
    void receiptCommitted() { receiptPoint(QStringLiteral("receipt-committed")); }
    void receiptReturned() { receiptPoint(QStringLiteral("receipt-returned")); }

    void roleCandidateEveryCommit() {
        QTemporaryDir countDir;
        std::string countFolder;
        const QString child = QStringLiteral(MG_FAULT_CANDIDATE_CHILD);
        countFolder = u8(countDir.filePath(QStringLiteral("count")));
        QDir().mkpath(QString::fromStdString(countFolder));
        const ChildRun counted = runToExit(child, {QStringLiteral(MG_FAULT_CANDIDATE_CHILD_PROGRAM), QString::fromStdString(countFolder), QStringLiteral("count")});
        QVERIFY2(counted.ok, qPrintable(counted.why));
        std::vector<int> transactions;
        for (const QByteArray& raw : counted.output.split('\n')) {
            const QList<QByteArray> parts = raw.trimmed().split(' ');
            if (parts.size() == 3 && parts[0] == "TX") transactions.push_back(parts[1].toInt());
        }
        QVERIFY(!transactions.empty());
        int absent = 0, present = 0, restored = 0;
        std::set<std::string> refusedRestore;
        for (int t : transactions)
            for (const char* phase : {"before", "after"}) {
                QTemporaryDir dir;
                std::string folder;
                const ChildRun r = runChild(MG_FAULT_CANDIDATE_CHILD, MG_FAULT_CANDIDATE_CHILD_PROGRAM, dir, {QStringLiteral("kill"), QString::number(t), QString::fromLatin1(phase)}, folder);
                QVERIFY2(r.ok && !r.acks.empty(), qPrintable(r.why));
                const Json& ack = r.acks.front();
                {
                    // Before any recovery: the rest of the song exactly as acknowledged.
                    auto raw = openSong(folder);
                    const auto rc = canonicalViolations(ack, crashFingerprint(*raw).value(), {"candidates", "heads"});
                    QVERIFY2(rc.empty(), qPrintable(joined(rc)));
                }
                const StudioReopen re = reopenInStudio(QString::fromStdString(folder));
                QVERIFY2(re.ok, qPrintable(re.error));
                QCOMPARE(re.transportAttemptsDelta, std::uint64_t{0});
                auto store = openSong(folder);
                const auto list = candidatesOf(*store, ack["session"].asString(), "bass@s01");
                QVERIFY2(list.size() <= 1, "a candidate was duplicated");
                // The studio's Recover applied the documented MG-357 restart rule (running task interrupted, session
                // interrupted); everything else is unchanged.
                auto fp = crashFingerprint(*store).value();
                const auto c = canonicalViolations(ack, fp, {"candidates", "heads", "sessions", "tasks"});
                QVERIFY2(c.empty(), qPrintable(joined(c)));
                // Once the last transaction committed, the candidate must be there.
                if (t == transactions.back() && std::string(phase) == "after") QCOMPARE(list.size(), std::size_t{1});
                (list.empty() ? absent : present)++;
                // The agent stores the same result again after the restart (it had no acknowledgement): the earlier
                // draft version is linked, so there is exactly one candidate and no second draft version or branch.
                {
                    const std::size_t branchesBefore = fp["persistence"]["heads"].asObject().size();
                    ws::IdGenerator ids;
                    auto song = ws::WorkspaceService::open(*store, ids).take();
                    orch::SessionService sessions(*store, ids, mgtest::StepClock{});
                    const auto sid = ws::SessionId::parse(ack["session"].asString()).value();
                    auto again = mgtest::produceCandidate(song, sessions, sid, "bass@s01", "main", 47);
                    if (again.ok()) {
                        QCOMPARE(candidatesOf(*store, ack["session"].asString(), "bass@s01").size(), std::size_t{1});
                        const auto heads = crashFingerprint(*store).value()["persistence"]["heads"].asObject().size();
                        const std::size_t ackHeads = ack["persistence"]["heads"].asObject().size();
                        const QString detail = QStringLiteral("tx %1 %2: branches acknowledged %3, after kill %4, after storing again %5")
                                                   .arg(t).arg(QString::fromLatin1(phase)).arg(ackHeads).arg(branchesBefore).arg(heads);
                        QVERIFY2(heads == branchesBefore || (list.empty() && heads == branchesBefore + 1 && branchesBefore == ackHeads),
                                 qPrintable(QStringLiteral("storing the same result again created a second draft branch: ") + detail));
                        ++restored;
                    } else {
                        refusedRestore.insert(again.error().code);
                    }
                }
            }
        std::string refused;
        for (const auto& r : refusedRestore) refused += r + " ";
        qInfo("MG-560 role candidate: %zu write transaction(s) x 2 phases: %d kills without candidate, %d with exactly one; "
              "storing again after the restart: %d linked to exactly one candidate, refused codes: %s",
              transactions.size(), absent, present, restored, refused.empty() ? "none" : refused.c_str());
        QVERIFY(restored > 0);
    }

    void roleCandidateReturned() {
        QTemporaryDir dir;
        std::string folder;
        const ChildRun r = runChild(MG_FAULT_CANDIDATE_CHILD, MG_FAULT_CANDIDATE_CHILD_PROGRAM, dir, {QStringLiteral("returned")}, folder);
        QVERIFY2(r.ok, qPrintable(r.why));
        const Json& ready = r.ready;
        {
            auto raw = openSong(folder);
            const auto rc = canonicalViolations(ready, crashFingerprint(*raw).value());
            QVERIFY2(rc.empty(), qPrintable(joined(rc)));  // exactly the acknowledged state, candidate included
        }
        const StudioReopen re = reopenInStudio(QString::fromStdString(folder));
        QVERIFY2(re.ok, qPrintable(re.error));
        QCOMPARE(re.transportAttemptsDelta, std::uint64_t{0});
        auto store = openSong(folder);
        auto fp = crashFingerprint(*store).value();
        const auto c = canonicalViolations(ready, fp, {"sessions", "tasks"});  // MG-357 restart rule only
        QVERIFY2(c.empty(), qPrintable(joined(c)));
        const auto list = candidatesOf(*store, ready["session"].asString(), "bass@s01");
        QCOMPARE(list.size(), std::size_t{1});
        QCOMPARE(list.front().recordHash, ready["candidate"].asString());
        // The agent's next step after the reopen: the task waits for approval and the inbox shows the stored candidate.
        ws::IdGenerator ids;
        auto song = ws::WorkspaceService::open(*store, ids).take();
        orch::SessionService sessions(*store, ids, mgtest::StepClock{});
        orch::GuidedMode guided(song, sessions, ids, mgtest::StepClock{});
        const auto sid = ws::SessionId::parse(ready["session"].asString()).value();
        const mgtest::Mover gated = [&](const ws::TaskId& t, orch::TaskState from, std::uint32_t n, orch::TaskState to,
                                        const orch::TaskActor& a) -> Status {
            auto x = guided.transition(t, from, n, to, a, "after reopen");
            if (!x.ok()) return x.error();
            return okStatus();
        };
        // The person's Resume after the restart rule interrupted the task, then the agent submits the stored result.
        QVERIFY(sessions.resume(sid, orch::TaskActor::user()).ok());
        QCOMPARE(sessions.load(sid).value().task("bass@s01")->state, orch::TaskState::Interrupted);
        QVERIFY(mgtest::moveTask(sessions, sid, "bass@s01", orch::TaskState::Queued, orch::TaskActor::user(), gated).ok());
        QVERIFY(mgtest::moveTask(sessions, sid, "bass@s01", orch::TaskState::Ready, orch::TaskActor::systemActor(), gated).ok());
        QVERIFY(mgtest::moveTask(sessions, sid, "bass@s01", orch::TaskState::Running, orch::TaskActor::agent("bass_specialist"), gated).ok());
        QVERIFY(mgtest::moveTask(sessions, sid, "bass@s01", orch::TaskState::WaitingApproval, orch::TaskActor::agent("bass_specialist"), gated).ok());
        auto inbox = orch::buildApprovalInbox(song, sessions);
        QVERIFY(inbox.ok());
        QCOMPARE(inbox.value().items.size(), std::size_t{1});
        QCOMPARE(inbox.value().items[0].candidate, ready["candidate"].asString());
        QCOMPARE(inbox.value().items[0].role, std::string("bass_specialist"));
        QVERIFY(store->read().value()->attempts(std::nullopt, 100).value().empty());  // no request was created to regenerate
    }

    void sensitivity() {
        // A provider result killed before its receipt committed (MG-559 point) does not satisfy the candidate oracle.
        QTemporaryDir dir;
        std::string folder;
        const ChildRun r = runChild(MG_FAULT_DISPATCH_CHILD, MG_FAULT_DISPATCH_CHILD_PROGRAM, dir, {QStringLiteral("receipt-in-transaction")}, folder);
        QVERIFY2(r.ok, qPrintable(r.why));
        QVERIFY(!receiptViolations(folder, "0000", 1).empty());
        // A resend is reported.
        QVERIFY(reopenInStudio(QString::fromStdString(folder)).ok);
        {
            auto store = openSong(folder);
            CrashPipeline pipe(folder);
            auto chain = pipe.claude(*store);
            QVERIFY(chain.ok());
            (void)chain.value()->send(roleRequest());
        }
        QVERIFY(!receiptViolations(folder, "0000", 1).empty());
        // A duplicated role candidate (stored a second time) is reported by the exactly-once rule.
        QTemporaryDir dir2;
        std::string folder2;
        const ChildRun r2 = runChild(MG_FAULT_CANDIDATE_CHILD, MG_FAULT_CANDIDATE_CHILD_PROGRAM, dir2, {QStringLiteral("returned")}, folder2);
        QVERIFY2(r2.ok, qPrintable(r2.why));
        auto store = openSong(folder2);
        ws::IdGenerator ids;
        auto song = ws::WorkspaceService::open(*store, ids).take();
        orch::SessionService sessions(*store, ids, mgtest::StepClock{});
        const auto sid = ws::SessionId::parse(r2.ready["session"].asString()).value();
        QVERIFY(mgtest::produceCandidate(song, sessions, sid, "bass@s01", "main", 48).ok());
        QVERIFY(candidatesOf(*store, r2.ready["session"].asString(), "bass@s01").size() > 1);
        QVERIFY(!canonicalViolations(r2.ready, crashFingerprint(*store).value()).empty());
    }
};

MG_QTEST_MAIN(test_crash_after_candidate, TestCrashAfterCandidate)
#include "test_crash_after_candidate.moc"
