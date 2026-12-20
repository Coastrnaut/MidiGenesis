// MG-559 crash after dispatch. The helper process (tests/fault/fault_dispatch_child.cpp) sends one bass_specialist
// request through the real provider factory chain on a real SQLite song folder and is killed (TerminateProcess) at:
//   in-call                   the scripted transport recorded the attempt (the request "left"); no answer returned yet
//   response-before-receipt   the chain returned a valid answer (ledger settled); the receipt was not started
//   receipt-in-transaction    recordReceipt's write transaction staged everything; killed before its COMMIT ran
// After reopening the song as the studio does, the request is visible as uncertain ("sent, outcome unknown, may already
// have been charged") with Retry/Abandon, nothing is resent automatically (the transport attempt count stays 1), the
// accounted budget is unchanged (no refund is assumed, also not when the person abandons the request) and no result,
// candidate or proposal appears that had not been committed. Only an acknowledged retry sends exactly one new request.
// Sensitivity: an automatic resend, a refund (the open ledger attempt settled as unsent) and a lost request record are
// reported by the oracle. Process-kill simulation only; no power cut (MG-351 owner step). Scripted, labelled mocks only.
#include "mg_test_main.h"
#include <QDir>
#include <QTemporaryDir>
#include <QtTest>

#include <algorithm>
#include <string>
#include <vector>

#include "fault_harness.h"
#include "fault_oracle.h"
#include "fault_pipeline.h"
#include "midigenesis/orchestration/resume_routing.h"
#include "midigenesis/workspace/request_journal.h"

using namespace mg;
using namespace mg::fault;

namespace {

QByteArray& allChildOutput() {
    static QByteArray out;
    return out;
}

std::string u8(const QString& s) { return s.toUtf8().toStdString(); }

std::unique_ptr<ws::SqliteWorkspaceStore> openSong(const std::string& folder) {
    auto s = ws::SqliteWorkspaceStore::open(dbPath(folder));
    if (!s.ok()) qFatal("open failed: %s", s.error().code.c_str());
    return std::move(s).take();
}

Json fingerprintOf(const std::string& folder, const Json& ids) {
    auto store = openSong(folder);
    auto fp = crashFingerprint(*store, ids["session"].asString(), kBudget);
    if (!fp.ok()) qFatal("fingerprint failed: %s", fp.error().code.c_str());
    return fp.value();
}

std::string attemptState(const Json& fp, const std::string& attempt) {
    for (const auto& a : fp["persistence"]["attempts"].asArray())
        if (a["id"].asString() == attempt) return a["state"].asString();
    return "missing";
}

std::string ledgerState(const std::string& folder) {
    auto store = openSong(folder);
    auto rows = ws::ProviderBudgetLedger(*store).attempts(kBudget);
    if (!rows.ok() || rows.value().size() != 1) return "?";
    return std::string(ws::attemptStateName(rows.value().front().state));
}

}  // namespace

class TestCrashAfterDispatch : public QObject {
    Q_OBJECT

    Json killAt(const QTemporaryDir& dir, const QString& point, std::string& folder) {
        folder = u8(dir.filePath(QStringLiteral("song")));
        QDir().mkpath(QString::fromStdString(folder));
        const ChildRun run = runToReady(QStringLiteral(MG_FAULT_DISPATCH_CHILD), {QStringLiteral(MG_FAULT_DISPATCH_CHILD_PROGRAM), QString::fromStdString(folder), point});
        allChildOutput() += run.output + run.errors;
        if (!run.ok || run.point != point) {
            qWarning() << run.why;
            return {};
        }
        return run.ready;
    }

