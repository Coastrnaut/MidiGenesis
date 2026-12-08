// MG-325: per-project lock with two real processes. tests/tools/workspace_lock_holder is the other app instance.
// Second opener read-only with the holder described; edits refused; takeover refused while held and granted after a
// clean release; a killed holder never keeps the workspace locked and is diagnosed as a crashed session; same-process
// double open; unreadable description; missing directory; and the description carries no host, user or path.
#include "mg_test_main.h"
#include <QDir>
#include <QElapsedTimer>
#include <QFile>
#include <QJsonDocument>
#include <QJsonObject>
#include <QProcess>
#include <QTemporaryDir>
#include <QThread>
#include <QtTest>

#include "midigenesis/workspace/service.h"
#include "midigenesis/workspace_qt/project_lock.h"

using namespace mg::ws;

namespace {
std::string u8(const QString& s) { return s.toUtf8().toStdString(); }

ChangeRequest edit(const Snapshot& base, int pitch) {
    mg::Composition c;
    mg::Track t;
    t.id = c.allocateId();
    t.name = "Lead";
    mg::Note n;
    n.id = c.allocateId();
    n.duration = 480;
    n.pitch = pitch;
    t.notes.push_back(n);
    c.tracks.push_back(t);
    ChangeRequest r;
    r.branch = "main";
    r.baseToken = base.token.str();
    r.proposed = envelopeFromScore(c).value();
    r.reason = "edit";
    return r;
}
}  // namespace

class TestWorkspaceLock : public QObject {
    Q_OBJECT

    // Starts the holder and waits for "holding <pid>".
    bool startHolder(QProcess& p, const QString& dir) {
        p.setProgram(QStringLiteral(MG_LOCK_HOLDER));
        p.setArguments({QStringLiteral(MG_LOCK_HOLDER_PROGRAM), dir});
        p.setProcessChannelMode(QProcess::SeparateChannels);
        p.start();
        if (!p.waitForStarted(10000)) return false;
        QElapsedTimer t;
        t.start();
        while (t.elapsed() < 15000) {
            if (p.canReadLine() || p.waitForReadyRead(200)) {
                const QByteArray line = p.readLine().trimmed();
                if (line.startsWith("holding")) return true;
                if (!line.isEmpty()) qWarning() << "holder said" << line;
            }
            if (p.state() == QProcess::NotRunning) {
                qWarning() << "holder exited" << p.exitCode() << p.readAllStandardError();
                return false;
            }
        }
        return false;
    }

private slots:
    void secondInstanceIsReadOnlyAndHandoffIsExplicit() {
        QTemporaryDir dir;
        QProcess holder;
        QVERIFY(startHolder(holder, dir.path()));
        auto opened = openWorkspaceDirectory(u8(dir.path()), "test-1");
        QVERIFY2(opened.ok(), opened.ok() ? "" : opened.error().message.c_str());
        QVERIFY(opened->readOnly);
        QVERIFY(!opened->lock);
        QCOMPARE(opened->diagnosis.status, LockStatus::HeldByOther);
        QVERIFY(opened->diagnosis.holder.has_value());
        QCOMPARE(static_cast<qint64>(opened->diagnosis.holder->pid), holder.processId());
        QCOMPARE(opened->diagnosis.holder->appVersion, std::string("lock-holder-1"));
        QVERIFY(!opened->diagnosis.holder->released);
        QVERIFY(opened->diagnosis.message.find(std::to_string(holder.processId())) != std::string::npos);
        // Reads work; every mutation is refused.
        auto svc = WorkspaceService::open(*opened->store);
        QVERIFY(svc.ok());
        auto head = svc->snapshot("main");
        QVERIFY(head.ok());
        QCOMPARE(svc->commit(edit(head.value(), 64), Actor::user()).error().code, std::string("ws.service.read_only"));
        // Takeover while the holder runs: refused, still read-only.
        auto up = tryUpgrade(opened.value(), u8(dir.path()), "test-1");
        QVERIFY(up.ok());
        QVERIFY(!up.value());
        QVERIFY(opened->readOnly);
        // The holder closes cleanly; the explicit takeover now succeeds and edits are accepted.
        holder.write("release\n");
        QVERIFY(holder.waitForFinished(15000));
        QCOMPARE(holder.exitCode(), 0);
        auto up2 = tryUpgrade(opened.value(), u8(dir.path()), "test-1");
        QVERIFY(up2.ok());
        QVERIFY(up2.value());
        QVERIFY(!opened->readOnly && opened->lock && opened->lock->held());
        QCOMPARE(opened->diagnosis.status, LockStatus::Acquired);
        QVERIFY(!opened->diagnosis.previousSessionCrashed);
        QVERIFY(opened->diagnosis.holder && opened->diagnosis.holder->released);
        auto svc2 = WorkspaceService::open(*opened->store);
        QVERIFY(svc2.ok());
        auto head2 = svc2->snapshot("main").value();
        QVERIFY(svc2->commit(edit(head2, 65), Actor::user()).ok());
    }

