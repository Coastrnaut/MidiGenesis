// MG-642 real song production check: the `production` command of the real_validation developer tool, driven in process
// with MOCKS ONLY. The Claude and Qwen adapters are scripted MOCKS installed through the provider factory's test seam;
// nothing here contacts the Claude API or LM Studio. The key file holds a fake key. Every result of these runs is
// labelled mock and none is a real model result; the real run is the lead's step (docs/lab/engineering/rounds/round3/performance/measured-results.md).
#include "mg_test_main.h"
#include <QDir>
#include <cmath>
#include <QDirIterator>
#include <QFile>
#include <QTemporaryDir>
#include <QtTest>

#include "../support/counting_key_store.h"
#include "../tools/real_validation.h"
#include "midigenesis/ai/live_call_guard.h"
#include "midigenesis/core/json.h"

using namespace mg;

// SC-005: the owner's 2026-12-03 cap, checked at compile time.
static_assert(mgrv::kHardCapUsd == 91.711733, "hard cap must be 91.711733 USD (owner, 2026-12-03)");

namespace {
QString fakeKey() { return QStringLiteral("sk-ant-fake-mg642-") + QString(32, QChar('1')); }
QString account() { return QStringLiteral("acct-mg642") + QChar('@') + QStringLiteral("fixture.invalid"); }

Json readJson(const QString& path) {
    QFile f(path);
    if (!f.open(QIODevice::ReadOnly)) return Json();
    auto j = Json::parse(f.readAll().toStdString());
    return j.ok() ? j.value() : Json();
}
QStringList readLines(const QString& path) {
    QFile f(path);
    if (!f.open(QIODevice::ReadOnly | QIODevice::Text)) return {};
    return QString::fromUtf8(f.readAll()).split('\n', Qt::SkipEmptyParts);
}
void writeText(const QString& path, const QByteArray& text) {
    QFile f(path);
    QVERIFY(f.open(QIODevice::WriteOnly | QIODevice::Truncate));
    f.write(text);
}
// A spend ledger whose committed total is `usd` (one settled earlier request).
void writeSpend(const QString& path, double usd) {
    const QByteArray v = QByteArray::number(usd, 'f', 6);
    writeText(path, "{\"event\":\"dispatch\",\"id\":\"earlier#1\",\"worst_usd\":" + v + "}\n{\"event\":\"result\",\"id\":\"earlier#1\",\"charged_usd\":" + v + "}\n");
}
const Json* findStage(const Json& stages, const std::string& key) {
    for (const auto& s : stages.asArray())
        if (s["key"].asString() == key) return &s;
    return nullptr;
}
}  // namespace

class TestRealSongProduction : public QObject {
    Q_OBJECT
private slots:
    void initTestCase();
    void cleanupTestCase();
    void dryRunAcceptedWithoutWorkspaceOrProvider();
    void dryRunRefusedNearTheCap();
    void albumLeftOutWhenOnlyTheSongFits();
    void capIsClampedAndSeamsNeedMock();
    void fullMockRun();
    void resumeAfterStoredResultSendsNothingTwice();
    void heldRequestIsNeverResentAndCanBeAbandoned();
    void heldCritiqueFinishesTheSongOfflineAnnounced();
    void budgetStopSendsNothing();
    void evidenceHoldsNoPromptAndNoUncheckedReply();

private:
    QTemporaryDir dir_;
    std::shared_ptr<mgtest::CountingStore> keys_ = std::make_shared<mgtest::CountingStore>();
    QString keyFile_;
    int run(const QStringList& args) { return mgrv::run(QStringList{QStringLiteral("real_validation"), QStringLiteral("production")} + args); }
    QString path(const QString& name) const { return dir_.filePath(name); }
    QStringList mockArgs(const QString& name, const QString& spend) const {
        return {"--out", path(name + "-out"), "--work", path(name + "-work"), "--key-file", keyFile_, "--spend-file", spend, "--mock", "yes"};
    }
    int fullRunCalls_ = 0;
};

