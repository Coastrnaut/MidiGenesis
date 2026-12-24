// MG-1830 (CAP-0326 AC-1): `midigenesis_ws import` refuses an MGL plan with no sections (exit 5, ws.import.plan, the
// compile note mgl.compile.no_sections named) before the target is touched: an absent target stays absent, an existing
// empty folder stays empty, a journal beside it is not read; a plan with sections imports as before.
#include "mg_test_main.h"
#include <QDir>
#include <QFile>
#include <QTemporaryDir>
#include <QtTest>
#include <sstream>

#include "ws_cli.h"

namespace {
struct Out {
    int code = -1;
    std::string out, err;
};

Out runCli(std::vector<std::string> args) {
    std::ostringstream o, e;
    std::istringstream in;
    Out r;
    r.code = mg::wscli::run(args, o, e, in);
    r.out = o.str();
    r.err = e.str();
    return r;
}

std::string u8(const QString& s) { return s.toUtf8().toStdString(); }

bool writeText(const QString& path, const QByteArray& text) {
    QFile f(path);
    return f.open(QIODevice::WriteOnly) && f.write(text) == text.size();
}
}  // namespace

class TestWsCliHeaderOnly : public QObject {
    Q_OBJECT
private slots:
    void refuseHeaderOnlyPlan() {
        QTemporaryDir tmp;
        QFile full(QStringLiteral(MG_SOURCE_DIR "/examples/morning_canon.mgl"));
        QVERIFY(full.open(QIODevice::ReadOnly));
        const QByteArray plan = full.readAll();
        // The header lines of that example, so only the sections (and what needs them) differ.
        const QByteArray header = "MGL 1\nCOMPOSITION \"Morning canon\"\nKEY G_MAJOR\nTEMPO 92\n";
        QVERIFY(plan.startsWith(header));
        const QString h = tmp.filePath(QStringLiteral("h.mgl")), s = tmp.filePath(QStringLiteral("s.mgl"));
        QVERIFY(writeText(h, header));
        QVERIFY(writeText(s, plan));
        const std::string message = "the plan has no sections and was not imported (mgl.compile.no_sections): add at least one SECTION line";

        const QString a = tmp.filePath(QStringLiteral("A"));
        const Out r = runCli({"import", u8(h), "--into", u8(a)});
        QVERIFY2(r.code == 5, r.err.c_str());
        QVERIFY2(r.err.find("ws.import.plan") != std::string::npos && r.err.find(message) != std::string::npos, r.err.c_str());
        QVERIFY(!QFileInfo::exists(a));

        const QString b = tmp.filePath(QStringLiteral("B"));
        QVERIFY(QDir().mkpath(b));
        const Out rb = runCli({"import", u8(h), "--into", u8(b)});
        QCOMPARE(rb.code, 5);
        QVERIFY(QFileInfo::exists(b) && QDir(b).isEmpty(QDir::AllEntries | QDir::NoDotAndDotDot | QDir::Hidden | QDir::System));

        // With a journal beside it: the plan is refused first; the journal is never read (a missing journal would be refused
        // with its own code).
        const Out rj = runCli({"import", u8(h), "--into", u8(tmp.filePath(QStringLiteral("C"))), "--journal",
                               u8(tmp.filePath(QStringLiteral("missing.mgj")))});
        QCOMPARE(rj.code, 5);
        QVERIFY2(rj.err.find(message) != std::string::npos, rj.err.c_str());
        QVERIFY(!QFileInfo::exists(tmp.filePath(QStringLiteral("C"))));

        // FR-004: a plan with sections imports as before.
        const QString d = tmp.filePath(QStringLiteral("D"));
        const Out ok = runCli({"import", u8(s), "--into", u8(d)});
        QVERIFY2(ok.code == 0, ok.err.c_str());
        QVERIFY(ok.out.find("imported mgl s.mgl as version #") != std::string::npos);
        QVERIFY(QFileInfo::exists(d));
    }
};

MG_QTEST_GUILESS_MAIN(test_ws_cli_header_only, TestWsCliHeaderOnly)
#include "test_ws_cli_header_only.moc"
