// MG-356: persistence end-to-end matrix. For every stage of a song's life (brief, request intent, dispatch, receipt,
// role candidate, approval, undo, manual edit) a child process (tests/tools/workspace_e2e_child.cpp) runs up to that
// stage on a real SQLite file, prints the persistence fingerprint of what it had acknowledged and is killed with
// TerminateProcess. This test then reopens the file and requires the identical fingerprint (canonical revision and token,
// heads, undo/redo depth, sessions with their brief, tasks, attempts, proposals, decisions and stored candidates): no
// acknowledged result is lost. Reopening sends nothing (the stand-in request log keeps exactly the lines the child wrote,
// the dispatched attempt stays dispatched rather than being resent). After every restart the song is exported as a
// portable archive (MG-353) and imported into a new folder (MG-354); the imported song has the same fingerprint, and
// opening it sends nothing either. Per-stage counts prove the fingerprint holds what each stage produced, and a changed
// proposal status is shown to change it (the oracle is not vacuous). Process-kill evidence only; no power cut is
// simulated or claimed.
#include "mg_test_main.h"
#include <QDir>
#include <QFile>
#include <QProcess>
#include <QTemporaryDir>
#include <QtTest>

#include <string>

#include "midigenesis/core/json.h"
#include "midigenesis/workspace/archive.h"
#include "midigenesis/workspace/archive_import.h"
#include "midigenesis/workspace_qt/sqlite_store.h"
#include "persistence_fingerprint.h"

using namespace mg::ws;

namespace {

std::string u8(const QString& s) { return s.toUtf8().toStdString(); }

int requestLines(const QString& db) {
    QFile f(db + QStringLiteral(".requests.log"));
    if (!f.open(QIODevice::ReadOnly)) return 0;
    return static_cast<int>(f.readAll().count('\n'));
}

}  // namespace

class TestWorkspacePersistenceE2e : public QObject {
    Q_OBJECT

    // Starts the child, waits for READY, kills it and returns the fingerprint it acknowledged.
    QByteArray runAndKill(const QString& db, const QString& stage) {
        QProcess child;
        child.setProgram(QStringLiteral(MG_E2E_CHILD));
        child.setArguments({QStringLiteral(MG_E2E_CHILD_PROGRAM), db, stage});
        child.start();
        if (!child.waitForStarted(30000)) return {};
        QByteArray buffer;
        while (!buffer.contains('\n')) {
            if (!child.waitForReadyRead(60000)) break;
            buffer += child.readAllStandardOutput();
        }
        child.kill();  // TerminateProcess
        child.waitForFinished(30000);
        const QByteArray line = buffer.left(buffer.indexOf('\n')).trimmed();
        const QByteArray prefix = "READY " + stage.toUtf8() + " ";
        if (!line.startsWith(prefix)) {
            qWarning() << "unexpected child output" << line << child.readAllStandardError();
            return {};
        }
        return line.mid(prefix.size());
    }

    static QByteArray fingerprintOf(const QString& db) {
        auto store = SqliteWorkspaceStore::open(u8(db));
        if (!store.ok()) return QByteArray("open failed: ") + store.error().message.c_str();
        auto fp = mg::test::persistenceFingerprint(*store.value());
        if (!fp.ok()) return QByteArray("fingerprint failed: ") + fp.error().message.c_str();
        return QByteArray::fromStdString(fp.value().dump());
    }

    struct Expect {
        std::size_t sessions, tasks, attempts, proposals, candidates, undoDepth;
    };

