// MG-339 (extended by MG-340/MG-341): crash tests with a real child process (tests/tools/workspace_crash_child.cpp).
// The child runs a scenario on a workspace file up to an exact point, prints READY and blocks; this test kills it with
// QProcess::kill (TerminateProcess on Windows), then reopens the file in this process and checks what survived:
//   receipt-after-commit   the proposal is available with exactly the candidate and envelope hashes the child reported
//   receipt-before-commit  no candidate exists; recovery marks the attempt uncertain (idempotently) and sends nothing
// Process-kill evidence only: no power cut or drive-cache behaviour is simulated or claimed.
#include <QProcess>
#include <QTemporaryDir>
#include <QtTest>

#include <string>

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
        child.setArguments({db, scenario});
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

private slots:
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

QTEST_GUILESS_MAIN(TestWorkspaceCrash)
#include "test_workspace_crash.moc"
