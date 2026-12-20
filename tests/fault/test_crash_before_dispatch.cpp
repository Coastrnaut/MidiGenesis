// MG-558 crash before dispatch. A helper process (tests/fault/fault_dispatch_child.cpp) prepares one bass_specialist
// request through the real provider factory chain on a real SQLite song folder and is killed (TerminateProcess) at:
//   K1 after-intent                  intent + linked budget reservation committed, dispatch not marked
//   K2 after-dispatch-mark           journal dispatch mark committed, nothing passed to the provider chain
//   K3 in-pipeline-before-transport  every chain layer ran (incl. the ledger dispatch mark), the transport not reached
// The song is then reopened as the studio does (StudioDocument::attachWorkspace: scan, default Recover) and checked:
// the canonical state equals what the helper had acknowledged (nothing lost or duplicated; locks and revision intact),
// the request is classified never sent (K1) or uncertain (K2, K3) with the person's choices, the accounted budget is
// unchanged (no refund assumed, nothing charged again), and reopening made zero transport attempts (scripted transport
// attempt log and the process transport counters). Only the person's explicit Send / acknowledged Retry sends exactly
// one request. A sensitivity slot shows the oracle reports an automatic resend, a resolved-away request, a duplicated
// version, a changed lock and a refunded budget. Process-kill simulation only: no power cut is performed or claimed
// (MG-351 owner step). Every provider is a scripted, labelled mock behind the factory's adapter seam.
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

struct Opened {
    std::unique_ptr<ws::SqliteWorkspaceStore> store;
};
Opened openSong(const std::string& folder, bool readOnly = false) {
    ws::SqliteOptions o;
    o.readOnly = readOnly;
    auto s = ws::SqliteWorkspaceStore::open(dbPath(folder), o);
    if (!s.ok()) qFatal("open failed: %s", s.error().code.c_str());
    return {std::move(s).take()};
}

Json fingerprintOf(const std::string& folder, const Json& ids) {
    auto o = openSong(folder);
    auto fp = crashFingerprint(*o.store, ids["session"].asString(), kBudget);
    if (!fp.ok()) qFatal("fingerprint failed: %s", fp.error().code.c_str());
    return fp.value();
}

std::string attemptState(const Json& fp, const std::string& attempt) {
    for (const auto& a : fp["persistence"]["attempts"].asArray())
        if (a["id"].asString() == attempt) return a["state"].asString();
    return "missing";
}

}  // namespace

class TestCrashBeforeDispatch : public QObject {
    Q_OBJECT

    // Runs the helper to `point` in a fresh song folder below `dir`, kills it and returns the acknowledged JSON.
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

    // Common checks after the kill: raw reopen equals the acknowledged state; studio reopen sends nothing.
    Json reopenAndCheck(const std::string& folder, const Json& ack, const QString& point, const std::vector<std::string>& recoveryMayChange) {
        const int sentBefore = static_cast<int>(ack["transportAttempts"].asInt());
        [&] { QCOMPARE(transportAttempts(folder), sentBefore); }();
        // Before any recovery: exactly what the helper had acknowledged.
        const Json raw = fingerprintOf(folder, ack);
        const auto rawCanon = canonicalViolations(ack, raw);
        const auto rawBudget = budgetViolations(ack, raw);
        [&] { QVERIFY2(rawCanon.empty(), qPrintable(joined(rawCanon))); }();
        [&] { QVERIFY2(rawBudget.empty(), qPrintable(joined(rawBudget))); }();
        // The studio's startup: scan, then the default Recover.
        const StudioReopen re = reopenInStudio(QString::fromStdString(folder));
        [&] { QVERIFY2(re.ok, qPrintable(re.error)); }();
        [&] {
            QCOMPARE(re.transportAttemptsDelta, std::uint64_t{0});
            QCOMPARE(re.hostLookupsDelta, std::uint64_t{0});
            QCOMPARE(re.networkObjectsDelta, std::uint64_t{0});
        }();
        const auto tv = transportViolations(sentBefore, transportAttempts(folder));
        [&] { QVERIFY2(tv.empty(), qPrintable(joined(tv))); }();
        const Json after = fingerprintOf(folder, ack);
        const auto canon = canonicalViolations(ack, after, recoveryMayChange);
        const auto budget = budgetViolations(ack, after);
        [&] { QVERIFY2(canon.empty(), qPrintable(joined(canon))); }();
        [&] { QVERIFY2(budget.empty(), qPrintable(joined(budget))); }();
        qInfo("MG-558 point=%s condition_after_recover=%s attempts_before=%d attempts_after_reopen=%d accounted_micros=%lld state_after=%s",
              qPrintable(point), re.condition.c_str(), sentBefore, transportAttempts(folder),
              static_cast<long long>(after["accountedMicros"].asInt()), attemptState(after, ack["attempt"].asString()).c_str());
        return after;
    }

