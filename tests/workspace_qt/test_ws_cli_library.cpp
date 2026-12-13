// MG-1635 backlog.cap_0228.ac07_library_rebuild_keeps_corrupt_copy: `midigenesis_ws library rebuild` keeps the bytes of a
// damaged library file in a new file beside it before it writes the new library.
#include "mg_test_main.h"
#include <QDir>
#include <QTemporaryDir>
#include <QtTest>

#include "midigenesis/workspace/library_index.h"
#include "ws_cli_support.h"

using namespace wstest;

class TestWsCliLibrary : public QObject {
    Q_OBJECT
    QTemporaryDir tmp_;
    QString index_, rootA_, rootB_;

    QStringList copies() const { return QDir(tmp_.path()).entryList({"songs.library.json.damaged-*"}, QDir::Files); }
    Out rebuild() const { return runCli({"library", "rebuild", "--index", u8(index_), "--root", u8(rootA_), "--root", u8(rootB_), "--json"}); }

private slots:
    void initTestCase() {
        QVERIFY(tmp_.isValid());
        index_ = tmp_.filePath("songs.library.json");
        rootA_ = tmp_.filePath("a");
        rootB_ = tmp_.filePath("b");
        QVERIFY(QDir().mkpath(rootA_) && QDir().mkpath(rootB_));
        QCOMPARE(runCli({"create", u8(QDir(rootA_).filePath("one.mgworkspace")), "--title", "One"}).code, 0);
        QCOMPARE(runCli({"create", u8(QDir(rootB_).filePath("two.mgworkspace")), "--title", "Two"}).code, 0);
    }

    void aLibraryInOrderIsNotCopied() {
        Out r = rebuild();  // no library file yet
        QCOMPARE(r.code, 0);
        QCOMPARE(r.json()["keptCopy"].asString(), std::string());
        r = rebuild();  // a library in order
        QCOMPARE(r.code, 0);
        QCOMPARE(r.json()["keptCopy"].asString(), std::string());
        QVERIFY(copies().isEmpty());
    }

    void damagedLibraryIsReportedAndKept() {
        static const char bytes[] = "{\"schema\":\"mg.workspace.library/1\",\"entries\":[\r\n\0\x1a";
        const QByteArray damaged(bytes, static_cast<int>(sizeof(bytes)) - 1);
        QVERIFY(writeBytes(index_, damaged));
        const Out list = runCli({"library", "list", "--index", u8(index_)});
        QCOMPARE(list.code, mg::wscli::kExitIo);
        QVERIFY(list.err.find("ws.library.corrupt") != std::string::npos);
        QCOMPARE(bytesOf(index_), damaged);

        // The other commands that read the library report the damage too and change nothing.
        const std::string someId = "00000000-0000-4000-8000-000000000001";
        for (const char* verb : {"resolve", "forget"}) {
            const Out other = runCli({"library", verb, someId, "--index", u8(index_)});
            QVERIFY2(other.code == mg::wscli::kExitIo && other.err.find("ws.library.corrupt") != std::string::npos, other.err.c_str());
        }
        QCOMPARE(runCli({"library", "opened", u8(QDir(rootA_).filePath("one.mgworkspace")), "--index", u8(index_)}).code, mg::wscli::kExitIo);
        QCOMPARE(bytesOf(index_), damaged);

        // None of the folders exists: refused, and nothing is copied.
        QCOMPARE(runCli({"library", "rebuild", "--index", u8(index_), "--root", u8(tmp_.filePath("gone"))}).code, mg::wscli::kExitIo);
        QVERIFY(copies().isEmpty());
        QCOMPARE(bytesOf(index_), damaged);

        const Out r = rebuild();
        QVERIFY2(r.code == 0, r.out.c_str());
        QCOMPARE(copies().size(), 1);
        const QString kept = QString::fromStdString(r.json()["keptCopy"].asString());
        QCOMPARE(QFileInfo(kept).fileName(), copies().first());
        QCOMPARE(bytesOf(kept), damaged);
        QCOMPARE(runCli({"library", "list", "--index", u8(index_), "--json"}).json()["entries"].size(), std::size_t(2));

        // The text output names the copy as well; a second copy never replaces the first.
        const QByteArray again("not a library");
        QVERIFY(writeBytes(index_, again));
        const Out text = runCli({"library", "rebuild", "--index", u8(index_), "--root", u8(rootA_)});
        QCOMPARE(text.code, 0);
        QVERIFY2(text.out.find("the damaged library file was kept as ") != std::string::npos, text.out.c_str());
        QCOMPARE(copies().size(), 2);
        QCOMPARE(bytesOf(kept), damaged);
    }

    void twoCopiesInOneSecondAndAFailedCopy() {
        const QByteArray damaged("damaged");
        const QString file = tmp_.filePath("other.json");
        QVERIFY(writeBytes(file, damaged));
        const mg::ws::UtcTime now{1765602384000};
        const auto first = mg::ws::keepDamagedLibrary(u8(file), now), second = mg::ws::keepDamagedLibrary(u8(file), now);
        QVERIFY(first.ok() && second.ok());
        QCOMPARE(second.value(), first.value() + "-2");
        QCOMPARE(bytesOf(QString::fromStdString(first.value())), damaged);
        QCOMPARE(bytesOf(QString::fromStdString(second.value())), damaged);

        // A folder in the place of the library file cannot be copied: refused, nothing is written.
        const QString folder = tmp_.filePath("folder.json");
        QVERIFY(QDir().mkpath(folder));
        const Out r = runCli({"library", "rebuild", "--index", u8(folder), "--root", u8(rootA_), "--json"});
        QCOMPARE(r.code, mg::wscli::kExitIo);
        QCOMPARE(r.json()["error"]["code"].asString(), std::string("ws.library.keep_failed"));
        QVERIFY(QFileInfo(folder).isDir());
        QVERIFY(QDir(tmp_.path()).entryList({"folder.json.damaged-*"}, QDir::AllEntries).isEmpty());
    }
};

MG_QTEST_GUILESS_MAIN(test_ws_cli_library, TestWsCliLibrary)
#include "test_ws_cli_library.moc"
