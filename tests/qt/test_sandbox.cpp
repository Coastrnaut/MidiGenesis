// MG-096: adversarial fixtures are denied access or terminated; if isolation is unavailable execution is refused.
#include "mg_test_main.h"
#include <QDir>
#include <QStandardPaths>
#include <QTcpServer>
#include <QTemporaryDir>
#include <QtTest>

#include "midigenesis/qt/sandbox.h"

using namespace mg;
using namespace mg::qt;

class TestSandbox : public QObject {
    Q_OBJECT
    QString exe() const { return QString(MG_ADVERSARIAL_WORKER); }
private slots:
    void initTestCase() {
        QString why;
        QVERIFY2(sandboxAvailable(&why), why.toUtf8().constData());
    }
    void benignRuns() {
        auto r = runSandboxed(exe(), {QStringLiteral(MG_ADVERSARIAL_WORKER_PROGRAM), "ok"}, {});
        QVERIFY2(r.ok(), r.ok() ? "" : r.error().message.c_str());
        QCOMPARE(r.value().exitCode, 0);
        QVERIFY(r.value().output.contains("HELLO"));
    }
    void networkAndLoopbackDenied() {
        QTcpServer srv;
        QVERIFY(srv.listen(QHostAddress::LocalHost, 0));
        auto r = runSandboxed(exe(), {QStringLiteral(MG_ADVERSARIAL_WORKER_PROGRAM), "net", QString::number(srv.serverPort())}, {});
        QVERIFY(r.ok());
        QVERIFY2(r.value().output.contains("NET_DENIED"), r.value().output.constData());
    }
    void userFilesDenied() {
        QString home = QStandardPaths::writableLocation(QStandardPaths::TempLocation);
        QString target = QDir(home).filePath("midigenesis_sandbox_escape_test.txt");
        QFile::remove(target);
        auto w = runSandboxed(exe(), {QStringLiteral(MG_ADVERSARIAL_WORKER_PROGRAM), "write", QDir::toNativeSeparators(target)}, {});
        QVERIFY(w.ok());
        QVERIFY2(w.value().output.contains("WRITE_DENIED"), w.value().output.constData());
        QVERIFY(!QFile::exists(target));
        QTemporaryDir dir;
        QString secret = dir.filePath("secret.txt");
        {
            QFile f(secret);
            QVERIFY(f.open(QIODevice::WriteOnly));
            f.write("private");
        }
        auto rd = runSandboxed(exe(), {QStringLiteral(MG_ADVERSARIAL_WORKER_PROGRAM), "read", QDir::toNativeSeparators(secret)}, {});
        QVERIFY(rd.ok());
        QVERIFY2(rd.value().output.contains("READ_DENIED"), rd.value().output.constData());
    }
    void resourceLimitsEnforced() {
        SandboxLimits lim;
        lim.memoryBytes = 128LL << 20;
        lim.cpuTimeMs = 1500;
        lim.wallTimeMs = 6000;
        auto m = runSandboxed(exe(), {QStringLiteral(MG_ADVERSARIAL_WORKER_PROGRAM), "mem"}, {}, lim);
        QVERIFY(m.ok());
        QVERIFY(!m.value().output.contains("MEM_OK"));
        QVERIFY(m.value().exitCode != 0);
        QElapsedTimer t;
        t.start();
        auto c = runSandboxed(exe(), {QStringLiteral(MG_ADVERSARIAL_WORKER_PROGRAM), "cpu"}, {}, lim);
        QVERIFY(c.ok());
        QVERIFY2(c.value().killed, QString("exit=%1 reason=%2").arg(c.value().exitCode).arg(c.value().reason).toUtf8().constData());
        QVERIFY(c.value().reason == "cpu-time" || c.value().reason == "wall-time");
        QVERIFY(t.elapsed() < 10000);
        auto s = runSandboxed(exe(), {QStringLiteral(MG_ADVERSARIAL_WORKER_PROGRAM), "spawn"}, {}, lim);
        QVERIFY(s.ok());
        QVERIFY2(s.value().output.contains("SPAWN_DENIED"), s.value().output.constData());
    }
    void missingExecutableRefused() { QVERIFY(!runSandboxed("Z:/nope/worker.exe", {}, {}).ok()); }
};

MG_QTEST_GUILESS_MAIN(test_sandbox, TestSandbox)
#include "test_sandbox.moc"
