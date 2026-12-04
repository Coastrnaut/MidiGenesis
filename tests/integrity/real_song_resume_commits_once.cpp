// RP-173 integrity test for MG-642 FR-015: the selected song is committed to the run's durable song workspace exactly
// once, however often the real song production run is resumed. Drives the `production` command of the real_validation
// developer tool in process with MOCK adapters only (no Claude API, no LM Studio; the key file holds a fake key), then
// opens the run's song.sqlite and counts the production commits on main.
#include "mg_test_main.h"
#include <QDir>
#include <QFile>
#include <QTemporaryDir>
#include <QtTest>

#include "../tools/real_validation.h"
#include "midigenesis/core/json.h"
#include "midigenesis/workspace/service.h"
#include "midigenesis/workspace_qt/sqlite_store.h"

using namespace mg;

namespace {
constexpr const char* kCommitPrefix = "MG-642 production:";

QString fakeKey() { return QStringLiteral("sk-ant-fake-rp173-") + QString(32, QChar('2')); }
QString account() { return QStringLiteral("acct-rp173") + QChar('@') + QStringLiteral("fixture.invalid"); }

Json readJson(const QString& path) {
    QFile f(path);
    if (!f.open(QIODevice::ReadOnly)) return Json();
    auto j = Json::parse(f.readAll().toStdString());
    return j.ok() ? j.value() : Json();
}
bool writeText(const QString& path, const QByteArray& text) {
    QFile f(path);
    if (!f.open(QIODevice::WriteOnly | QIODevice::Truncate)) return false;
    return f.write(text) == text.size();
}
bool writeSpend(const QString& path, double usd) {
    const QByteArray v = QByteArray::number(usd, 'f', 6);
    return writeText(path, "{\"event\":\"dispatch\",\"id\":\"earlier#1\",\"worst_usd\":" + v + "}\n{\"event\":\"result\",\"id\":\"earlier#1\",\"charged_usd\":" + v + "}\n");
}

struct Commits {
    bool ok = false;
    QString error;
    int production = 0;        // revisions on main whose reason is a production commit of the selected song
    std::string headRevision;  // current head of main
    std::string lastProductionRevision;
};

// Counts the production commits on main in the run's durable song workspace.
Commits countCommits(const QString& workDir) {
    Commits c;
    auto opened = ws::SqliteWorkspaceStore::open(QDir(workDir).filePath("song.sqlite").toStdString());
    if (!opened.ok()) {
        c.error = QString::fromStdString("open store: " + opened.error().code);
        return c;
    }
    auto store = std::move(opened).take();
    ws::IdGenerator ids;
    auto svcR = ws::WorkspaceService::open(*store, ids);
    if (!svcR.ok()) {
        c.error = QString::fromStdString("open service: " + svcR.error().code);
        return c;
    }
    ws::WorkspaceService svc = std::move(svcR).take();
    auto hist = svc.history("main", ws::kMaxHistoryLimit);
    if (!hist.ok()) {
        c.error = QString::fromStdString("history: " + hist.error().code);
        return c;
    }
    const std::vector<ws::RevisionSummary>& revisions = hist.value();
    if (revisions.size() >= ws::kMaxHistoryLimit) {  // the count would be incomplete
        c.error = QStringLiteral("history longer than the readable limit");
        return c;
    }
    for (const auto& r : revisions) {
        if (r.record.reason.rfind(kCommitPrefix, 0) == 0) {
            ++c.production;
            if (c.lastProductionRevision.empty()) c.lastProductionRevision = r.record.id.str();
        }
    }
    auto head = svc.snapshot("main");
    if (!head.ok()) {
        c.error = QString::fromStdString("snapshot: " + head.error().code);
        return c;
    }
    c.headRevision = head.value().revision.id.str();
    c.ok = true;
    return c;
}
}  // namespace