void TestRealSongProduction::initTestCase() {
    QVERIFY2(mg::ai::noLiveCalls(), "run this test through CTest: MG_NO_LIVE_CALLS=1 is not set");
    QVERIFY(dir_.isValid());
    mgrv::testing::setCredentialStore(keys_);
    mgrv::testing::setRealRunBarrier(true);  // no run of this program without stand-ins gets past the checks
    keyFile_ = path("keys.txt");
    writeText(keyFile_, (account() + "\n" + fakeKey() + "\n").toUtf8());
}

void TestRealSongProduction::cleanupTestCase() {
    QCOMPARE(mgrv::testing::realRunsStopped(), 0);  // none got that far
    QCOMPARE(keys_->reads, 0);                      // and nobody asked for a stored key
    mgrv::testing::setRealRunBarrier(false);
    mgrv::testing::setCredentialStore(nullptr);
}

void TestRealSongProduction::dryRunAcceptedWithoutWorkspaceOrProvider() {
    const QString spend = path("spend-dry.jsonl");
    writeSpend(spend, 63.453581);
    const QString out = path("dry-out"), work = path("dry-work");
    // No key file and no mock: a dry run never reads a key or builds a provider.
    QCOMPARE(run({"--dry-run", "yes", "--out", out, "--work", work, "--spend-file", spend}), 0);
    const Json p = readJson(QDir(out).filePath("preflight.json"));
    QCOMPARE(QString::fromStdString(p["verdict"].asString()), QString("accepted"));
    QCOMPARE(p["hard_cap_usd"].asDouble(), 91.711733);
    QVERIFY(std::abs(p["committed_usd"].asDouble() - 63.453581) < 1e-6);
    QVERIFY(std::abs(p["allowance_usd"].asDouble() - 3.0) < 1e-9);
    QVERIFY(std::abs(p["stop_line_usd"].asDouble() - 2.4) < 1e-9);
    QVERIFY(p["claude_worst_usd"].asDouble() > 0.0 && p["claude_worst_usd"].asDouble() <= 2.4);
    QCOMPARE(p["album"]["included"].asBool(), true);
    const Json& stages = p["stages"];
    QCOMPARE(stages.asArray().size(), std::size_t(13));
    for (const char* k : {"S0", "S1", "S1.5", "S2", "S3", "S4", "S5a", "S5b", "S6", "S7a", "S7b", "S8", "AB"}) QVERIFY2(findStage(stages, k), k);
    QCOMPARE(QString::fromStdString((*findStage(stages, "S1"))["lane"].asString()), QString("claude"));
    QCOMPARE(QString::fromStdString((*findStage(stages, "S2"))["lane"].asString()), QString("qwen"));
    QCOMPARE((*findStage(stages, "S2"))["worst_usd"].asDouble(), 0.0);
    QVERIFY((*findStage(stages, "S1"))["worst_usd"].asDouble() > (*findStage(stages, "S1"))["worst_usd_per_turn"].asDouble());  // repair turn
    QVERIFY(!QFileInfo::exists(QDir(work).filePath("song.sqlite")));
    QCOMPARE(readLines(spend).size(), 2);  // nothing added to the ledger
}

void TestRealSongProduction::dryRunRefusedNearTheCap() {
    const QString spend = path("spend-near.jsonl");
    writeSpend(spend, 91.70);
    const QString out = path("near-out");
    QCOMPARE(run({"--dry-run", "yes", "--out", out, "--work", path("near-work"), "--spend-file", spend}), 3);
    const Json p = readJson(QDir(out).filePath("preflight.json"));
    QCOMPARE(QString::fromStdString(p["verdict"].asString()), QString("refused"));
    QVERIFY(!p["reasons"].asArray().empty());
    // A real (mock) run refuses the same way before creating anything.
    QCOMPARE(run(mockArgs("near-run", spend)), 3);
    QVERIFY(!QFileInfo::exists(QDir(path("near-run-work")).filePath("song.sqlite")));
    QCOMPARE(readLines(spend).size(), 2);
}