    // The person's view after reopening: exactly one pending decision for the attempt, with `choices` and `outcome`.
    void checkPending(const std::string& folder, const Json& ack, ws::Outcome outcome, std::vector<ws::Resolution> choices,
                      const char* explanationPart, const char* overviewState, std::vector<std::string> overviewChoices) {
        auto o = openSong(folder);
        ws::RequestJournal journal(*o.store);
        auto pending = journal.pendingDecisions(10);
        QVERIFY(pending.ok());
        QCOMPARE(pending.value().size(), std::size_t{1});
        const auto& d = pending.value().front();
        QCOMPARE(d.attempt.id.str(), ack["attempt"].asString());
        QCOMPARE(d.outcome, outcome);
        QVERIFY(d.choices == choices);
        QVERIFY2(d.explanation.find(explanationPart) != std::string::npos, d.explanation.c_str());
        auto ov = orch::resumeOverview(*o.store);
        QVERIFY(ov.ok());
        auto it = std::find_if(ov.value().items.begin(), ov.value().items.end(),
                               [&](const orch::ResumeItem& i) { return i.kind == orch::ResumeItemKind::Request && i.id == ack["attempt"].asString(); });
        QVERIFY(it != ov.value().items.end());
        QCOMPARE(it->state, std::string(overviewState));
        for (const auto& c : overviewChoices) QVERIFY2(std::find(it->choices.begin(), it->choices.end(), c) != it->choices.end(), c.c_str());
        QVERIFY(it->task && it->task->str() == ack["task"].asString());
    }

private slots:
    // MG-1938: book this check's injected faults (recovered when the check passed).
    void cleanup() { mg::fault::faultTallyCheckEnd(QTest::currentTestFailed()); }
    void afterIntent() {
        QTemporaryDir dir;
        std::string folder;
        const Json ack = killAt(dir, QStringLiteral("after-intent"), folder);
        QVERIFY(ack.isObject());
        QCOMPARE(attemptState(ack, ack["attempt"].asString()), std::string("intent"));
        const Json after = reopenAndCheck(folder, ack, QStringLiteral("after-intent"), {});
        if (QTest::currentTestFailed()) return;
        QCOMPARE(attemptState(after, ack["attempt"].asString()), std::string("intent"));  // never sent stays never sent
        checkPending(folder, ack, ws::Outcome::NeverSent, {ws::Resolution::Send, ws::Resolution::Abandon}, "never sent", "never_sent",
                     {"send", "abandon"});
        // FR-012: the journal says nothing was charged while the ledger keeps the open reservation counted (worst case:
        // one request at its reserved cost) until the person sends or abandons; the figure is unchanged, not refunded.
        QVERIFY(ack["accountedMicros"].asInt() > 0);
        QCOMPARE(after["ledgerRequests"].asInt(), std::int64_t{1});
    }

