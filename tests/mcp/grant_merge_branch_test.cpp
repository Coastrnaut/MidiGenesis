// MG-1710 (AC-3) backlog.cap_0255.ac03_grant_refuses_missing_or_pathlike_branch: the real midigenesis_ws_mcp, launched on
// a fresh workspace that holds only main, refuses --grant-merge naming a branch that does not exist or a path-like name
// (../main, /main, main/, a//b, ./x) with exit 2, the contract message on stderr and nothing on stdout; --grant-merge main
// with its input closed at once starts and exits 0 (control). Offline: a local stdio program only. Stops only the
// processes it started.
// MG-4121: a branch `old` starts when granted (control), and after it is marked archived in the test's own temporary
// workspace the same launch exits 2 with the missing-branch message, so only the archived check refuses it. The option
// given twice (the same name, or two names) exits 2 with "given more than once" before serving.
#include "mg_test_main.h"
#include <QDir>
#include <QProcess>
#include <QSqlDatabase>
#include <QSqlQuery>
#include <QStringList>
#include <QTemporaryDir>
#include <QtTest>

#include <string>

#include "midigenesis/core/score.h"
#include "midigenesis/workspace/envelope.h"
#include "midigenesis/workspace/service.h"
#include "midigenesis/workspace_qt/project_lock.h"
#include "midigenesis/workspace_qt/sqlite_store.h"

using namespace mg::ws;

namespace {
constexpr int kBoundMs = 20000;

bool buildWorkspace(const std::string& dir) {
    auto opened = openWorkspaceDirectory(dir, "test-grant-merge-branch");
    if (!opened.ok() || opened->readOnly) return false;
    auto svc = WorkspaceService::create(*opened->store, "grant check song");
    if (!svc.ok()) return false;
    mg::Composition c;
    mg::Track t;
    t.id = c.allocateId();
    t.name = "Lead";
    mg::Note n;
    n.id = c.allocateId();
    n.start = 0;
    n.duration = 960;
    n.pitch = 60;
    n.velocity = 90;
    t.notes.push_back(n);
    c.tracks.push_back(t);
    auto head = svc->snapshot("main");
    if (!head.ok()) return false;
    ChangeRequest r;
    r.branch = "main";
    r.baseToken = head->token.str();
    r.proposed = envelopeFromScore(c).value();
    r.kind = ChangeKind::ManualEdit;
    r.reason = "MG-1710 fixture";
    if (!svc->commit(r, Actor::user()).ok()) return false;
    return svc->createBranch("old", BranchKind::Alternative, "main", Actor::user()).ok();  // MG-4121: archived later
}

// MG-4121: marks a branch archived in the test's own temporary workspace (the service has no archive call).
bool markArchived(const std::string& dir, const QString& branch) {
    bool ok = false;
    {
        QSqlDatabase db = QSqlDatabase::addDatabase(QStringLiteral("QSQLITE"), QStringLiteral("mg4121_archive"));
        db.setDatabaseName(QString::fromStdString(dir) + "/" + QString::fromLatin1(kDatabaseFileName));
        if (db.open()) {
            QSqlQuery q(db);
            q.prepare(QStringLiteral("UPDATE branches SET archived = 1 WHERE name = ?"));
            q.addBindValue(branch);
            ok = q.exec() && q.numRowsAffected() == 1;
            db.close();
        }
    }
    QSqlDatabase::removeDatabase(QStringLiteral("mg4121_archive"));
    return ok;
}

struct Launch {
    int exitCode = -1;
    bool finished = false;
    QByteArray out;
    QByteArray err;
};

Launch launchArgs(const std::string& dir, const QStringList& extra) {
    QProcess p;
    p.start(QStringLiteral(MG_WS_MCP_EXE), QStringList{"--workspace", QString::fromStdString(dir)} + extra);
    Launch l;
    if (!p.waitForStarted(kBoundMs)) return l;
    p.closeWriteChannel();  // input closed at once: a started server exits at end of input
    l.finished = p.waitForFinished(kBoundMs);
    if (!l.finished) {
        p.kill();
        p.waitForFinished(5000);
        return l;
    }
    l.exitCode = p.exitStatus() == QProcess::NormalExit ? p.exitCode() : -1;
    l.out = p.readAllStandardOutput();
    l.err = p.readAllStandardError();
    return l;
}
Launch launch(const std::string& dir, const QString& branch) { return launchArgs(dir, {"--grant-merge", branch}); }
}  // namespace

