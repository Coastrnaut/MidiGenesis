// MG-339 (extended by MG-340/MG-341): crash tests with a real child process (tests/tools/workspace_crash_child.cpp).
// The child runs a scenario on a workspace file up to an exact point, prints READY and blocks; this test kills it with
// QProcess::kill (TerminateProcess on Windows), then reopens the file in this process and checks what survived:
//   receipt-after-commit   the proposal is available with exactly the candidate and envelope hashes the child reported
//   receipt-before-commit  no candidate exists; recovery marks the attempt uncertain (idempotently) and sends nothing
//   intent-committed       (MG-340) the attempt is still "intent"; reopening sends nothing; it can be sent exactly once
//   dispatch-marked        (MG-340) recovery marks it uncertain; it can never be dispatched again; nothing was sent
//   after-send             (MG-340) one request in the log; reopening adds none; it can never be dispatched again
//   correction-before-link (MG-4981) no corrected candidate and no link; the repeat gives one of each
//   correction-stored      (MG-4981) the corrected candidate has its link to the original; the repeat adds nothing
// MG-341: after a kill, the reopened workspace lists the request with its outcome and the person's choices (Retry /
// Abandon with a possible-charge explanation, or Send / Abandon for a never-sent one); nothing is resent until the
// person retries explicitly, and an acknowledged retry sends exactly one new request.
// Process-kill evidence only: no power cut or drive-cache behaviour is simulated or claimed.
#include "mg_test_main.h"
#include <QFile>
#include <QProcess>
#include <QTemporaryDir>
#include <QtTest>

#include <algorithm>
#include <string>
#include <vector>

#include "correction_song_fixture.h"
#include "midigenesis/core/json.h"
#include "midigenesis/workspace/request_journal.h"
#include "midigenesis/workspace_qt/sqlite_store.h"

using namespace mg::ws;

class TestWorkspaceCrash : public QObject {
    Q_OBJECT

    // Starts the child, waits for its READY line, kills it and returns the JSON it reported.
    mg::Json runAndKill(const QString& db, const QString& scenario) {
        QProcess child;
        child.setProgram(QStringLiteral(MG_CRASH_CHILD));
        child.setArguments({QStringLiteral(MG_CRASH_CHILD_PROGRAM), db, scenario});
        child.start();
        if (!child.waitForStarted(30000)) {
            qWarning() << "child did not start";
            return {};
        }
        QByteArray buffer;
        while (!buffer.contains('\n')) {
            if (!child.waitForReadyRead(60000)) break;
            buffer += child.readAllStandardOutput();
        }
        child.kill();  // TerminateProcess
        child.waitForFinished(30000);
        if (child.exitStatus() != QProcess::CrashExit && child.exitCode() == 0) qWarning() << "child was not killed";
        const QByteArray line = buffer.left(buffer.indexOf('\n')).trimmed();
        const QByteArray prefix = "READY " + scenario.toUtf8() + " ";
        if (!line.startsWith(prefix)) {
            qWarning() << "unexpected child output" << line << child.readAllStandardError();
            return {};
        }
        auto j = mg::Json::parse(line.mid(prefix.size()).toStdString());
        return j.ok() ? j.value() : mg::Json();
    }

    std::string path(const QTemporaryDir& d) const { return d.filePath(QStringLiteral("workspace.sqlite")).toUtf8().toStdString(); }

    static int requestCount(const std::string& db) {
        QFile f(QString::fromStdString(db + ".requests.log"));
        if (!f.open(QIODevice::ReadOnly)) return 0;
        return static_cast<int>(f.readAll().count('\n'));
    }
    static mg::Status appendRequest(const std::string& db, const DispatchPermit& p) {
        QFile f(QString::fromStdString(db + ".requests.log"));
        if (!f.open(QIODevice::Append)) return mg::Status::fail("test.log", "cannot open request log");
        f.write(QByteArray::fromStdString(p.attempt().str() + "\n"));
        return mg::okStatus();
    }

