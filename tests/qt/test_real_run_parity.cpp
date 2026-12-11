// MG-1081 SC-004: the paid program split keeps the command outputs. Drives the command library mg_real_validation in
// process (the very code mg_real_run runs; this test never starts mg_real_run, so no test can reach the paid program)
// and compares the usage refusal and `spend-total` on a temporary, absent mock key-ring ledger with the outputs
// recorded from `mg_qt_tests real_validation` at the branch base (tests/fixtures/mg1081). No key is read, no provider is
// contacted, no real ledger is touched: `spend-total` always gets --key-ring-ledger inside a temporary folder.
#include "mg_test_main.h"
#include <QDir>
#include <QFile>
#include <QTemporaryDir>
#include <QtTest>

#include <cstdio>
#include <string>

#ifdef _WIN32
#include <io.h>
#define MG_DUP _dup
#define MG_DUP2 _dup2
#define MG_CLOSE _close
#define MG_FILENO _fileno
#else
#include <unistd.h>
#define MG_DUP dup
#define MG_DUP2 dup2
#define MG_CLOSE close
#define MG_FILENO fileno
#endif

#include "../tools/real_validation.h"

namespace {

QString readText(const QString& path) {
    QFile f(path);
    if (!f.open(QIODevice::ReadOnly)) return QStringLiteral("<unreadable %1>").arg(path);
    QString s = QString::fromUtf8(f.readAll());
    s.remove(QLatin1Char('\r'));
    return s;
}

// Runs mgrv::run with stdout and stderr sent to `capture` (both, in order, as the recorded fixture merged them), then
// appends "exit N" as the fixture recorder did.
QString runCaptured(const QStringList& args, const QString& capture) {
    std::fflush(stdout);
    std::fflush(stderr);
    const int savedOut = MG_DUP(MG_FILENO(stdout));
    const int savedErr = MG_DUP(MG_FILENO(stderr));
    std::FILE* f = std::fopen(capture.toLocal8Bit().constData(), "wb");
    if (f == nullptr || savedOut < 0 || savedErr < 0) return QStringLiteral("<capture failed>");
    MG_DUP2(MG_FILENO(f), MG_FILENO(stdout));
    MG_DUP2(MG_FILENO(f), MG_FILENO(stderr));
    const int rc = mgrv::run(args);
    std::fflush(stdout);
    std::fflush(stderr);
    MG_DUP2(savedOut, MG_FILENO(stdout));
    MG_DUP2(savedErr, MG_FILENO(stderr));
    MG_CLOSE(savedOut);
    MG_CLOSE(savedErr);
    std::fclose(f);
    return readText(capture) + QStringLiteral("exit %1\n").arg(rc);
}

}  // namespace

class TestRealRunParity : public QObject {
    Q_OBJECT
private slots:
    void usageMatchesBase();
    void spendTotalMatchesBaseOnMockLedger();

private:
    QTemporaryDir dir_;
};

void TestRealRunParity::usageMatchesBase() {
    QVERIFY(dir_.isValid());
    const QString got = runCaptured({QStringLiteral("mg_real_run")}, dir_.filePath(QStringLiteral("usage.txt")));
    QCOMPARE(got, readText(QStringLiteral(MG1081_FIXTURE_DIR "/usage.txt")));
}

void TestRealRunParity::spendTotalMatchesBaseOnMockLedger() {
    QVERIFY(dir_.isValid());
    const QString ledger = dir_.filePath(QStringLiteral("mock-ring/key-ring-ledger.jsonl"));  // absent on purpose
    QVERIFY(!QFile::exists(ledger));
    const QString got = runCaptured({QStringLiteral("mg_real_run"), QStringLiteral("spend-total"), QStringLiteral("--key-ring-ledger"), ledger},
                                    dir_.filePath(QStringLiteral("spend_total.txt")));
    QCOMPARE(got, readText(QStringLiteral(MG1081_FIXTURE_DIR "/spend_total.txt")));
    QVERIFY2(!QFile::exists(ledger), "spend-total is read only: it must not create the ledger");
}

MG_QTEST_GUILESS_MAIN(test_real_run_parity, TestRealRunParity)
#include "test_real_run_parity.moc"