class TestGrantMergeBranch : public QObject {
    Q_OBJECT
    QTemporaryDir tmp_;
    std::string dir_;

private slots:
    void initTestCase() {
        QVERIFY(tmp_.isValid());
        dir_ = (tmp_.path() + "/ws").toStdString();
        QDir().mkpath(QString::fromStdString(dir_));
        QVERIFY(buildWorkspace(dir_));
    }

    void missingBranchRefused() {
        const Launch l = launch(dir_, "nope");
        QVERIFY2(l.finished, "the server did not end");
        QCOMPARE(l.exitCode, 2);
        QVERIFY(l.out.isEmpty());
        QVERIFY2(l.err.contains("--grant-merge: no branch 'nope' in this workspace"), l.err.constData());
    }

    void pathLikeRefused_data() {
        QTest::addColumn<QString>("name");
        for (const char* n : {"../main", "/main", "main/", "a//b", "./x"}) QTest::newRow(n) << QString::fromLatin1(n);
    }
    void pathLikeRefused() {
        QFETCH(QString, name);
        const Launch l = launch(dir_, name);
        QVERIFY2(l.finished, "the server did not end");
        QCOMPARE(l.exitCode, 2);
        QVERIFY(l.out.isEmpty());
        QVERIFY2(l.err.contains("is path-like"), l.err.constData());
    }

    // MG-4121 (AC-4): the control launch before the mark starts, so the refusal after it comes only from the archived check.
    void archivedBranchRefused() {
        const Launch before = launch(dir_, "old");
        QVERIFY2(before.finished, "the server did not end");
        QVERIFY2(before.exitCode == 0, before.err.constData());
        QVERIFY2(before.err.contains("merges into old granted"), before.err.constData());
        QVERIFY(markArchived(dir_, "old"));
        const Launch l = launch(dir_, "old");
        QVERIFY2(l.finished, "the server did not end");
        QCOMPARE(l.exitCode, 2);
        QVERIFY(l.out.isEmpty());
        QVERIFY2(l.err.contains("--grant-merge: no branch 'old' in this workspace"), l.err.constData());
    }

    void grantGivenTwice_data() {
        QTest::addColumn<QStringList>("args");
        QTest::newRow("same name") << QStringList{"--grant-merge", "main", "--grant-merge", "main"};
        QTest::newRow("two names") << QStringList{"--grant-merge", "main", "--grant-merge", "nope"};
    }
    void grantGivenTwice() {
        QFETCH(QStringList, args);
        const Launch l = launchArgs(dir_, args);
        QVERIFY2(l.finished, "the server did not end");
        QCOMPARE(l.exitCode, 2);
        QVERIFY(l.out.isEmpty());
        QVERIFY2(l.err.contains("--grant-merge given more than once"), l.err.constData());
    }

    void existingBranchStarts() {
        const Launch l = launch(dir_, "main");
        QVERIFY2(l.finished, "the server did not end");
        QVERIFY2(l.exitCode == 0, l.err.constData());
        QVERIFY2(l.err.contains("merges into main granted"), l.err.constData());
        qInfo("grant_merge_branch: OK (1 missing, 1 archived and 5 path-like names refused, the option twice refused 2 of 2, "
              "main granted)");
    }
};

MG_QTEST_GUILESS_MAIN(grant_merge_branch, TestGrantMergeBranch)
#include "grant_merge_branch_test.moc"