    // Kill, raw reopen (= acknowledged), studio reopen (zero attempts), uncertain classification, unchanged budget.
    void crashAndCheck(const QString& point, const char* ledgerAtKill) {
        QTemporaryDir dir;
        std::string folder;
        const Json ack = killAt(dir, point, folder);
        QVERIFY(ack.isObject());
        const std::string attempt = ack["attempt"].asString();
        QCOMPARE(ack["transportAttempts"].asInt(), std::int64_t{1});  // the request had reached the transport
        QCOMPARE(transportAttempts(folder), 1);
        QCOMPARE(attemptState(ack, attempt), std::string("dispatched"));
        QCOMPARE(ledgerState(folder), std::string(ledgerAtKill));
        // Before any recovery: exactly the acknowledged state (no result, candidate or proposal appeared).
        const Json raw = fingerprintOf(folder, ack);
        const auto rc = canonicalViolations(ack, raw);
        QVERIFY2(rc.empty(), qPrintable(joined(rc)));
        const auto rb = budgetViolations(ack, raw);
        QVERIFY2(rb.empty(), qPrintable(joined(rb)));
        QVERIFY(raw["persistence"]["proposals"].asArray().empty());
        QVERIFY(raw["persistence"]["candidates"].asArray().empty());
        // The studio's startup sends nothing.
        const StudioReopen re = reopenInStudio(QString::fromStdString(folder));
        QVERIFY2(re.ok, qPrintable(re.error));
        QCOMPARE(re.transportAttemptsDelta, std::uint64_t{0});
        QCOMPARE(re.networkObjectsDelta, std::uint64_t{0});
        const auto tv = transportViolations(1, transportAttempts(folder));
        QVERIFY2(tv.empty(), qPrintable(joined(tv)));
        const Json after = fingerprintOf(folder, ack);
        const auto c = canonicalViolations(ack, after, {"attempts", "tasks"});
        QVERIFY2(c.empty(), qPrintable(joined(c)));
        const auto b = budgetViolations(ack, after);
        QVERIFY2(b.empty(), qPrintable(joined(b)));
        QCOMPARE(attemptState(after, attempt), std::string("uncertain"));
        QCOMPARE(ledgerState(folder), std::string(ledgerAtKill));  // the ledger record is neither refunded nor resettled
        // Visible to the person, with the possible charge explained.
        auto store = openSong(folder);
        ws::RequestJournal journal(*store);
        auto pending = journal.pendingDecisions(10);
        QVERIFY(pending.ok() && pending.value().size() == 1);
        QCOMPARE(pending.value().front().outcome, ws::Outcome::Unknown);
        QVERIFY((pending.value().front().choices == std::vector<ws::Resolution>{ws::Resolution::Retry, ws::Resolution::Abandon}));
        QVERIFY(pending.value().front().explanation.find("may already have been charged") != std::string::npos);
        auto ov = orch::resumeOverview(*store);
        QVERIFY(ov.ok());
        auto it = std::find_if(ov.value().items.begin(), ov.value().items.end(), [&](const orch::ResumeItem& i) { return i.id == attempt; });
        QVERIFY(it != ov.value().items.end());
        QCOMPARE(it->state, std::string("unknown"));
        QVERIFY(it->billable);
        qInfo("MG-559 point=%s condition_after_recover=%s attempts_before=1 attempts_after_reopen=%d accounted_micros=%lld ledger=%s state_after=uncertain",
              qPrintable(point), re.condition.c_str(), transportAttempts(folder), static_cast<long long>(after["accountedMicros"].asInt()),
              ledgerAtKill);
    }

private slots:
    // MG-1938: book this check's injected faults (recovered when the check passed).
    void cleanup() { mg::fault::faultTallyCheckEnd(QTest::currentTestFailed()); }
    void inCall() { crashAndCheck(QStringLiteral("in-call"), "dispatched"); }
    void responseBeforeReceipt() { crashAndCheck(QStringLiteral("response-before-receipt"), "completed"); }
    void receiptInTransaction() { crashAndCheck(QStringLiteral("receipt-in-transaction"), "completed"); }