    void runStage(const QString& stage, int expectedRequests, const char* attemptStateAfter, Expect ex) {
        QTemporaryDir dir;
        QVERIFY(dir.isValid());
        QVERIFY(QDir(dir.path()).mkpath(QStringLiteral("song")));
        const QString db = dir.filePath(QStringLiteral("song/song.db"));
        const QByteArray acknowledged = runAndKill(db, stage);
        QVERIFY2(!acknowledged.isEmpty(), "the child did not report");
        QCOMPARE(requestLines(db), expectedRequests);
        // Restart: identical canonical state and pending queue.
        const QByteArray reopened = fingerprintOf(db);
        QCOMPARE(reopened, acknowledged);
        // Nothing was sent by reopening; an uncertain request is not resent automatically.
        QCOMPARE(requestLines(db), expectedRequests);
        auto fp = mg::Json::parse(reopened.toStdString());
        QVERIFY(fp.ok());
        qInfo("%s: %s", qPrintable(stage), reopened.constData());
        // The fingerprint holds what the stage produced (so equality is not vacuous).
        QCOMPARE(fp.value()["sessions"].asArray().size(), ex.sessions);
        QCOMPARE(fp.value()["tasks"].asArray().size(), ex.tasks);
        QCOMPARE(fp.value()["attempts"].asArray().size(), ex.attempts);
        QCOMPARE(fp.value()["proposals"].asArray().size(), ex.proposals);
        QCOMPARE(fp.value()["candidates"].asArray().size(), ex.candidates);
        QCOMPARE(static_cast<std::size_t>(fp.value()["undoDepth"].asInt()), ex.undoDepth);
        if (attemptStateAfter) {
            QVERIFY(fp.value()["attempts"].isArray() && !fp.value()["attempts"].asArray().empty());
            QCOMPARE(QString::fromStdString(fp.value()["attempts"].asArray().front()["state"].asString()), QString::fromLatin1(attemptStateAfter));
        }
        // Archive round trip of the restarted song.
        const QString archive = dir.filePath(QStringLiteral("song.mgarchive"));
        {
            auto store = SqliteWorkspaceStore::open(u8(db));
            QVERIFY(store.ok());
            ArchiveRequest req;
            req.target = u8(archive);
            auto r = exportArchive(*store.value(), req, sqliteStoreOpener());
            QVERIFY2(r.ok(), r.ok() ? "" : r.error().message.c_str());
        }
        const QString imported = dir.filePath(QStringLiteral("imported"));
        auto r = importArchiveAsNewWorkspace(u8(archive), u8(imported), "song.db", sqliteStoreOpener());
        QVERIFY2(r.ok(), r.ok() ? "" : (r.error().code + ": " + r.error().message).c_str());
        QCOMPARE(fingerprintOf(imported + QStringLiteral("/song.db")), acknowledged);
        QCOMPARE(requestLines(db), expectedRequests);
        QCOMPARE(requestLines(imported + QStringLiteral("/song.db")), 0);
    }

private slots:
    void brief() { runStage(QStringLiteral("brief"), 0, nullptr, {1, 0, 0, 0, 0, 1}); }
    void intent() { runStage(QStringLiteral("intent"), 0, "intent", {1, 1, 1, 0, 0, 1}); }
    void dispatched() { runStage(QStringLiteral("dispatched"), 1, "dispatched", {1, 1, 1, 0, 0, 1}); }
    void receipt() { runStage(QStringLiteral("receipt"), 1, "completed", {1, 1, 1, 1, 0, 1}); }
    void candidate() { runStage(QStringLiteral("candidate"), 1, "completed", {1, 1, 1, 1, 1, 1}); }
    void approved() { runStage(QStringLiteral("approved"), 1, "completed", {1, 1, 1, 1, 1, 2}); }
    void undone() { runStage(QStringLiteral("undone"), 1, "completed", {1, 1, 1, 1, 1, 1}); }  // undo: back one step (one redo step)
    void edited() { runStage(QStringLiteral("edited"), 1, "completed", {1, 1, 1, 1, 1, 2}); }  // edit after undo: redo cleared

    // Oracle sensitivity: a later edit or a changed proposal status is detected as a different fingerprint.
    void fingerprintDetectsChanges() {
        QTemporaryDir dir;
        QVERIFY(dir.isValid());
        const QString db = dir.filePath(QStringLiteral("song.db"));
        const QByteArray acknowledged = runAndKill(db, QStringLiteral("receipt"));
        QVERIFY(!acknowledged.isEmpty());
        {
            auto store = SqliteWorkspaceStore::open(u8(db));
            QVERIFY(store.ok());
            auto rd = store.value()->read();
            QVERIFY(rd.ok());
            auto pending = rd.value()->proposals(ProposalStatus::Pending, 10);
            QVERIFY(pending.ok() && pending.value().size() == 1);
            const ProposalId id = pending.value().front().id;
            rd.value().reset();
            auto tx = store.value()->write();
            QVERIFY(tx.ok());
            QVERIFY(tx.value()->setProposalStatus(id, ProposalStatus::Pending, ProposalStatus::Rejected, utcNow()).ok());
            QVERIFY(tx.value()->commit().ok());
        }
        QVERIFY(fingerprintOf(db) != acknowledged);
    }
};

MG_QTEST_GUILESS_MAIN(test_workspace_persistence_e2e, TestWorkspacePersistenceE2e)
#include "test_workspace_persistence_e2e.moc"