void TestRealSongProduction::albumLeftOutWhenOnlyTheSongFits() {
    const QString spend = path("spend-album.jsonl");
    writeSpend(spend, 10.0);
    QCOMPARE(run({"--dry-run", "yes", "--out", path("album-a"), "--work", path("album-w"), "--spend-file", spend}), 0);
    const Json p = readJson(QDir(path("album-a")).filePath("preflight.json"));
    const double song = p["claude_song_worst_usd"].asDouble(), album = p["album"]["worst_usd"].asDouble();
    QVERIFY(song > 0.0 && album > 0.0);
    const double budget = (song + album / 2.0) / 0.8;
    QCOMPARE(run({"--dry-run", "yes", "--out", path("album-b"), "--work", path("album-w"), "--spend-file", spend, "--budget", QString::number(budget, 'f', 6)}), 0);
    const Json q = readJson(QDir(path("album-b")).filePath("preflight.json"));
    QCOMPARE(q["album"]["included"].asBool(), false);
    QVERIFY(!q["album"]["reason"].asString().empty());
    QCOMPARE(q["stages"].asArray().size(), std::size_t(12));
    // Too small even for the song: refused.
    QCOMPARE(run({"--dry-run", "yes", "--out", path("album-c"), "--work", path("album-w"), "--spend-file", spend, "--budget", QString::number(song / 2.0, 'f', 6)}), 3);
}

void TestRealSongProduction::capIsClampedAndSeamsNeedMock() {
    const QString spend = path("spend-clamp.jsonl");
    writeSpend(spend, 1.0);
    QCOMPARE(run({"--dry-run", "yes", "--out", path("clamp-out"), "--work", path("clamp-work"), "--spend-file", spend, "--cap", "1000"}), 0);
    QCOMPARE(readJson(QDir(path("clamp-out")).filePath("preflight.json"))["cap_usd"].asDouble(), 91.711733);
    // Test seams outside mock mode are usage errors (nothing created, nothing sent).
    QCOMPARE(run({"--out", path("seam-out"), "--work", path("seam-work"), "--key-file", keyFile_, "--spend-file", spend, "--stop-at", "after_send:b1/S1/1"}), 2);
    QCOMPARE(run({"--out", path("seam-out"), "--work", path("seam-work"), "--key-file", keyFile_, "--spend-file", spend, "--mock-claude-limit-usd", "0.001"}), 2);
    QCOMPARE(run({"--dry-run", "yes", "--out", path("seam-out"), "--work", path("seam-work"), "--spend-file", spend, "--mock-script", "ok"}), 2);
    QVERIFY(!QFileInfo::exists(QDir(path("seam-work")).filePath("song.sqlite")));
}