    void killedHolderIsDiagnosedNotStuck() {
        QTemporaryDir dir;
        QProcess holder;
        QVERIFY(startHolder(holder, dir.path()));
        const qint64 deadPid = holder.processId();
        holder.kill();  // simulated crash: no release
        QVERIFY(holder.waitForFinished(15000));
        // The OS releases a dead process's lock, possibly after a short delay (S474): retry for up to 5 s.
        QElapsedTimer t;
        t.start();
        std::optional<OpenedWorkspace> ws;
        while (t.elapsed() < 5000) {
            auto o = openWorkspaceDirectory(u8(dir.path()), "test-2");
            QVERIFY(o.ok());
            if (!o->readOnly) {
                ws.emplace(std::move(o).take());
                break;
            }
            QThread::msleep(50);
        }
        QVERIFY2(ws.has_value(), "the crashed holder's lock was not released within 5 s");
        qInfo() << "writer after crash in" << t.elapsed() << "ms";
        QCOMPARE(ws->diagnosis.status, LockStatus::Acquired);
        QVERIFY(ws->diagnosis.previousSessionCrashed);
        QVERIFY(ws->diagnosis.holder.has_value());
        QCOMPARE(static_cast<qint64>(ws->diagnosis.holder->pid), deadPid);
        QVERIFY(ws->diagnosis.message.find("without closing") != std::string::npos);
        // The data the crashed holder committed is intact.
        auto svc = WorkspaceService::open(*ws->store);
        QVERIFY(svc.ok());
        QVERIFY(svc->snapshot("main").ok());
        QVERIFY(ws->store->integrityProblems().value().empty());
    }

    void sameProcessDoubleOpenIsReadOnly() {
        QTemporaryDir dir;
        auto first = openWorkspaceDirectory(u8(dir.path()), "test-3");
        QVERIFY(first.ok() && !first->readOnly);
        QVERIFY(WorkspaceService::create(*first->store, "same process").ok());
        auto second = openWorkspaceDirectory(u8(dir.path()), "test-3");
        QVERIFY(second.ok());
        QVERIFY(second->readOnly);
        QCOMPARE(second->diagnosis.status, LockStatus::HeldByOther);
        QCOMPARE(second->diagnosis.holder->session, first->lock->self().session);
        // The holder's description is untouched by the second open.
        QVERIFY(first->lock->held());
        QVERIFY(first->lock->release().ok());
        QVERIFY(first->lock->release().ok());  // idempotent
    }

    void descriptionHasNoPersonalDataAndUnreadableIsReported() {
        // MAC-TEST-030 (fix round F5): the login name is USERNAME on Windows and USER on POSIX. An empty name would make
        // the check below vacuous (every body contains ""), so it is skipped then, after the other checks have run.
        QByteArray userName = qgetenv("USERNAME");
        if (userName.isEmpty()) userName = qgetenv("USER");
        QTemporaryDir dir;
        {
            auto ws = openWorkspaceDirectory(u8(dir.path()), "test-4");
            QVERIFY(ws.ok() && !ws->readOnly);
            QFile f(dir.filePath(QString::fromLatin1(kLockFileName)));
            QVERIFY(f.open(QIODevice::ReadOnly));  // shared read while held
            const QByteArray body = f.readAll();
            const QJsonObject o = QJsonDocument::fromJson(body).object();
            QStringList keys = o.keys();
            keys.sort();
            QCOMPARE(keys, (QStringList{"app", "appVersion", "pid", "schema", "session", "startedAt", "state"}));
            QCOMPARE(o.value("state").toString(), QStringLiteral("held"));
            QVERIFY(!body.contains(QDir::homePath().toUtf8()));
            QVERIFY(!body.contains(QSysInfo::machineHostName().toUtf8()));
            if (!userName.isEmpty()) QVERIFY(!body.contains(userName));
        }
        // After a clean release the description says released.
        {
            QFile f(dir.filePath(QString::fromLatin1(kLockFileName)));
            QVERIFY(f.open(QIODevice::ReadOnly));
            QCOMPARE(QJsonDocument::fromJson(f.readAll()).object().value("state").toString(), QStringLiteral("released"));
        }
        // A garbage description never blocks acquisition; it is reported as unreadable.
        {
            QFile f(dir.filePath(QString::fromLatin1(kLockFileName)));
            QVERIFY(f.open(QIODevice::WriteOnly | QIODevice::Truncate));
            f.write("\x01\x02 not json");
        }
        auto ws = openWorkspaceDirectory(u8(dir.path()), "test-4");
        QVERIFY(ws.ok() && !ws->readOnly);
        QVERIFY(!ws->diagnosis.descriptionReadable);
        QVERIFY(!ws->diagnosis.previousSessionCrashed);
        // Missing directory.
        auto missing = ProjectLock::tryAcquire(u8(dir.filePath(QStringLiteral("nope"))), "test-4");
        QVERIFY(!missing.ok());
        QCOMPARE(missing.error().code, std::string("ws.lock.dir"));
        if (userName.isEmpty()) QSKIP("neither USERNAME nor USER is set, so the no-login-name check could not run");
    }
};

MG_QTEST_GUILESS_MAIN(test_workspace_lock, TestWorkspaceLock)
#include "test_workspace_lock.moc"
