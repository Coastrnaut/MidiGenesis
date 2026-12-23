// MG-2519 (extends MG-462): a stopped production run is finished offline only by the person's explicit --finish-offline
// yes, and that run sends nothing. Driven in process with MOCKS ONLY (the scripted Claude and Qwen adapters of the
// real_validation tool's test seam); nothing here contacts a provider. The key file holds a fake key built at run time.
// Every result is labelled mock and none is a real model result.
#include "mg_test_main.h"
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QTemporaryDir>
#include <QtTest>

#include "../tools/real_validation.h"
#include "midigenesis/core/json.h"

using namespace mg;

namespace {
QString fakeKey() { return QStringLiteral("sk-ant-fake-mg2519-") + QString(32, QChar('2')); }
Json readJson(const QString& path) {
    QFile f(path);
    if (!f.open(QIODevice::ReadOnly)) return Json();
    auto j = Json::parse(f.readAll().toStdString());
    return j.ok() ? j.value() : Json();
}
int lineCount(const QString& path) {
    QFile f(path);
    if (!f.open(QIODevice::ReadOnly | QIODevice::Text)) return -1;
    return QString::fromUtf8(f.readAll()).split('\n', Qt::SkipEmptyParts).size();
}
void writeText(const QString& path, const QByteArray& text) {
    QFile f(path);
    QVERIFY(f.open(QIODevice::WriteOnly | QIODevice::Truncate));
    f.write(text);
}
}  // namespace

class TestMg2519FinishOffline : public QObject {
    Q_OBJECT
private slots:
    void initTestCase();
    void onlyYesIsAccepted();
    void stoppedRunIsOfferedThenFinishedOfflineByChoice();
    void choiceWithoutAcceptedPlanMakesNoSong();

private:
    QTemporaryDir dir_;
    QString keyFile_;
    int run(const QStringList& args) { return mgrv::run(QStringList{QStringLiteral("real_validation"), QStringLiteral("production")} + args); }
    QString path(const QString& name) const { return dir_.filePath(name); }
    QStringList mockArgs(const QString& name, const QString& spend) {
        const QByteArray v = QByteArray::number(63.453581, 'f', 6);
        writeText(spend, "{\"event\":\"dispatch\",\"id\":\"earlier#1\",\"worst_usd\":" + v + "}\n{\"event\":\"result\",\"id\":\"earlier#1\",\"charged_usd\":" + v + "}\n");
        return {"--out", path(name + "-out"), "--work", path(name + "-work"), "--key-file", keyFile_, "--spend-file", spend, "--mock", "yes"};
    }
};

void TestMg2519FinishOffline::initTestCase() {
    QVERIFY(dir_.isValid());
    keyFile_ = path("keys.txt");
    writeText(keyFile_, (QStringLiteral("acct-mg2519") + QChar('@') + QStringLiteral("fixture.invalid\n") + fakeKey() + "\n").toUtf8());
}

void TestMg2519FinishOffline::onlyYesIsAccepted() {
    const QString spend = path("spend-usage.jsonl");
    QCOMPARE(run(mockArgs("usage", spend) + QStringList{"--finish-offline", "no"}), 2);
    QVERIFY(!QFileInfo::exists(QDir(path("usage-out")).filePath("summary.json")));
}

void TestMg2519FinishOffline::stoppedRunIsOfferedThenFinishedOfflineByChoice() {
    const QString spend = path("spend-choice.jsonl");
    const QStringList a = mockArgs("choice", spend);
    QCOMPARE(run(a + QStringList{"--stop-at", "before_send:b1/S5b/1"}), 3);
    const Json s1 = readJson(QDir(path("choice-out")).filePath("summary.json"));
    QCOMPARE(QString::fromStdString(s1["campaign"]["stop"].asString()), QString("interrupted"));
    QCOMPARE(QString::fromStdString(s1["song"]["source"].asString()), QString("none"));
    QCOMPARE(QString::fromStdString(s1["song"]["announcement"].asString()), QString("interrupted; run the same command again to resume"));
    QCOMPARE(QString::fromStdString(s1["song"]["offer"].asString()), QString("finish offline: run the same command again with --finish-offline yes"));
    const int spendLines = lineCount(spend);
    // The person's explicit choice: stops before any send, finishes offline from the accepted plan, announced.
    run(a + QStringList{"--finish-offline", "yes"});
    const Json s2 = readJson(QDir(path("choice-out")).filePath("summary.json"));
    QCOMPARE(s2["mock_adapter_calls"].asInt(), std::int64_t(0));
    QCOMPARE(lineCount(spend), spendLines);
    QCOMPARE(QString::fromStdString(s2["song"]["source"].asString()), QString("offline_finish"));
    QVERIFY(QString::fromStdString(s2["song"]["announcement"].asString()).startsWith("The run was stopped and you chose to finish offline;"));
    QVERIFY(s2["song"]["offer"].isNull());
    QVERIFY(QFileInfo(QDir(path("choice-out")).filePath("song/song.mid")).size() > 0);
    QVERIFY(!QString::fromStdString(s2.dump()).contains(fakeKey()));
}

void TestMg2519FinishOffline::choiceWithoutAcceptedPlanMakesNoSong() {
    const QString spend = path("spend-noplan.jsonl");
    const QStringList a = mockArgs("noplan", spend);
    QCOMPARE(run(a + QStringList{"--stop-at", "before_send:b1/S1/1"}), 3);
    const Json s1 = readJson(QDir(path("noplan-out")).filePath("summary.json"));
    QVERIFY(s1["song"]["offer"].isNull());  // nothing to finish: no accepted plan
    run(a + QStringList{"--finish-offline", "yes"});
    const Json s2 = readJson(QDir(path("noplan-out")).filePath("summary.json"));
    QCOMPARE(s2["mock_adapter_calls"].asInt(), std::int64_t(0));
    QCOMPARE(QString::fromStdString(s2["song"]["source"].asString()), QString("none"));
    QCOMPARE(QString::fromStdString(s2["song"]["announcement"].asString()),
             QString("The run was stopped and you chose to finish offline; no plan was accepted, so no song was made."));
}

MG_QTEST_GUILESS_MAIN(test_mg2519_finish_offline, TestMg2519FinishOffline)
#include "test_mg2519_finish_offline.moc"