    // Reopen after the kill, recover, and check the restart rules common to the MG-340 kill points.
    void checkRestart(const QString& scenario, int sentBefore, DispatchState afterRecover) {
        QTemporaryDir dir;
        const std::string db = path(dir);
        const mg::Json reported = runAndKill(QString::fromStdString(db), scenario);
        QVERIFY(reported.isObject());
        QCOMPARE(requestCount(db), sentBefore);
        auto store = SqliteWorkspaceStore::open(db);
        QVERIFY(store.ok());
        QVERIFY(store.value()->integrityProblems().value().empty());
        RequestJournal journal(*store.value());
        const auto session = SessionId::parse(reported["session"].asString()).value();
        QCOMPARE(journal.budgetUsage(session).value().countedMicros, reported["counted"].asInt());  // durable budget
        auto rec = journal.recover();
        QVERIFY(rec.ok());
        QCOMPARE(requestCount(db), sentBefore);  // reopening and recovery send nothing
        const auto att = AttemptId::parse(reported["attempt"].asString()).value();
        QCOMPARE(store.value()->read().value()->attempt(att).value()->state, afterRecover);
        QCOMPARE(journal.budgetUsage(session).value().countedMicros, reported["counted"].asInt());
        auto send = [&](const DispatchPermit& p) { return appendRequest(db, p); };
        if (afterRecover == DispatchState::Intent) {
            QVERIFY(journal.dispatch(att, send).ok());  // the never-sent request is sent exactly once, on request
            QCOMPARE(requestCount(db), sentBefore + 1);
            QCOMPARE(journal.dispatch(att, send).error().code, std::string("ws.journal.state"));
            QCOMPARE(requestCount(db), sentBefore + 1);
        } else {
            QCOMPARE(journal.dispatch(att, send).error().code, std::string("ws.journal.state"));  // never twice
            QCOMPARE(journal.beginDispatch(att).error().code, std::string("ws.journal.state"));
            QCOMPARE(requestCount(db), sentBefore);
        }
    }

    // MG-4981: a correction is stored in a song on disk by a second program, which is killed at `scenario`. The song is opened
    // again twice: once to look, once to ask for the same correction again.
    void checkCorrection(const QString& scenario, bool stored) {
        QTemporaryDir dir;
        const mg::Json reported = runAndKill(QString::fromStdString(path(dir)), scenario);
        QVERIFY(reported.isObject());
        // The kill came at the right place: the candidate was written in the open transaction, or everything was stored.
        if (stored) QCOMPARE(reported["writes"].asInt(), std::int64_t(3));
        else QCOMPARE(reported["newest"].asString(), std::string(mg::orch::kCandidateStoredEvent));
        const auto task = TaskId::parse(reported["task"].asString()).value();
        const std::string original = reported["original"].asString();
        std::string child = stored ? reported["child"].asString() : std::string();
        for (const bool again : {false, true}) {
            auto store = SqliteWorkspaceStore::open(path(dir));
            QVERIFY2(store.ok(), store.ok() ? "" : store.error().message.c_str());
            QVERIFY(store.value()->integrityProblems().value().empty());
            auto song = WorkspaceService::open(*store.value());
            QVERIFY(song.ok());
            if (again) {
                auto r = mgtest::correctOriginal(song.value(), processIdGenerator(), original);
                QVERIFY2(r.ok(), r.ok() ? "" : r.error().message.c_str());
                QCOMPARE(r.value().stored.created, !stored);
                if (stored) QCOMPARE(r.value().stored.recordHash, child);  // the one that is there
                else child = r.value().stored.recordHash;
            }
            const std::size_t expected = stored || again ? 1 : 0;
            const auto candidates = mg::orch::listCandidates(song.value(), task);
            const auto links = mg::orch::candidateLineage(song.value(), task);
            QVERIFY(candidates.ok() && links.ok());
            QCOMPARE(candidates.value().size(), 1 + expected);
            QCOMPARE(links.value().size(), expected);
            if (expected == 0) continue;
            QCOMPARE(links.value()[0].parent, original);
            QCOMPARE(links.value()[0].child, child);
            QVERIFY(std::any_of(candidates.value().begin(), candidates.value().end(), [&](const auto& c) { return c.recordHash == child; }));
        }
    }

private slots:
    void killBeforeTheLinkLeavesNoCorrectedCandidate() { checkCorrection(QStringLiteral("correction-before-link"), false); }
    void killAfterTheCorrectionKeepsCandidateAndLink() { checkCorrection(QStringLiteral("correction-stored"), true); }
    void killAfterIntentNeverSendsOnRestart() { checkRestart(QStringLiteral("intent-committed"), 0, DispatchState::Intent); }
    void killAfterDispatchMarkNeverRedispatches() { checkRestart(QStringLiteral("dispatch-marked"), 0, DispatchState::Uncertain); }
    void killAfterSendNeverRedispatches() { checkRestart(QStringLiteral("after-send"), 1, DispatchState::Uncertain); }