    void explicitSendAfterIntent() {
        QTemporaryDir dir;
        std::string folder;
        const Json ack = killAt(dir, QStringLiteral("after-intent"), folder);
        QVERIFY(ack.isObject());
        QVERIFY(reopenInStudio(QString::fromStdString(folder)).ok);
        QCOMPARE(transportAttempts(folder), 0);
        auto o = openSong(folder);
        ws::RequestJournal journal(*o.store);
        const auto attempt = ws::AttemptId::parse(ack["attempt"].asString()).value();
        // Agents and the system cannot decide; nothing is sent.
        QCOMPARE(journal.resolve(attempt, ws::Resolution::Send, ws::Actor::agent("bass_specialist")).error().code, std::string("ws.journal.not_permitted"));
        QCOMPARE(journal.resolve(attempt, ws::Resolution::Send, ws::Actor::system()).error().code, std::string("ws.journal.not_permitted"));
        QCOMPARE(transportAttempts(folder), 0);
        // The person's Send: exactly one request, through the same chain layers, adopting the reservation (charged once).
        QVERIFY(journal.resolve(attempt, ws::Resolution::Send, ws::Actor::user()).ok());
        CrashPipeline pipe(folder);
        auto chain = pipe.claude(*o.store);
        QVERIFY(chain.ok());
        QVERIFY(chain.value()->adoptReservation(ws::ProviderAttemptId::parse(ack["reservation"].asString()).value()).ok());
        const auto req = roleRequest();
        ai::StructuredResponse answer;
        QVERIFY(journal.dispatch(attempt, [&](ws::DispatchPermit p) -> Status {
            if (auto c = p.consume(); !c.ok()) return c;
            answer = chain.value()->send(req);
            return okStatus();
        }).ok());
        QVERIFY2(answer.ok, answer.failure.message.c_str());
        QCOMPARE(transportAttempts(folder), 1);
        auto usage = ws::ProviderBudgetLedger(*o.store).usage(kBudget).value();
        QCOMPARE(usage.requests, std::int64_t{1});
        auto sid = ws::SessionId::parse(ack["session"].asString()).value();
        QCOMPARE(journal.accountedMicros(sid, kBudget).value(), usage.knownCostMicros);
        o.store.reset();
        QVERIFY(reopenInStudio(QString::fromStdString(folder)).ok);
        QCOMPARE(transportAttempts(folder), 1);  // a reopen after the person's send sends nothing more
    }

    void afterDispatchMark() {
        QTemporaryDir dir;
        std::string folder;
        const Json ack = killAt(dir, QStringLiteral("after-dispatch-mark"), folder);
        QVERIFY(ack.isObject());
        QCOMPARE(attemptState(ack, ack["attempt"].asString()), std::string("dispatched"));
        const Json after = reopenAndCheck(folder, ack, QStringLiteral("after-dispatch-mark"), {"attempts", "tasks"});
        if (QTest::currentTestFailed()) return;
        QCOMPARE(attemptState(after, ack["attempt"].asString()), std::string("uncertain"));
        QCOMPARE(after["persistence"]["tasks"].asArray().front()["status"].asString(), std::string("uncertain"));
        checkPending(folder, ack, ws::Outcome::Unknown, {ws::Resolution::Retry, ws::Resolution::Abandon}, "may already have been charged",
                     "unknown", {"retry", "abandon"});
    }

    void inPipelineBeforeTransport() {
        QTemporaryDir dir;
        std::string folder;
        const Json ack = killAt(dir, QStringLiteral("in-pipeline-before-transport"), folder);
        QVERIFY(ack.isObject());
        QCOMPARE(attemptState(ack, ack["attempt"].asString()), std::string("dispatched"));
        const Json after = reopenAndCheck(folder, ack, QStringLiteral("in-pipeline-before-transport"), {"attempts", "tasks"});
        if (QTest::currentTestFailed()) return;
        QCOMPARE(attemptState(after, ack["attempt"].asString()), std::string("uncertain"));
        checkPending(folder, ack, ws::Outcome::Unknown, {ws::Resolution::Retry, ws::Resolution::Abandon}, "may already have been charged",
                     "unknown", {"retry", "abandon"});
        // The ledger attempt is still open (dispatched) and charged at its reservation; nothing was settled or refunded.
        auto o = openSong(folder);
        auto rows = ws::ProviderBudgetLedger(*o.store).attempts(kBudget);
        QVERIFY(rows.ok() && rows.value().size() == 1);
        QCOMPARE(std::string(ws::attemptStateName(rows.value().front().state)), std::string("dispatched"));
    }

