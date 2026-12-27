// MG-1337 part 1 (T030): `real_validation ... --spend-records FILE`, driven in process with MOCKS ONLY: the aisong command
// with the tool's scripted mock adapter, a fake key file and temporary folders. Nothing is sent to any provider and every
// record is a mock record (0 micro-USD). A path outside --out and an existing file are refused before any send; the opening
// line comes first; a mock run writes one record per request and FILE.summary.json; a run without the option writes none.
#include "mg_test_main.h"
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QTemporaryDir>
#include <QtTest>

#include <filesystem>

#include "../tools/real_validation.h"
#include "midigenesis/ai/spend_record.h"
#include "midigenesis/core/json.h"

using namespace mg;

namespace {
QString fakeKey() { return QStringLiteral("sk-ant-fake-mg1337-") + QString(32, QChar('7')); }
QString account() { return QStringLiteral("acct-mg1337") + QChar('@') + QStringLiteral("fixture.invalid"); }

int countEvents(const QString& path, const std::string& event) {
    QFile f(path);
    if (!f.open(QIODevice::ReadOnly | QIODevice::Text)) return 0;
    int n = 0;
    for (const auto& line : QString::fromUtf8(f.readAll()).split('\n', Qt::SkipEmptyParts)) {
        auto j = Json::parse(line.toStdString());
        if (j.ok() && j.value()["event"].asString() == event) ++n;
    }
    return n;
}
QByteArray readAll(const QString& path) {
    QFile f(path);
    return f.open(QIODevice::ReadOnly) ? f.readAll() : QByteArray();
}
std::filesystem::path fsPath(const QString& p) { return std::filesystem::path(p.toStdWString()); }
}  // namespace

class TestRealValidationSpendRecords : public QObject {
    Q_OBJECT
private slots:
    void initTestCase();
    void pathOutsideOutIsRefusedBeforeSending();
    void existingFileIsRefusedBeforeSending();
    void mockRunWritesOneRecordPerRequest();
    void runWithoutOptionWritesNoRecord();
    void twoLanesWriteOneReadableFile();

private:
    QTemporaryDir dir_;
    QString keyFile_;
    int run(const QStringList& args) { return mgrv::run(QStringList{QStringLiteral("real_validation")} + args); }
    QString path(const QString& name) const { return dir_.filePath(name); }
    QStringList aisong(const QString& name) const {
        return {"aisong", "--out", path(name), "--work", path(name + "-work"), "--provider", "claude", "--key-file", keyFile_, "--spend-file",
                path(name + "-spend.jsonl"), "--mock", "yes", "--mock-script", "ok", "--plan-max-tokens", "16000", "--max-tokens", "4096"};
    }
};

void TestRealValidationSpendRecords::initTestCase() {
    QVERIFY(dir_.isValid());
    keyFile_ = path("keys.txt");
    QFile f(keyFile_);
    QVERIFY(f.open(QIODevice::WriteOnly));
    f.write((account() + "\n" + fakeKey() + "\n").toUtf8());
}

void TestRealValidationSpendRecords::pathOutsideOutIsRefusedBeforeSending() {
    const QString outside = path("outside-cost.jsonl");
    QCOMPARE(run(aisong("outside") + QStringList{"--spend-records", outside}), 2);
    QVERIFY(!QFileInfo::exists(outside));
    QVERIFY(!QFileInfo::exists(QDir(path("outside")).filePath("wire.jsonl")));  // nothing was sent
}

void TestRealValidationSpendRecords::existingFileIsRefusedBeforeSending() {
    QVERIFY(QDir().mkpath(path("existing")));
    const QString file = QDir(path("existing")).filePath("cost.jsonl");
    {
        QFile f(file);
        QVERIFY(f.open(QIODevice::WriteOnly));
        f.write("earlier run\n");
    }
    QCOMPARE(run(aisong("existing") + QStringList{"--spend-records", file}), 2);
    QCOMPARE(readAll(file), QByteArray("earlier run\n"));  // never added to
    QVERIFY(!QFileInfo::exists(QDir(path("existing")).filePath("wire.jsonl")));
}