    void killAfterSendOffersExplicitRetry() {
        QTemporaryDir dir;
        const std::string db = path(dir);
        const mg::Json reported = runAndKill(QString::fromStdString(db), QStringLiteral("after-send"));
        QVERIFY(reported.isObject());
        QCOMPARE(requestCount(db), 1);
        auto store = SqliteWorkspaceStore::open(db);
        QVERIFY(store.ok());
        RequestJournal journal(*store.value());
        QVERIFY(journal.recover().ok());
        const auto att = AttemptId::parse(reported["attempt"].asString()).value();
        auto pending = journal.pendingDecisions(100);
        QVERIFY(pending.ok());
        const PendingDecision* item = nullptr;
        for (const auto& p : pending.value())
            if (p.attempt.id == att) item = &p;
        QVERIFY(item);
        QCOMPARE(item->outcome, Outcome::Unknown);
        QVERIFY(item->billable);
        QVERIFY((item->choices == std::vector<Resolution>{Resolution::Retry, Resolution::Abandon}));
        QVERIFY(item->explanation.find("may already have been charged") != std::string::npos);
        QCOMPARE(requestCount(db), 1);  // listing sends nothing
        auto send = [&](const DispatchPermit& p) { return appendRequest(db, p); };
        QCOMPARE(journal.resolve(att, Resolution::Retry, Actor::user()).error().code, std::string("ws.journal.confirmation"));
        QCOMPARE(journal.resolve(att, Resolution::Retry, Actor::agent("melody"), {true}).error().code, std::string("ws.journal.not_permitted"));
        QCOMPARE(requestCount(db), 1);
        auto retry = journal.resolve(att, Resolution::Retry, Actor::user(), {true});
        QVERIFY(retry.ok() && retry->retryAttempt);
        QCOMPARE(requestCount(db), 1);  // resolving records the choice; it does not send
        QVERIFY(journal.dispatch(*retry->retryAttempt, send).ok());
        QCOMPARE(requestCount(db), 2);  // exactly one new request
        QCOMPARE(journal.dispatch(att, send).error().code, std::string("ws.journal.state"));
        QCOMPARE(journal.dispatch(*retry->retryAttempt, send).error().code, std::string("ws.journal.state"));
        QCOMPARE(requestCount(db), 2);
        auto entry = store.value()->read().value()->journalEntry(*retry->retryAttempt).value();
        QVERIFY(entry && entry->retryOf == att);
    }