void TestRealSongProduction::fullMockRun() {
    const QString spend = path("spend-full.jsonl");
    writeSpend(spend, 63.453581);
    QCOMPARE(run(mockArgs("full", spend)), 0);
    const QString out = path("full-out");
    const Json s = readJson(QDir(out).filePath("summary.json"));
    QCOMPARE(s["mock"].asBool(), true);
    QVERIFY(QString::fromStdString(s["note"].asString()).contains("mock"));
    QCOMPARE(QString::fromStdString(s["campaign"]["stop"].asString()), QString("completed"));
    QCOMPARE(s["campaign"]["briefsDone"].asInt(), std::int64_t(1));
    QCOMPARE(s["held"].asArray().size(), std::size_t(0));
    QCOMPARE(QString::fromStdString(s["song"]["source"].asString()), QString("campaign"));
    QVERIFY(!s["song"]["committed_revision"].asString().empty());
    // Song files.
    for (const char* f : {"song/song.mgl", "song/song.mgproj", "song/song.mid"}) {
        QFileInfo fi(QDir(out).filePath(f));
        QVERIFY2(fi.exists() && fi.size() > 0, f);
    }
    QFile mid(QDir(out).filePath("song/song.mid"));
    QVERIFY(mid.open(QIODevice::ReadOnly));
    QVERIFY(mid.read(4) == "MThd");
    QVERIFY(QFileInfo::exists(QDir(out).filePath("album-bible.json")));
    // Every stage decided; guards measured.
    const Json st = readJson(QDir(out).filePath("stages.json"));
    QCOMPARE(st["stages"].asArray().size(), std::size_t(13));
    for (const auto& x : st["stages"].asArray()) QVERIFY2(x["state"].asString() == "decided", x["key"].asString().c_str());
    QVERIFY(st["guards"].isObject() && !st["guards"].asObject().empty());
    // Lanes: 4 Claude requests (S0, S1, S5b, AB) and 4 Qwen requests (S2, S5a, S7a, S7b), each sent once.
    QCOMPARE(s["lanes"]["claude"]["sends"].asInt(), std::int64_t(4));
    QCOMPARE(s["lanes"]["qwen"]["sends"].asInt(), std::int64_t(4));
    QCOMPARE(s["mock_adapter_calls"].asInt(), std::int64_t(8));
    fullRunCalls_ = static_cast<int>(s["mock_adapter_calls"].asInt());
    QCOMPARE(readLines(spend).size(), 2 + 2 * 4);  // dispatch + result per Claude send in the shared ledger
    QVERIFY(s["committed_after_usd"].asDouble() > s["committed_before_usd"].asDouble());
    // The preflight bounds every actual Claude dispatch.
    const Json p = readJson(QDir(out).filePath("preflight.json"));
    for (const QString& line : readLines(QDir(out).filePath("wire-claude.jsonl"))) {
        auto j = Json::parse(line.toStdString());
        QVERIFY(j.ok());
        if (j.value()["event"].asString() != "dispatch") continue;
        const std::string stage = j.value()["target"].asString().substr(j.value()["target"].asString().rfind('/') + 1);
        const Json* ps = findStage(p["stages"], stage);
        QVERIFY2(ps, stage.c_str());
        QVERIFY2(j.value()["worst_usd"].asDouble() <= (*ps)["worst_usd_per_turn"].asDouble() + 1e-9, stage.c_str());
    }
    // Campaign view: mock, reservations of both lanes, per-lane totals.
    const Json v = readJson(QDir(out).filePath("campaign-view.json"));
    QCOMPARE(v["mock"].asBool(), true);
    QVERIFY(!v["mockStatement"].asString().empty());
    QCOMPARE(v["reservations"].asArray().size(), std::size_t(8));
    QCOMPARE(v["claude"]["requests"].asInt(), std::int64_t(4));
    QCOMPARE(v["qwen"]["requests"].asInt(), std::int64_t(4));
    // Privacy: no key, no account label anywhere in the evidence.
    QDirIterator it(out, QDir::Files, QDirIterator::Subdirectories);
    while (it.hasNext()) {
        QFile f(it.next());
        QVERIFY(f.open(QIODevice::ReadOnly));
        const QByteArray text = f.readAll();
        QVERIFY2(!text.contains(fakeKey().toUtf8()), qPrintable(f.fileName()));
        QVERIFY2(!text.contains(account().toUtf8()), qPrintable(f.fileName()));
    }
    // A second run over the same work directory sends nothing and commits nothing twice.
    QCOMPARE(run(mockArgs("full", spend)), 0);
    const Json s2 = readJson(QDir(out).filePath("summary.json"));
    QCOMPARE(s2["mock_adapter_calls"].asInt(), std::int64_t(0));
    QCOMPARE(s2["song"]["committed_revision"].asString(), s["song"]["committed_revision"].asString());
    QCOMPARE(readLines(spend).size(), 2 + 2 * 4);
}