class TestRealSongResumeCommitsOnce : public QObject {
    Q_OBJECT
private slots:
    void initTestCase();
    void resumesAfterCompletedCommitDoNotCommitAgain();
    void interruptedRunResumedTwiceCommitsOnce();

private:
    QTemporaryDir dir_;
    QString keyFile_;
    QString path(const QString& name) const { return dir_.filePath(name); }
    int run(const QStringList& args) { return mgrv::run(QStringList{QStringLiteral("real_validation"), QStringLiteral("production")} + args); }
    QStringList mockArgs(const QString& name, const QString& spend) const {
        return {"--out", path(name + "-out"), "--work", path(name + "-work"), "--key-file", keyFile_, "--spend-file", spend, "--mock", "yes"};
    }
    void checkSingleCommit(const QString& name);
};

void TestRealSongResumeCommitsOnce::initTestCase() {
    QVERIFY(dir_.isValid());
    keyFile_ = path("keys.txt");
    QVERIFY(writeText(keyFile_, (account() + "\n" + fakeKey() + "\n").toUtf8()));
}

void TestRealSongResumeCommitsOnce::checkSingleCommit(const QString& name) {
    const Json s = readJson(QDir(path(name + "-out")).filePath("summary.json"));
    QCOMPARE(s["mock"].asBool(), true);
    QVERIFY(s["song"]["source"].asString() != "none");
    const std::string reported = s["song"]["committed_revision"].asString();
    QVERIFY(!reported.empty());
    const Commits c = countCommits(path(name + "-work"));
    QVERIFY2(c.ok, qPrintable(c.error));
    QCOMPARE(c.production, 1);
    QCOMPARE(QString::fromStdString(c.lastProductionRevision), QString::fromStdString(reported));
    QCOMPARE(QString::fromStdString(c.headRevision), QString::fromStdString(reported));
}

// A completed run, then the same command twice more over the same work directory: still one commit.
void TestRealSongResumeCommitsOnce::resumesAfterCompletedCommitDoNotCommitAgain() {
    const QString spend = path("spend-done.jsonl");
    QVERIFY(writeSpend(spend, 63.453581));
    const QStringList a = mockArgs("done", spend);
    QCOMPARE(run(a), 0);
    checkSingleCommit("done");
    if (QTest::currentTestFailed()) return;
    const std::string first = readJson(QDir(path("done-out")).filePath("summary.json"))["song"]["committed_revision"].asString();
    for (int i = 0; i < 2; ++i) {
        QCOMPARE(run(a), 0);
        const Json s = readJson(QDir(path("done-out")).filePath("summary.json"));
        QCOMPARE(s["mock_adapter_calls"].asInt(), std::int64_t(0));
        QCOMPARE(QString::fromStdString(s["song"]["committed_revision"].asString()), QString::fromStdString(first));
        checkSingleCommit("done");
        if (QTest::currentTestFailed()) return;
    }
    // A resume whose in-memory export is gone (the song is reloaded from the exported project file) still commits once.
    QFile::remove(QDir(path("done-out")).filePath("summary.json"));
    QCOMPARE(run(a), 0);
    checkSingleCommit("done");
    if (QTest::currentTestFailed()) return;
}

// Interrupted after a stored result, resumed to completion, then resumed again: one commit.
void TestRealSongResumeCommitsOnce::interruptedRunResumedTwiceCommitsOnce() {
    const QString spend = path("spend-int.jsonl");
    QVERIFY(writeSpend(spend, 63.453581));
    const QStringList a = mockArgs("int", spend);
    QCOMPARE(run(a + QStringList{"--stop-at", "after_result:b1/S5b/1"}), 3);
    QCOMPARE(QString::fromStdString(readJson(QDir(path("int-out")).filePath("summary.json"))["campaign"]["stop"].asString()), QString("interrupted"));
    const Commits before = countCommits(path("int-work"));
    QVERIFY2(before.ok, qPrintable(before.error));
    QCOMPARE(before.production, 0);  // an interrupted run commits nothing yet
    QCOMPARE(run(a), 0);
    checkSingleCommit("int");
    if (QTest::currentTestFailed()) return;
    QCOMPARE(run(a), 0);
    checkSingleCommit("int");
    if (QTest::currentTestFailed()) return;
}

MG_QTEST_GUILESS_MAIN(real_song_resume_commits_once, TestRealSongResumeCommitsOnce)
#include "real_song_resume_commits_once.moc"