    // No refund assumption: abandoning the uncertain request keeps its charge; an acknowledged retry sends exactly one.
    void abandonKeepsChargeAndRetryIsExplicit() {
        QTemporaryDir dir;
        std::string folder;
        const Json ack = killAt(dir, QStringLiteral("in-call"), folder);
        QVERIFY(ack.isObject());
        QVERIFY(reopenInStudio(QString::fromStdString(folder)).ok);
        auto store = openSong(folder);
        ws::RequestJournal journal(*store);
        const auto attempt = ws::AttemptId::parse(ack["attempt"].asString()).value();
        const auto sid = ws::SessionId::parse(ack["session"].asString()).value();
        QCOMPARE(journal.resolve(attempt, ws::Resolution::Retry, ws::Actor::user()).error().code, std::string("ws.journal.confirmation"));
        QCOMPARE(transportAttempts(folder), 1);
        ws::ResolveOptions yes;
        yes.acknowledgePossibleDuplicateCharge = true;
        auto retry = journal.resolve(attempt, ws::Resolution::Retry, ws::Actor::user(), yes);
        QVERIFY(retry.ok() && retry.value().retryAttempt);
        CrashPipeline pipe(folder);
        auto chain = pipe.claude(*store);
        QVERIFY(chain.ok());
        const auto req = roleRequest();
        QVERIFY(journal.dispatch(*retry.value().retryAttempt, [&](ws::DispatchPermit p) -> Status {
            if (auto c = p.consume(); !c.ok()) return c;
            auto r = chain.value()->send(req);
            return r.ok ? okStatus() : Status::fail(r.failure.code, r.failure.message);
        }).ok());
        QCOMPARE(transportAttempts(folder), 2);  // exactly one new request
        const auto withRetry = journal.accountedMicros(sid, kBudget).value();
        QVERIFY(withRetry > ack["accountedMicros"].asInt());  // the acknowledged possible duplicate charge
        // A second song: abandoning the uncertain request never lowers the accounted figure.
        QTemporaryDir dir2;
        std::string folder2;
        const Json ack2 = killAt(dir2, QStringLiteral("response-before-receipt"), folder2);
        QVERIFY(ack2.isObject());
        QVERIFY(reopenInStudio(QString::fromStdString(folder2)).ok);
        auto store2 = openSong(folder2);
        ws::RequestJournal journal2(*store2);
        QVERIFY(journal2.resolve(ws::AttemptId::parse(ack2["attempt"].asString()).value(), ws::Resolution::Abandon, ws::Actor::user()).ok());
        auto fp = crashFingerprint(*store2, ack2["session"].asString(), kBudget);
        QVERIFY(fp.ok());
        QVERIFY2(budgetViolations(ack2, fp.value()).empty(), qPrintable(joined(budgetViolations(ack2, fp.value()))));
        QCOMPARE(transportAttempts(folder2), 1);
    }

    void sensitivity() {
        QTemporaryDir dir;
        std::string folder;
        const Json ack = killAt(dir, QStringLiteral("in-call"), folder);
        QVERIFY(ack.isObject());
        QVERIFY(reopenInStudio(QString::fromStdString(folder)).ok);
        auto store = openSong(folder);
        // 1. A refund assumption: the open ledger attempt settled as "failed, unsent" lowers the figure - reported.
        {
            auto rows = ws::ProviderBudgetLedger(*store).attempts(kBudget).value();
            QCOMPARE(rows.size(), std::size_t{1});
            ws::Settlement unsent;
            unsent.outcome = ws::SettleOutcome::FailedUnsent;
            unsent.failureCode = "assumed_unsent";
            QVERIFY(ws::ProviderBudgetLedger(*store).settle(rows.front().id, unsent).ok());
            auto fp = crashFingerprint(*store, ack["session"].asString(), kBudget).value();
            const auto v = budgetViolations(ack, fp);
            QVERIFY2(!v.empty(), "a refunded reservation was not reported");
        }
        // 2. An automatic resend by a faulty startup: reported as a transport violation.
        {
            CrashPipeline pipe(folder);
            auto chain = pipe.claude(*store);
            QVERIFY(chain.ok());
            (void)chain.value()->send(roleRequest());
            QVERIFY(!transportViolations(1, transportAttempts(folder)).empty());
        }
        // 3. A lost request record.
        {
            Json lost = ack;
            lost["persistence"]["attempts"] = Json::array();
            QVERIFY(!canonicalViolations(ack, lost).empty());
        }
    }

    void cleanupTestCase() {
        mg::fault::faultTallyWrite("test_crash_after_dispatch");  // MG-1938 fault recovery record
        const QByteArray out = allChildOutput();
        QVERIFY(!out.isEmpty());
        QVERIFY(!out.contains("Tighten the bass"));
        QVERIFY(!out.contains("\\Users\\") && !out.contains("/Users/"));
    }
};

MG_QTEST_MAIN(test_crash_after_dispatch, TestCrashAfterDispatch)
#include "test_crash_after_dispatch.moc"
