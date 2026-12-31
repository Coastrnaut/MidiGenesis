// MG-1354 (T011): each bench row of the real_validation developer tool records `replayed_requests`, the saved answers
// the checkpoint served while the cell ran. Driven in process with the MOCK adapter only (--mock yes): no provider,
// no network, no key; every path is under a temporary folder. First run: every row 0. The same command again with the
// same checkpoint, after cells.jsonl is removed: every model row equals its requests, because every answer is saved.
#include "mg_test_main.h"
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QTemporaryDir>
#include <QtTest>

#include "../tools/real_validation.h"
#include "midigenesis/ai/key_ring.h"
#include "midigenesis/core/fs.h"
#include "midigenesis/core/json.h"
#include "midigenesis/orchestration/reply_records.h"  // MG-4907

using namespace mg;

namespace {
const QString kMockNowUtc = QStringLiteral("2026-12-12T12:00:00.000Z");
std::vector<Json> readRows(const QString& path) {
    std::vector<Json> rows;
    QFile f(path);
    if (!f.open(QIODevice::ReadOnly)) return rows;
    while (!f.atEnd()) {
        const QByteArray line = f.readLine().trimmed();
        if (line.isEmpty()) continue;
        auto j = Json::parse(line.toStdString());
        if (j.ok()) rows.push_back(j.value());
    }
    return rows;
}
}  // namespace

class TestRealValidationBenchReplay : public QObject {
    Q_OBJECT
private slots:
    void replayedRequestsCounted();

private:
    QTemporaryDir dir_;
    QString path(const QString& n) const { return dir_.filePath(n); }
    int run(const QStringList& args) { return mgrv::run(QStringList{"real_validation"} + args); }
    QString ringLedger() {
        QDir().mkpath(path("ring"));
        ai::KeyRingLedger l;
        if (!ai::addKey(l, "k1", 200'000'000).ok() || !ai::addKey(l, "k2").ok()) return {};
        for (auto& k : l.keys) k.terms = ai::KeyTerms{"2026-11-01", "test fixture terms", "2026-12-01T00:00:00.000Z"};
        const QString file = QDir(path("ring")).filePath("keyring-ledger.json");
        return ai::saveKeyRingLedger(file.toStdString(), l).ok() ? file : QString();
    }
    QString repo() {
        const QString file = path("repo/docs/lab/engineering/protocol/prompts/tuning.json");
        QDir().mkpath(QFileInfo(file).absolutePath());
        QFile f(file);
        if (!f.open(QIODevice::WriteOnly)) return {};
        f.write(R"({"schema":"midigenesis.prompts","set":"tuning","note":"test fixture","prompts":[
 {"id":"P001","text":"A slow piano reverie in D minor that fades out","hints":{"genre":"ambient","tempo":66}}]})");
        return path("repo");
    }
};

void TestRealValidationBenchReplay::replayedRequestsCounted() {
    QVERIFY(dir_.isValid());
    const QString ledger = ringLedger(), r = repo();
    QVERIFY(!ledger.isEmpty() && !r.isEmpty());
    const QString out = path("bench"), cp = path("cp.jsonl");
    const QStringList args{"bench", "--out", out, "--provider", "claude", "--arms", "claude-direct-mgl", "--seeds", "7", "--prompts", "1",
                           "--repo", r, "--share", "research", "--key-ring-ledger", ledger, "--mock", "yes", "--a4", "no",
                           "--songs-root", path("songs"), "--checkpoint", cp, "--now-utc", kMockNowUtc};
    QCOMPARE(run(args), 0);
    const QString cells = QDir(out).filePath("cells.jsonl");
    auto first = readRows(cells);
    QVERIFY(!first.empty());
    for (const auto& row : first) {
        QVERIFY2(row.contains("replayed_requests"), row.dump().c_str());
        QCOMPARE(row["replayed_requests"].asInt(), std::int64_t(0));
        QVERIFY(row["requests"].asInt() > 0);
    }
    // MG-4907: the result file holds what `midigenesis replies` reads from the folder.
    QFile resultFile(QDir(out).filePath("result.json"));
    QVERIFY(resultFile.open(QIODevice::ReadOnly));
    const auto result = Json::parse(resultFile.readAll().toStdString());
    resultFile.close();
    const auto folder = orch::readRunReplies(pathFromUtf8(out.toStdString()));
    QVERIFY(result.ok() && folder.ok() && !folder.value().rows.empty());
    QCOMPARE(result.value()["reply_diagnosis"].dump(), orch::repliesJson({folder.value()}).dump());
    QVERIFY(QFile::remove(cells));
    const int again = run(args);
    QVERIFY2(again == 0, again == 2 ? "the second run was refused (exit 2): the checkpoint's settings did not match" : "the second run failed");
    auto second = readRows(cells);
    QCOMPARE(second.size(), first.size());
    for (const auto& row : second)
        QVERIFY2(row["replayed_requests"].asInt() == row["requests"].asInt(), row.dump().c_str());
}

MG_QTEST_GUILESS_MAIN(test_real_validation_bench_replay, TestRealValidationBenchReplay)
#include "test_real_validation_bench_replay.moc"