    void explicitRetryAfterUncertain() {
        QTemporaryDir dir;
        std::string folder;
        const Json ack = killAt(dir, QStringLiteral("after-dispatch-mark"), folder);
        QVERIFY(ack.isObject());
        QVERIFY(reopenInStudio(QString::fromStdString(folder)).ok);
        auto o = openSong(folder);
        ws::RequestJournal journal(*o.store);
        const auto attempt = ws::AttemptId::parse(ack["attempt"].asString()).value();
        // Without acknowledging a possible duplicate charge the retry is refused; nothing is sent.
        QCOMPARE(journal.resolve(attempt, ws::Resolution::Retry, ws::Actor::user()).error().code, std::string("ws.journal.confirmation"));
        QCOMPARE(journal.resolve(attempt, ws::Resolution::Retry, ws::Actor::agent("bass_specialist"), {true}).error().code,
                 std::string("ws.journal.not_permitted"));
        QCOMPARE(transportAttempts(folder), 0);
        ws::ResolveOptions ok;
        ok.acknowledgePossibleDuplicateCharge = true;
        auto retry = journal.resolve(attempt, ws::Resolution::Retry, ws::Actor::user(), ok);
        QVERIFY2(retry.ok(), retry.ok() ? "" : retry.error().message.c_str());
        QVERIFY(retry.value().retryAttempt.has_value());
        CrashPipeline pipe(folder);
        auto chain = pipe.claude(*o.store);
        QVERIFY(chain.ok());
        const auto req = roleRequest();
        QVERIFY(journal.dispatch(*retry.value().retryAttempt, [&](ws::DispatchPermit p) -> Status {
            if (auto c = p.consume(); !c.ok()) return c;
            auto r = chain.value()->send(req);
            return r.ok ? okStatus() : Status::fail(r.failure.code, r.failure.message);
        }).ok());
        QCOMPARE(transportAttempts(folder), 1);
        // The old reservation stays charged (uncertain); the retry is charged on top: the acknowledged duplicate charge.
        auto sid = ws::SessionId::parse(ack["session"].asString()).value();
        QVERIFY(journal.accountedMicros(sid, kBudget).value() > ack["accountedMicros"].asInt());
    }

    void repeatedAndReadOnlyReopen() {
        QTemporaryDir dir;
        std::string folder;
        const Json ack = killAt(dir, QStringLiteral("after-dispatch-mark"), folder);
        QVERIFY(ack.isObject());
        QVERIFY(reopenInStudio(QString::fromStdString(folder)).ok);
        const Json first = fingerprintOf(folder, ack);
        QVERIFY(reopenInStudio(QString::fromStdString(folder)).ok);
        const Json second = fingerprintOf(folder, ack);
        const auto v = canonicalViolations(first, second);
        QVERIFY2(v.empty(), qPrintable(joined(v)));
        QVERIFY(budgetViolations(first, second).empty());
        QCOMPARE(transportAttempts(folder), 0);
        // A read-only opener cannot write recovery marks and sends nothing.
        auto ro = openSong(folder, true);
        ws::RequestJournal journal(*ro.store);
        QVERIFY(!journal.recover().ok());
        auto fp = crashFingerprint(*ro.store, ack["session"].asString(), kBudget);
        QVERIFY(fp.ok());
        QVERIFY(canonicalViolations(first, fp.value()).empty());
        QCOMPARE(transportAttempts(folder), 0);
    }