void TestRealSongProduction::resumeAfterStoredResultSendsNothingTwice() {
    const QString spend = path("spend-resume.jsonl");
    writeSpend(spend, 63.453581);
    QStringList a = mockArgs("resume", spend);
    QCOMPARE(run(a + QStringList{"--stop-at", "after_result:b1/S1/1"}), 3);
    const Json s1 = readJson(QDir(path("resume-out")).filePath("summary.json"));
    QCOMPARE(QString::fromStdString(s1["campaign"]["stop"].asString()), QString("interrupted"));
    QCOMPARE(run(a), 0);
    const Json s2 = readJson(QDir(path("resume-out")).filePath("summary.json"));
    QCOMPARE(QString::fromStdString(s2["campaign"]["stop"].asString()), QString("completed"));
    QCOMPARE(static_cast<int>(s1["mock_adapter_calls"].asInt() + s2["mock_adapter_calls"].asInt()), 8);  // SC-002
    QCOMPARE(readLines(spend).size(), 2 + 2 * 4);
}

void TestRealSongProduction::heldRequestIsNeverResentAndCanBeAbandoned() {
    const QString spend = path("spend-held.jsonl");
    writeSpend(spend, 63.453581);
    QStringList a = mockArgs("held", spend);
    QCOMPARE(run(a + QStringList{"--stop-at", "after_send:b1/S1/1"}), 3);
    const Json s1 = readJson(QDir(path("held-out")).filePath("summary.json"));
    QCOMPARE(s1["mock_adapter_calls"].asInt(), std::int64_t(2));  // S0 and S1 were sent
    QCOMPARE(run(a), 3);
    const Json s2 = readJson(QDir(path("held-out")).filePath("summary.json"));
    QCOMPARE(s2["mock_adapter_calls"].asInt(), std::int64_t(0));  // SC-003: never resent
    QCOMPARE(s2["held"].asArray().size(), std::size_t(1));
    QCOMPARE(QString::fromStdString(s2["held"].asArray()[0]["step"].asString()), QString("b1/S1/1"));
    QCOMPARE(QString::fromStdString(s2["held"].asArray()[0]["reason"].asString()), QString("uncertain"));
    QCOMPARE(QString::fromStdString(s2["song"]["source"].asString()), QString("none"));  // no accepted plan
    // Retry of a dispatched Claude request needs the acknowledgement; abandon does not.
    const QString request = QString::fromStdString(s2["held"].asArray()[0]["request"].asString());
    QCOMPARE(run(a + QStringList{"--resolve", request, "--choice", "retry"}), 3);
    // MG-4538: giving up needs no approval, no yes for the cloud, no key file and no room under the cap; no lane is built.
    const QStringList giveUp{"--out", path("held-give-up"), "--spend-file", spend, "--mock", "yes", "--require-authorization", "yes", "--consent", "denied",
                             "--cap", "0", "--resolve", request, "--choice", "abandon"};
    QCOMPARE(run(giveUp + QStringList{"--work", path("held-no-campaign")}), 3);
    QVERIFY(!QFileInfo::exists(path("held-no-campaign")));
    QCOMPARE(run(giveUp + QStringList{"--work", path("held-work")}), 0);
    QCOMPARE(mgrv::transportSpy().chainBuilds, std::int64_t(0));
    QCOMPARE(mgrv::transportSpy().adapterSends, std::int64_t(0));
    QCOMPARE(run(a), 3);
    const Json s3 = readJson(QDir(path("held-out")).filePath("summary.json"));
    QCOMPARE(s3["mock_adapter_calls"].asInt(), std::int64_t(0));
    QCOMPARE(s3["campaign"]["briefsAbandoned"].asInt(), std::int64_t(1));
}