    void killAfterIntentOffersSendOrAbandon() {
        QTemporaryDir dir;
        const std::string db = path(dir);
        const mg::Json reported = runAndKill(QString::fromStdString(db), QStringLiteral("intent-committed"));
        QVERIFY(reported.isObject());
        auto store = SqliteWorkspaceStore::open(db);
        QVERIFY(store.ok());
        RequestJournal journal(*store.value());
        QVERIFY(journal.recover().ok());
        const auto att = AttemptId::parse(reported["attempt"].asString()).value();
        auto pending = journal.pendingDecisions(100).value();
        auto it = std::find_if(pending.begin(), pending.end(), [&](const PendingDecision& p) { return p.attempt.id == att; });
        QVERIFY(it != pending.end());
        QCOMPARE(it->outcome, Outcome::NeverSent);
        QVERIFY((it->choices == std::vector<Resolution>{Resolution::Send, Resolution::Abandon}));
        QVERIFY(it->explanation.find("Nothing was charged") != std::string::npos);
        QVERIFY(journal.resolve(att, Resolution::Abandon, Actor::user()).ok());
        QCOMPARE(requestCount(db), 0);
        QCOMPARE(journal.dispatch(att, [&](const DispatchPermit& p) { return appendRequest(db, p); }).error().code,
                 std::string("ws.journal.state"));
        QCOMPARE(requestCount(db), 0);
        const auto session = SessionId::parse(reported["session"].asString()).value();
        QCOMPARE(journal.budgetUsage(session).value().countedMicros, std::int64_t(0));  // never sent, abandoned: nothing counted
    }

    void killAfterReceiptCommitRestoresExactCandidate() {
        QTemporaryDir dir;
        const mg::Json reported = runAndKill(QString::fromStdString(path(dir)), QStringLiteral("receipt-after-commit"));
        QVERIFY(reported.isObject());
        auto store = SqliteWorkspaceStore::open(path(dir));
        QVERIFY2(store.ok(), store.ok() ? "" : store.error().message.c_str());
        QVERIFY(store.value()->integrityProblems().value().empty());
        RequestJournal journal(*store.value());
        auto rec = journal.recover();
        QVERIFY(rec.ok());
        QVERIFY(rec->markedUncertain.empty());  // the attempt completed before the kill
        auto avail = journal.availableProposals(10);
        QVERIFY(avail.ok());
        QCOMPARE(avail->size(), std::size_t(1));
        QCOMPARE(avail->front().id.str(), reported["proposal"].asString());
        auto ap = journal.proposal(avail->front().id);
        QVERIFY(ap.ok());
        QCOMPARE(ap->candidate.id.str(), reported["candidate"].asString());
        QCOMPARE(ap->candidate.resultHash, reported["candidateHash"].asString());
        QCOMPARE(ap->envelopeHash, reported["envelopeHash"].asString());
        QCOMPARE(envelopeHash(ap->proposed), reported["envelopeHash"].asString());
        auto att = AttemptId::parse(reported["attempt"].asString());
        QVERIFY(att.ok());
        auto a = store.value()->read().value()->attempt(att.value()).value();
        QVERIFY(a && a->state == DispatchState::Completed && !a->usage.known);
    }

    void killBeforeReceiptCommitMarksUncertain() {
        QTemporaryDir dir;
        const mg::Json reported = runAndKill(QString::fromStdString(path(dir)), QStringLiteral("receipt-before-commit"));
        QVERIFY(reported.isObject());
        auto store = SqliteWorkspaceStore::open(path(dir));
        QVERIFY(store.ok());
        QVERIFY(store.value()->integrityProblems().value().empty());
        auto att = AttemptId::parse(reported["attempt"].asString()).value();
        {
            auto rd = std::move(store.value()->read()).take();
            QVERIFY(!rd->candidateForAttempt(att).value());
            QCOMPARE(rd->attempt(att).value()->state, DispatchState::Dispatched);
        }
        RequestJournal journal(*store.value());
        auto rec = journal.recover();
        QVERIFY(rec.ok());
        QCOMPARE(rec->markedUncertain.size(), std::size_t(1));
        QCOMPARE(rec->markedUncertain[0].str(), att.str());
        QCOMPARE(store.value()->read().value()->attempt(att).value()->state, DispatchState::Uncertain);
        QVERIFY(journal.availableProposals(10)->empty());
        QVERIFY(journal.recover()->markedUncertain.empty());  // idempotent
    }
};

MG_QTEST_GUILESS_MAIN(test_workspace_crash, TestWorkspaceCrash)
#include "test_workspace_crash.moc"