    // FR-008: the oracle is not vacuous - realistic defects are reported.
    void sensitivity() {
        QTemporaryDir dir;
        std::string folder;
        const Json ack = killAt(dir, QStringLiteral("after-intent"), folder);
        QVERIFY(ack.isObject());
        QVERIFY(reopenInStudio(QString::fromStdString(folder)).ok);
        auto o = openSong(folder);
        ws::RequestJournal journal(*o.store);
        const auto attempt = ws::AttemptId::parse(ack["attempt"].asString()).value();
        // 1. A faulty startup that dispatches the never-sent intent by itself: a transport violation.
        {
            CrashPipeline pipe(folder);
            auto chain = pipe.claude(*o.store);
            QVERIFY(chain.ok());
            QVERIFY(chain.value()->adoptReservation(ws::ProviderAttemptId::parse(ack["reservation"].asString()).value()).ok());
            const auto req = roleRequest();
            QVERIFY(journal.dispatch(attempt, [&](ws::DispatchPermit p) -> Status {
                if (auto c = p.consume(); !c.ok()) return c;
                (void)chain.value()->send(req);
                return okStatus();
            }).ok());
            QVERIFY(!transportViolations(0, transportAttempts(folder)).empty());
            // ... and the charged budget changed as well.
            auto fp = crashFingerprint(*o.store, ack["session"].asString(), kBudget).value();
            QVERIFY(!budgetViolations(ack, fp).empty());
            QVERIFY(!canonicalViolations(ack, fp).empty());  // the attempt left "intent"
        }
        // 2. A duplicated version.
        auto svc = ws::WorkspaceService::open(*o.store).take();
        auto person = ws::DocumentBridge::attach(svc).take();
        {
            Composition c = person.score();
            c.tracks[0].notes[2].pitch += 1;  // an unlocked note
            QVERIFY(person.edit(c, "an extra version").ok());
            auto fp = crashFingerprint(*o.store, ack["session"].asString(), kBudget).value();
            const auto v = canonicalViolations(ack, fp, {"attempts", "tasks"});
            QVERIFY(std::find(v.begin(), v.end(), std::string("number of versions changed (lost or duplicated version)")) != v.end());
        }
        // 3. A changed lock (the person unlocks the Pad track).
        {
            const Json before = crashFingerprint(*o.store, ack["session"].asString(), kBudget).value();
            Composition c = person.score();
            c.tracks[1].locked = false;
            QVERIFY(person.edit(c, "unlock pad").ok());
            auto fp = crashFingerprint(*o.store, ack["session"].asString(), kBudget).value();
            const auto v = canonicalViolations(before, fp);
            QVERIFY(std::find(v.begin(), v.end(), std::string("lock summary changed")) != v.end());
        }
        // 4. A refunded reservation (figure lowered) and a lost request record are reported.
        {
            Json refunded = ack;
            refunded["accountedMicros"] = Json(ack["accountedMicros"].asInt() - 1);
            QVERIFY(!budgetViolations(ack, refunded).empty());
            Json lost = ack;
            lost["persistence"]["attempts"] = Json::array();
            QVERIFY(!canonicalViolations(ack, lost).empty());
        }
    }

    // FR-011: helper output carries ids, hashes and counts only - no prompt text and no personal paths.
    void cleanupTestCase() {
        mg::fault::faultTallyWrite("test_crash_before_dispatch");  // MG-1938 fault recovery record
        const QByteArray out = allChildOutput();
        QVERIFY(!out.isEmpty());
        QVERIFY(!out.contains("Tighten the bass"));
        QVERIFY(!out.contains("You are the bass specialist"));
        QVERIFY(!out.contains("\\Users\\") && !out.contains("/Users/"));
    }
};

MG_QTEST_MAIN(test_crash_before_dispatch, TestCrashBeforeDispatch)
#include "test_crash_before_dispatch.moc"