void TestRealSongProduction::heldCritiqueFinishesTheSongOfflineAnnounced() {
    const QString spend = path("spend-held5.jsonl");
    writeSpend(spend, 63.453581);
    QStringList a = mockArgs("held5", spend);
    QCOMPARE(run(a + QStringList{"--stop-at", "after_send:b1/S5b/1"}), 3);
    QCOMPARE(run(a), 3);
    const Json s = readJson(QDir(path("held5-out")).filePath("summary.json"));
    QCOMPARE(s["mock_adapter_calls"].asInt(), std::int64_t(0));
    QCOMPARE(s["held"].asArray().size(), std::size_t(1));
    QCOMPARE(QString::fromStdString(s["song"]["source"].asString()), QString("offline_finish"));
    QVERIFY(QString::fromStdString(s["song"]["announcement"].asString()).contains("offline"));
    QVERIFY(QFileInfo(QDir(path("held5-out")).filePath("song/song.mid")).size() > 0);
}

void TestRealSongProduction::budgetStopSendsNothing() {
    const QString spend = path("spend-stop.jsonl");
    writeSpend(spend, 63.453581);
    QCOMPARE(run(mockArgs("stop", spend) + QStringList{"--mock-claude-limit-usd", "0.001"}), 3);
    const Json s = readJson(QDir(path("stop-out")).filePath("summary.json"));
    QCOMPARE(QString::fromStdString(s["campaign"]["stop"].asString()), QString("budget"));
    QCOMPARE(s["mock_adapter_calls"].asInt(), std::int64_t(0));
    QCOMPARE(QString::fromStdString(s["song"]["source"].asString()), QString("none"));
    QVERIFY(!s["song"]["announcement"].asString().empty());
    QCOMPARE(readLines(spend).size(), 2);
}

// FR-014: no text of a request is in the evidence folder, nor the raw text of an answer that was not accepted (the album
// reply of this script stops in the middle).
void TestRealSongProduction::evidenceHoldsNoPromptAndNoUncheckedReply() {
    const QString spend = path("spend-evidence.jsonl");
    writeSpend(spend, 63.453581);
    mgrv::testing::recordRequests(true);
    const int code = run(mockArgs("evidence", spend) + QStringList{"--mock-script", "ab-truncated"});
    const auto requests = mgrv::testing::recordedRequests();
    mgrv::testing::recordRequests(false);
    Q_UNUSED(code);  // tested in test_real_validation_budget
    QVERIFY(requests.size() >= 8);
    // From each request the longest piece of its instructions that JSON would write unchanged.
    std::vector<QByteArray> never{"Reply with the complete plan only.", "Mock lantern EP"};
    bool planRequestSeen = false;
    for (const auto& r : requests) {
        planRequestSeen = planRequestSeen || r.find("Reply with the complete plan only.") != std::string::npos;
        const std::string system = r.substr(0, r.find("\nuser: "));
        std::string longest, now;
        for (const char c : system.substr(std::string("system: ").size())) {
            if (c >= ' ' && c <= '~' && c != '"' && c != '\\' && c != '/') now += c;
            else now.clear();
            if (now.size() > longest.size()) longest = now;
        }
        QVERIFY2(longest.size() >= 40, r.substr(0, 200).c_str());
        never.push_back(QByteArray::fromStdString(longest));
    }
    QVERIFY(planRequestSeen);
    int files = 0;
    QDirIterator it(path("evidence-out"), QDir::Files | QDir::Hidden, QDirIterator::Subdirectories);
    while (it.hasNext()) {
        QFile f(it.next());
        QVERIFY(f.open(QIODevice::ReadOnly));
        const QByteArray text = f.readAll();
        ++files;
        for (const auto& piece : never) QVERIFY2(!text.contains(piece), qPrintable(f.fileName() + ": " + QString::fromUtf8(piece)));
    }
    QVERIFY(files >= 5);
}

MG_QTEST_GUILESS_MAIN(test_real_song_production, TestRealSongProduction)
#include "test_real_song_production.moc"
