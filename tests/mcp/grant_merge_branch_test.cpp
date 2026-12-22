// MG-1710 (AC-3) backlog.cap_0255.ac03_grant_refuses_missing_or_pathlike_branch: the real midigenesis_ws_mcp, launched on
// a fresh workspace that holds only main, refuses --grant-merge naming a branch that does not exist or a path-like name
// (../main, /main, main/, a//b, ./x) with exit 2, the contract message on stderr and nothing on stdout; --grant-merge main
// with its input closed at once starts and exits 0 (control). Offline: a local stdio program only. An archived branch
// takes the same refusal path as a missing one. Stops only the processes it started.
#include "mg_test_main.h"
#include <QDir>
#include <QProcess>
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
    return svc->commit(r, Actor::user()).ok();
}

struct Launch {
    int exitCode = -1;
    bool finished = false;
    QByteArray out;
    QByteArray err;
};

Launch launch(const std::string& dir, const QString& branch) {
    QProcess p;
    p.start(QStringLiteral(MG_WS_MCP_EXE), {"--workspace", QString::fromStdString(dir), "--grant-merge", branch});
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

    void existingBranchStarts() {
        const Launch l = launch(dir_, "main");
        QVERIFY2(l.finished, "the server did not end");
        QVERIFY2(l.exitCode == 0, l.err.constData());
        QVERIFY2(l.err.contains("merges into main granted"), l.err.constData());
        qInfo("grant_merge_branch: OK (1 missing and 5 path-like names refused, main granted)");
    }
};

MG_QTEST_GUILESS_MAIN(grant_merge_branch, TestGrantMergeBranch)
#include "grant_merge_branch_test.moc"