void TestRealValidationSpendRecords::mockRunWritesOneRecordPerRequest() {
    const QString out = path("with");
    const QString file = QDir(out).filePath("cost.jsonl");
    QCOMPARE(run(aisong("with") + QStringList{"--spend-records", file}), 0);
    // The opening line comes first.
    const QByteArray bytes = readAll(file);
    const QByteArray first = bytes.left(bytes.indexOf('\n'));
    auto opening = Json::parse(first.toStdString());
    QVERIFY(opening.ok());
    QCOMPARE(QString::fromStdString(opening.value()["kind"].asString()), QString("opening"));
    QCOMPARE(QString::fromStdString(opening.value()["schema"].asString()), QString(ai::kSpendRecordSchema));
    // One record per request: every sent record has its dispatch line on the wire, and every dispatch its record.
    auto set = ai::readSpendRecords(fsPath(file));
    QVERIFY2(set.ok(), set.ok() ? "" : set.error().message.c_str());
    int sent = 0;
    for (const auto& r : set.value().records) {
        QVERIFY(r.mock);
        QVERIFY(r.bookedMicros == std::int64_t{0});
        QVERIFY(!r.task.empty() && r.task.find('/') != std::string::npos);
        if (r.outcome != ai::SpendOutcome::RefusedUnsent) ++sent;
    }
    const int dispatches = countEvents(QDir(out).filePath("wire.jsonl"), "dispatch");
    QVERIFY(dispatches > 0);
    QCOMPARE(sent, dispatches);
    // FILE.summary.json at the end of the run.
    auto summary = Json::parse(readAll(file + ".summary.json").toStdString());
    QVERIFY(summary.ok());
    QCOMPARE(QString::fromStdString(summary.value()["schema"].asString()), QString(ai::kSpendSummarySchema));
    QVERIFY(summary.value()["tasks"]["attempted_tasks"].asInt() >= 1);
    // No prompt, answer or key text in the records.
    QVERIFY(!bytes.contains(fakeKey().toUtf8()));
    QVERIFY(!bytes.contains(account().toUtf8()));
}

void TestRealValidationSpendRecords::runWithoutOptionWritesNoRecord() {
    const QString out = path("without");
    QCOMPARE(run(aisong("without")), 0);
    QVERIFY(QFileInfo::exists(QDir(out).filePath("wire.jsonl")));
    QVERIFY(!QFileInfo::exists(QDir(out).filePath("cost.jsonl")));
    QVERIFY(QDir(out).entryList({"*.summary.json"}, QDir::Files).isEmpty());
}

void TestRealValidationSpendRecords::twoLanesWriteOneReadableFile() {
    // production builds one chain per lane; both write to the same file and the product's reader accepts it.
    const QString out = path("lanes"), file = QDir(out).filePath("cost.jsonl");
    const int rc = run({"production", "--out", out, "--work", path("lanes-work"), "--key-file", keyFile_, "--spend-file", path("lanes-spend.jsonl"), "--mock",
                        "yes", "--spend-records", file});
    QVERIFY2(rc == 0 || rc == 3, qPrintable(QString::number(rc)));
    const int claude = countEvents(QDir(out).filePath("wire-claude.jsonl"), "dispatch"), local = countEvents(QDir(out).filePath("wire-qwen.jsonl"), "dispatch");
    QVERIFY2(claude > 0 && local > 0, qPrintable(QStringLiteral("claude %1, local %2").arg(claude).arg(local)));
    auto set = ai::readSpendRecords(fsPath(file));
    QVERIFY2(set.ok(), set.ok() ? "" : set.error().message.c_str());
    int sent = 0;
    for (const auto& r : set.value().records)
        if (r.outcome != ai::SpendOutcome::RefusedUnsent) ++sent;
    QCOMPARE(sent, claude + local);
    // The opening line names the prices of the paid lane, not those of the local model (which cost nothing).
    int paid = 0;
    for (const auto& r : set.value().records) {
        if (r.model.rfind("claude", 0) != 0) continue;
        ++paid;
        QCOMPARE(QString::fromStdString(set.value().opening.tariffSha256), QString::fromStdString(r.tariffSha256));
    }
    QVERIFY(paid > 0 && !set.value().opening.tariffSha256.empty());
}

MG_QTEST_GUILESS_MAIN(test_real_validation_spend_records, TestRealValidationSpendRecords)
#include "test_real_validation_spend_records.moc"
