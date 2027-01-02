// MG-607 real provider connect check: the harness commands `connect` and `aisong` of the real_validation developer tool,
// driven in process with MOCKS ONLY. The Claude model list is a scripted MOCK transport, the provider adapter is a
// scripted MOCK installed through the provider factory's test seam, and the local server is a scripted LOOPBACK MOCK
// (tests/support/mock_http_server.h) on a random 127.0.0.1 port - never port 1234 and never the Claude API. The test
// credential goes to the practice runs' store in memory (MG-4831) and must be gone afterwards. Every result
// of these runs is labelled mock; none is a real model result.
#include "mg_test_main.h"
#include <QCryptographicHash>
#include <QDateTime>
#include <QFileInfo>
#include <QDebug>
#include <QDir>
#include <QDirIterator>
#include <QFile>
#include <QMap>
#include <QTemporaryDir>
#include <QtTest>

#include <cstdio>
#ifdef _WIN32
#include <io.h>
#else
#include <unistd.h>  // POSIX dup, dup2, fileno and close behind the Windows names used below
#define _dup dup
#define _dup2 dup2
#define _fileno fileno
#define _close close
#endif
#include <iterator>
#include <map>
#include <set>

#include "../support/mock_http_server.h"
#include "../tools/real_validation.h"
#include "midigenesis/ai/key_ring.h"
#include "midigenesis/core/json.h"
#include "midigenesis/core/project.h"
#include "midigenesis/generators/song.h"
#include "midigenesis/qt/credentials.h"
#include "midigenesis/qt/key_ring_vault.h"

using namespace mg;
using mgtest::MockHttpServer;

namespace {
// MG-1079: the mock clock of a key-ring run, pinned before the ring's hard stop (ai::kKeyRingHardStopUtc,
// 2026-12-13T04:59:00Z); on the system clock every such run is refused with budget.campaign_ended after that time.
const QString kMockNowUtc = QStringLiteral("2026-12-12T12:00:00.000Z");
// Fake key (never a real credential) and an account label on the reserved .invalid domain, assembled at run time.
QString fakeKey() { return QStringLiteral("sk-ant-fake-mg607-") + QString(32, QChar('0')); }
QString account() { return QStringLiteral("acct-mg607") + QChar('@') + QStringLiteral("fixture.invalid"); }

const QByteArray kLocalV1 = R"({"models":[
 {"type":"embedding","publisher":"test","key":"text-embedding-mock","display_name":"Mock Embed",
  "loaded_instances":[{"id":"text-embedding-mock","config":{"context_length":2048}}],"max_context_length":2048,"format":"gguf"},
 {"type":"llm","publisher":"test","key":"test/mock-local-27b","display_name":"Mock Local 27B",
  "loaded_instances":[{"id":"test/mock-local-27b","config":{"context_length":66048,"parallel":1}}],"max_context_length":262144,
  "format":"gguf","capabilities":{"vision":false,"trained_for_tool_use":true}}
]})";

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
// Every file below `dir`: relative path and bytes; an unreadable file has a null value.
QMap<QString, QByteArray> filesBelow(const QString& dir) {
    QMap<QString, QByteArray> out;
    QDirIterator it(dir, QDir::Files | QDir::Hidden, QDirIterator::Subdirectories);
    while (it.hasNext()) {
        QFile f(it.next());
        out[QDir(dir).relativeFilePath(f.fileName())] = f.open(QIODevice::ReadOnly) ? f.readAll() : QByteArray();
    }
    return out;
}
// MG-3452: what the command prints (stdout and stderr) while this lives, in `file`.
class ConsoleCapture {
public:
    explicit ConsoleCapture(const QString& file) {
        std::fflush(stdout);
        std::fflush(stderr);
        out_ = _dup(1);
        err_ = _dup(2);
        f_ = std::fopen(file.toLocal8Bit().constData(), "wb");
        if (f_) {
            _dup2(_fileno(f_), 1);
            _dup2(_fileno(f_), 2);
        }
    }
    ~ConsoleCapture() {
        std::fflush(stdout);
        std::fflush(stderr);
        _dup2(out_, 1);
        _dup2(err_, 2);
        _close(out_);
        _close(err_);
        if (f_) std::fclose(f_);
    }

private:
    int out_ = -1, err_ = -1;
    std::FILE* f_ = nullptr;
};
}  // namespace

class TestRealValidationConnect : public QObject {
    Q_OBJECT
private slots:
    void initTestCase();
    void connectSelectsNewestOpusAndDeletesTestCredential();
    void connectHonoursPinnedModel();
    void connectBlockedWithoutKeyFile();
    void connectUsesKeyRing();
    void connectRefusesAnotherRingsKey();
    void connectWithoutUsableRingKeyRecordsTheReason();
    void aisongClaudeMockEndToEnd();
    void aisongLocalMockEndToEnd();
    void aisongFlaggedPlan();
    void aisongPlanFailureIsRecordedNoFallback();
    void aisongCapRefusesBeforeSending();
    void aisongUnknownOutcomeNotResent();
    void checkpointReplayRefusesChangedRequest();
    void capIsClamped();
    void shareFlagsRefusedWithoutSending();
    void shareCapRefusesBeforeSending();
    void keyRingRolloverIsAnnouncedBeforeTheNextCall();
    void spendTotalShowsOpeningBalanceOutsideTheCombinedCap();
    void engineeringShareCapRefusesBeforeSending();
    void combinedCapCountsTheKeyRingOnly();
    void preflightProbeStopsBeforeDispatch();
    void c33DryRunPricesWithoutSending();
    void c33StrictOptionsRefused();
    void c33AisongSeedBriefIdAndHints();
    void c33KeepCopyCopiesAndVerifies();

private:
    QTemporaryDir dir_;
    QString keyFile_;
    int run(const QStringList& args) { return mgrv::run(QStringList{QStringLiteral("real_validation")} + args); }
    QString path(const QString& name) const { return dir_.filePath(name); }
    // A MOCK key-ring ledger (labels and caps only; no key exists anywhere) in its own folder, since the share files and
    // the opening balance live beside the ledger.
    QString ringLedger(const QString& folder, std::int64_t firstKeyCapMicros, std::int64_t firstKeySpentMicros) {
        QDir().mkpath(path(folder));
        ai::KeyRingLedger l;
        if (!ai::addKey(l, "k1", firstKeyCapMicros).ok() || !ai::addKey(l, "k2").ok()) return {};
        for (auto& k : l.keys) k.terms = ai::KeyTerms{"2026-11-01", "test fixture terms", "2026-12-01T00:00:00.000Z"};  // MG-3528
        l.keys[0].spentMicros = firstKeySpentMicros;
        const QString file = QDir(path(folder)).filePath("keyring-ledger.json");
        return ai::saveKeyRingLedger(file.toStdString(), l).ok() ? file : QString();
    }
    // chore C33: a two-prompt tuning set (bench-style hints) in a test repo folder, read by bench and aisong --brief-id.
    QString miniRepo() {
        const QString repo = path("c33-repo");
        const QString file = QDir(repo).filePath("docs/lab/engineering/protocol/prompts/tuning.json");
        if (QFileInfo::exists(file)) return repo;
        QDir().mkpath(QFileInfo(file).absolutePath());
        QFile f(file);
        if (!f.open(QIODevice::WriteOnly)) return {};
        f.write(R"({"schema":"midigenesis.prompts","set":"tuning","note":"test fixture","prompts":[
 {"id":"P001","text":"A slow piano reverie in D minor that fades out","hints":{"genre":"ambient","tempo":66}},
 {"id":"P002","text":"Bright pop chorus energy in G major with a punchy bass","hints":{"genre":"pop","tempo":112}}]})");
        return repo;
    }
    QStringList shareRun(const QString& ledger, const QString& out) {
        return {"aisong", "--out", out, "--work", out + "-work", "--provider", "claude", "--share", "research", "--key-ring-ledger", ledger, "--mock", "yes",
                "--now-utc", kMockNowUtc};
    }
};

void TestRealValidationConnect::initTestCase() {
    QVERIFY(dir_.isValid());
    keyFile_ = path("keys.txt");
    QFile f(keyFile_);
    QVERIFY(f.open(QIODevice::WriteOnly));
    f.write((account() + "\n" + fakeKey() + "\n").toUtf8());
}

void TestRealValidationConnect::connectSelectsNewestOpusAndDeletesTestCredential() {
    MockHttpServer local;
    local.body = kLocalV1;
    const QString out = path("connect");
    const int code = run({"connect", "--out", out, "--key-file", keyFile_, "--local-url", local.url(""), "--mock", "yes"});
    QCOMPARE(code, 0);
    const Json r = readJson(QDir(out).filePath("result.json"));
    QVERIFY(r.isObject());
    QCOMPARE(r["mock"].asBool(), true);
    QVERIFY(QString::fromStdString(r["note"].asString()).contains("mock"));
    // Claude: newest Opus from the scripted list (a newer Sonnet is listed first and is not chosen).
    const Json& c = r["claude"];
    QCOMPARE(c["connected"].asBool(), true);
    QCOMPARE(QString::fromStdString(c["selected"]["id"].asString()), QString("claude-opus-mock-8"));
    QCOMPARE(c["selected"]["is_opus"].asBool(), true);
    QCOMPARE(c["models_listed"].asInt(), std::int64_t(3));
    QVERIFY(c["derived"].isObject());
    QVERIFY(c["derived"]["request_output_tokens"]["value"].asInt() > 0);
    QCOMPARE(c["consent_recorded"].asBool(), true);
    QCOMPARE(QString::fromStdString(c["credential"]["target_scope"].asString()), QString("test"));
    QCOMPARE(c["credential"]["stored"].asBool(), true);
    QCOMPARE(c["credential"]["deleted"].asBool(), true);
    QCOMPARE(c["credential"]["verified_absent"].asBool(), true);
    const QString target = QString::fromStdString(c["credential"]["target"].asString());
    QVERIFY(target.startsWith("MidiGenesis/test/mg-607-connect-"));
    QVERIFY(target != QString::fromLatin1(qt::kClaudeCredentialTarget));
    QVERIFY(!mgrv::testing::practiceCredentialStore()->read(target).has_value());  // nothing left behind
    // No key text and no account label anywhere in the result; the masked key is not the key.
    QFile rf(QDir(out).filePath("result.json"));
    QVERIFY(rf.open(QIODevice::ReadOnly));
    const QByteArray text = rf.readAll();
    QVERIFY(!text.contains(fakeKey().toUtf8()));
    QVERIFY(!text.contains(account().toUtf8()));
    QVERIFY(!r["key"]["masked"].asString().empty());
    // Local detect: the loaded chat model with its loaded context; the embedding model is not offered.
    const Json& l = r["local"];
    QCOMPARE(QString::fromStdString(l["state"].asString()), QString("found"));
    QCOMPARE(QString::fromStdString(l["offer"]["id"].asString()), QString("test/mock-local-27b"));
    QCOMPARE(l["offer"]["loaded_context"].asInt(), std::int64_t(66048));
    QVERIFY(l["derived_local"]["max_output"].asInt() > 0);
    bool embeddingListedNotOffered = false;
    for (const auto& m : l["not_offered"].asArray())
        embeddingListedNotOffered = embeddingListedNotOffered || m["id"].asString() == "text-embedding-mock";
    QVERIFY(embeddingListedNotOffered);
    for (const auto& req : local.requests)
        QVERIFY2(mgtest::hostHeader(req) == "127.0.0.1:" + QByteArray::number(local.port()), req.left(300).constData());
}

// Fix 2026-12-03: --pin-model connects to exactly that listed model (no newest-Opus choice) and the run record names it;
// an unlisted pin connects nothing and never falls back.
void TestRealValidationConnect::connectHonoursPinnedModel() {
    const QString out = path("connect-pinned");
    QCOMPARE(run({"connect", "--out", out, "--key-file", keyFile_, "--local", "no", "--mock", "yes", "--pin-model", "claude-opus-mock-7"}), 0);
    const Json r = readJson(QDir(out).filePath("result.json"));
    const Json& c = r["claude"];
    QCOMPARE(c["connected"].asBool(), true);
    QCOMPARE(QString::fromStdString(c["pinned_model"].asString()), QString("claude-opus-mock-7"));
    QCOMPARE(QString::fromStdString(c["selected"]["id"].asString()), QString("claude-opus-mock-7"));
    QCOMPARE(c["selected"]["pinned"].asBool(), true);
    QCOMPARE(QString::fromStdString(c["model_id_used"].asString()), QString("claude-opus-mock-7"));
    QCOMPARE(c["credential"]["verified_absent"].asBool(), true);
    const QString out2 = path("connect-pinned-missing");
    QVERIFY(run({"connect", "--out", out2, "--key-file", keyFile_, "--local", "no", "--mock", "yes", "--pin-model", "claude-opus-gone"}) != 0);
    const Json r2 = readJson(QDir(out2).filePath("result.json"));
    const Json& c2 = r2["claude"];
    QCOMPARE(c2["connected"].asBool(), false);
    QCOMPARE(QString::fromStdString(c2["error_kind"].asString()), QString("pinned_unavailable"));
    QVERIFY(c2["model_id_used"].asString().empty());
    QVERIFY(!c2.contains("selected"));
}

void TestRealValidationConnect::connectBlockedWithoutKeyFile() {
    const QString out = path("connect-nokey");
    const int code = run({"connect", "--out", out, "--key-file", path("missing.txt"), "--local", "no", "--mock", "yes"});
    QCOMPARE(code, 3);
    const Json r = readJson(QDir(out).filePath("result.json"));
    QCOMPARE(r["claude"]["requests"].asInt(), std::int64_t(0));
    QVERIFY(!r["claude"]["error_code"].asString().empty());
}

// MG-3452 FR-005: a key ring that holds no key: connect records the reason code, sends nothing and ends non-zero; no key file
// is read.
void TestRealValidationConnect::connectWithoutUsableRingKeyRecordsTheReason() {
    QDir().mkpath(path("ring-empty"));
    const QString ledger = QDir(path("ring-empty")).filePath("keyring-ledger.json");
    QVERIFY(ai::saveKeyRingLedger(ledger.toStdString(), ai::KeyRingLedger{}).ok());
    const QString out = path("connect-ring-empty");
    const int code = run({"connect", "--out", out, "--share", "research", "--key-ring-ledger", ledger, "--local", "no", "--mock", "yes",
                          "--now-utc", kMockNowUtc});
    QVERIFY(code != 0);
    const Json r = readJson(QDir(out).filePath("result.json"));
    const QString reason = QString::fromStdString(r["claude"]["error_code"].asString());
    QVERIFY2(reason.startsWith(QStringLiteral("keyring.")), qPrintable(reason));
    QCOMPARE(r["claude"]["requests"].asInt(), std::int64_t(0));
    QCOMPARE(r["claude"]["connected"].asBool(false), false);
    QVERIFY(r.dump().find("keyfile.") == std::string::npos);  // the key file route was not taken
}

// MG-3452: with --share, connect takes the key ring's active key as bench and aisong do (no key file, MOCK ring, mock
// model listing, no network). Only the label, length and masked tail are recorded; the key text is in no file.
void TestRealValidationConnect::connectUsesKeyRing() {
    const QString ledger = ringLedger("ring-connect", 200'000'000, 0);
    QVERIFY(!ledger.isEmpty());
    const QByteArray ledgerBefore = [&] { QFile f(ledger); return f.open(QIODevice::ReadOnly) ? f.readAll() : QByteArray(); }();
    // The share has spent something before; connect adds, changes and removes nothing there.
    const QString spendFolder = QFileInfo(ledger).absolutePath(), spendName = "r6-share-research.jsonl";
    const QByteArray spent = R"({"event":"dispatch","id":"earlier#1","worst_usd":1.5})" "\n" R"({"event":"result","id":"earlier#1","charged_usd":1.25})" "\n";
    {
        QFile f(QDir(spendFolder).filePath(spendName));
        QVERIFY(f.open(QIODevice::WriteOnly) && f.write(spent) == spent.size());
    }
    const auto spendFiles = [&] {  // the share's spend file and whatever stands beside it under its name (a journal)
        QMap<QString, QByteArray> found;
        const auto all = filesBelow(spendFolder);
        for (auto it = all.begin(); it != all.end(); ++it)
            if (it.key().startsWith("r6-share-")) found[it.key()] = it.value();
        return found;
    };
    const auto spendBefore = spendFiles();
    const QString out = path("connect-ring");
    const QString printedFile = path("connect-ring-printed.txt");
    int code = -1;
    {
        const ConsoleCapture capture(printedFile);
        code = run({"connect", "--out", out, "--share", "research", "--key-ring-ledger", ledger, "--local", "no", "--mock", "yes",
                    "--now-utc", kMockNowUtc});
    }
    QCOMPARE(code, 0);
    QCOMPARE(spendFiles(), spendBefore);  // FR-006
    QCOMPARE(spendBefore.value(spendName), spent);
    QByteArray printed;
    if (QFile f(printedFile); f.open(QIODevice::ReadOnly)) printed = f.readAll();
    QVERIFY2(printed.contains("\"key ring\"") && printed.contains("\"connected\""), printed.constData());  // the capture holds the command's output
    QVERIFY(!printed.contains("sk-ant-mock-c15-k1"));  // SC-002: not the key, nor its start without the mask
    const Json r = readJson(QDir(out).filePath("result.json"));
    QCOMPARE(r["claude"]["connected"].asBool(), true);
    QCOMPARE(r["claude"]["mock_transport"].asBool(), true);
    QCOMPARE(QString::fromStdString(r["key"]["source"].asString()), QString("key ring"));
    QCOMPARE(QString::fromStdString(r["key"]["label"].asString()), QString("k1"));
    QCOMPARE(r["claude"]["credential"]["verified_absent"].asBool(), true);
    QVERIFY(r.dump().find("keyfile.") == std::string::npos);  // the key file route was not taken
    const QByteArray mockKey = QByteArray("sk-ant-mock-c15-k1") + QByteArray(24, '0');
    for (const QString& folder : {out, QFileInfo(ledger).absolutePath()}) {
        const auto files = filesBelow(folder);
        for (auto it = files.begin(); it != files.end(); ++it) QVERIFY2(!it.value().contains(mockKey), qPrintable(it.key()));
    }
    // Listing models books nothing: the ledger's keys and amounts are unchanged.
    const QByteArray ledgerAfter = [&] { QFile f(ledger); return f.open(QIODevice::ReadOnly) ? f.readAll() : QByteArray(); }();
    const Json lb = Json::parse(ledgerBefore.toStdString()).value();
    const Json la = Json::parse(ledgerAfter.toStdString()).value();
    QCOMPARE(la["keys"].dump(), lb["keys"].dump());
    // One key source only: --key-file beside --share is a usage error and nothing is sent.
    QCOMPARE(run({"connect", "--out", path("connect-ring-both"), "--share", "research", "--key-ring-ledger", ledger, "--key-file", keyFile_,
                  "--local", "no", "--mock", "yes", "--now-utc", kMockNowUtc}),
             2);
    QVERIFY(!QFileInfo::exists(QDir(path("connect-ring-both")).filePath("result.json")));
}

// MG-4882: the model list with a key read from a planted practice vault: this ring's own key works, another key under the
// same label is refused before any request. In memory only; the network part is the mock model list.
void TestRealValidationConnect::connectRefusesAnotherRingsKey() {
    const std::string own = "sk-ant-mock-c82-" + std::string(28, '7'), other = "sk-ant-mock-c82-" + std::string(28, '8');
    const QString ledger = ringLedger("ring-connect-own", 200'000'000, 0);
    auto l = ai::loadKeyRingLedger(ledger.toStdString());
    QVERIFY(l.ok());
    l.value().keys[0].mark = ai::makeKeyMark(own);
    QVERIFY(ai::saveKeyRingLedger(ledger.toStdString(), l.value()).ok());
    const QString prefix = QStringLiteral("MidiGenesis/test/c82-connect/ring/"), target = prefix + QStringLiteral("k1");
    const auto store = mgrv::testing::practiceCredentialStore();
    const auto cleanUp = qScopeGuard([&] { (void)store->remove(target); });
    const auto connect = [&](const std::string& key, const QString& name) {
        if (!store->write(target, QString::fromStdString(key)).ok()) return std::pair<int, Json>{-1, Json()};
        const auto back = store->read(target);  // MG-5221: a fault of the store is named as one
        if (!back.has_value() || *back != QString::fromStdString(key)) {
            qWarning() << (back ? "the credential store of the test gave back another text than the mock key it has just stored"
                                : "the credential store of the test did not give back the mock key it has just stored");
            return std::pair<int, Json>{-1, Json()};
        }
        const int code = run({"connect", "--out", path(name), "--share", "research", "--key-ring-ledger", ledger, "--local", "no", "--mock",
                              "yes", "--vault-prefix", prefix, "--now-utc", kMockNowUtc});
        return std::pair<int, Json>{code, readJson(QDir(path(name)).filePath("result.json"))};
    };
    const auto good = connect(own, "connect-own-key");
    QCOMPARE(good.first, 0);
    QCOMPARE(good.second["claude"]["connected"].asBool(), true);
    const auto bad = connect(other, "connect-other-key");
    QVERIFY(bad.first != 0);
    QCOMPARE(QString::fromStdString(bad.second["claude"]["error_code"].asString()), QString("keyring.other_key"));
    QCOMPARE(bad.second["claude"]["requests"].asInt(), std::int64_t(0));
    QCOMPARE(bad.second["claude"]["connected"].asBool(false), false);
    QVERIFY(!bad.second.contains("key"));
    // The option names a test vault only, and only for a practice run.
    QCOMPARE(run({"connect", "--out", path("connect-bad-vault"), "--share", "research", "--key-ring-ledger", ledger, "--local", "no", "--mock",
                  "yes", "--vault-prefix", "MidiGenesis/keyring/", "--now-utc", kMockNowUtc}),
             2);
}

void TestRealValidationConnect::aisongClaudeMockEndToEnd() {
    const QString out = path("aisong-claude");
    const QString spend = path("spend-ok.jsonl");
    const int code = run({"aisong", "--out", out, "--work", path("work-claude"), "--provider", "claude", "--key-file", keyFile_, "--spend-file",
                          spend, "--mock", "yes"});
    QCOMPARE(code, 0);
    const Json r = readJson(QDir(out).filePath("result.json"));
    QCOMPARE(r["mock"].asBool(), true);
    QCOMPARE(QString::fromStdString(r["plan"]["status"].asString()), QString("proposed"));
    QCOMPARE(QString::fromStdString(r["plan"]["provenance"]["source"].asString()), QString("model"));
    QCOMPARE(r["plan"]["provenance"]["mock"].asBool(), true);  // the provenance says mock too
    QCOMPARE(QString::fromStdString(r["plan"]["real_path"].asString()), QString("ok"));
    QVERIFY(!r["adoption"]["session"].asString().empty());
    const Json& g = r["generation"];
    QVERIFY(g["provider_calls"].asInt() >= 2);
    QVERIFY(g["tool_calls_by_name"]["song_summary"].asInt() >= 1);
    QVERIFY(g["tool_loops"].asInt() >= 1);
    QVERIFY(g["per_role_calls"].asObject().size() >= 1);
    QVERIFY(g["proposals"]["staged"].asInt() >= 1);
    QVERIFY(g["proposals"]["approved"].asInt() >= 1);
    const Json& f = r["final"];
    QVERIFY(QString::fromStdString(f["score_hash"].asString()).size() >= 32);
    QVERIFY(f["bars"].asInt() > 0 && f["tracks"].asInt() > 0 && f["notes"].asInt() > 0);
    QVERIFY(f["metrics"]["known"].asInt() > 0);
    QVERIFY(r["wire"]["sends"].asInt() >= 3);
    QVERIFY(r["wire"]["charged_usd_this_run"].asDouble() > 0.0);  // priced like Claude, even for the mock
    QCOMPARE(r["mock_adapter_calls"].asInt(), r["wire"]["sends"].asInt());
    QVERIFY(readLines(spend).size() >= 2);  // dispatch + result lines in the shared spend file
}

// MG-1982: a plan without notes is a real answer of the model, and the record says that it is flagged.
void TestRealValidationConnect::aisongFlaggedPlan() {
    const QString out = path("aisong-flagged");
    (void)run({"aisong", "--out", out, "--work", path("work-flagged"), "--provider", "local", "--local-url", "http://127.0.0.1:9/", "--mock", "yes",
               "--mock-script", "plan_no_notes"});
    const Json plan = readJson(QDir(out).filePath("result.json"))["plan"];
    QCOMPARE(QString::fromStdString(plan["status"].asString()), QString("proposed"));
    QCOMPARE(QString::fromStdString(plan["real_path"].asString()), QString("ok"));
    QVERIFY(plan["flagged"].asBool());
    QCOMPARE(plan["flags"].asArray().size(), std::size_t(1));
    QCOMPARE(QString::fromStdString(plan["flags"].asArray()[0]["code"].asString()), QString("song.no_notes"));
    // A plan with notes has neither field.
    const QString usual = path("aisong-unflagged");
    QCOMPARE(run({"aisong", "--out", usual, "--work", path("work-unflagged"), "--provider", "local", "--local-url", "http://127.0.0.1:9/", "--mock", "yes"}), 0);
    const Json usualPlan = readJson(QDir(usual).filePath("result.json"))["plan"];
    QVERIFY(!usualPlan.contains("flags") && !usualPlan.contains("flagged"));
}

void TestRealValidationConnect::aisongLocalMockEndToEnd() {
    const QString out = path("aisong-local");
    const int code = run({"aisong", "--out", out, "--work", path("work-local"), "--provider", "local", "--local-url", "http://127.0.0.1:9/", "--mock", "yes"});
    QCOMPARE(code, 0);
    const Json r = readJson(QDir(out).filePath("result.json"));
    QCOMPARE(r["mock"].asBool(), true);
    QCOMPARE(QString::fromStdString(r["provider"].asString()), QString("local"));
    QCOMPARE(QString::fromStdString(r["plan"]["real_path"].asString()), QString("ok"));
    QVERIFY(r["generation"]["proposals"]["approved"].asInt() >= 1);
    QCOMPARE(r["wire"]["charged_usd_this_run"].asDouble(), 0.0);
    QCOMPARE(r["transport_attempts_delta"].asInt(), std::int64_t(0));  // the mock adapter never touches the transport
    // Recorded fields (mismatch item 4): every wire line carries exactly the documented fields.
    const std::set<std::string> dispatchFields(std::begin(mgrv::kWireDispatchFields), std::end(mgrv::kWireDispatchFields));
    const std::set<std::string> resultFields(std::begin(mgrv::kWireResultFields), std::end(mgrv::kWireResultFields));
    std::set<std::string> resultAllowed = resultFields;
    resultAllowed.insert(std::begin(mgrv::kWireResultOptionalFields), std::end(mgrv::kWireResultOptionalFields));
    int dispatches = 0, results = 0;
    for (const auto& line : readLines(QDir(out).filePath("wire.jsonl"))) {
        const Json o = Json::parse(line.toStdString()).value();
        std::set<std::string> keys;
        for (const auto& kv : o.asObject()) keys.insert(kv.first);
        if (o["event"].asString() == "dispatch") {
            ++dispatches;
            // MG-1128: the documented optional dispatch fields (the role label) may appear; nothing else.
            std::set<std::string> required = keys;
            for (const auto* f : mgrv::kWireDispatchOptionalFields) required.erase(f);
            QVERIFY2(required == dispatchFields, line.toUtf8().constData());
        } else if (o["event"].asString() == "result") {
            ++results;
            for (const auto& f : resultFields) QVERIFY2(keys.count(f), (f + " missing").c_str());
            for (const auto& k : keys) QVERIFY2(resultAllowed.count(k), (k + " is not documented").c_str());
        }
    }
    QVERIFY(dispatches >= 2);
    QCOMPARE(results, dispatches);
    // Kept songs (owner 2026-12-05): the final song as a type-1 SMF with its .mgproj and plan .mgl under
    // <songs-root>/<experiment>/<run-utc>/songs/<arm>/, listed in index.csv with its sha256; a second run gets its own
    // folder and leaves the first run's songs in place.
    const QString songsRoot = path("songs");
    QStringList rest = {"--work", path("work-local-songs"), "--provider", "local", "--local-url", "http://127.0.0.1:9/", "--mock", "yes",
                        "--songs-root", songsRoot, "--experiment", "rv-songs"};
    QCOMPARE(run(QStringList{"aisong", "--out", path("aisong-songs-1")} + rest), 0);
    const Json r1 = readJson(QDir(path("aisong-songs-1")).filePath("result.json"));
    QCOMPARE(r1["final"]["song_kept"].asBool(), true);
    const QString songs1 = QDir(songsRoot).filePath(QString::fromStdString(r1["final"]["songs_folder"].asString()));
    QVERIFY2(!QDir::isAbsolutePath(QString::fromStdString(r1["final"]["songs_folder"].asString())), "songs folder recorded relative");
    QFile mid(QDir(songs1).filePath("local/aisong_s1.mid"));
    QVERIFY2(mid.open(QIODevice::ReadOnly), qPrintable(mid.fileName()));
    const QByteArray bytes = mid.readAll();
    QVERIFY(bytes.startsWith("MThd") && bytes.at(9) == 1);  // format 1
    QVERIFY(QFileInfo::exists(QDir(songs1).filePath("local/aisong_s1.mgproj")));
    QVERIFY(QFileInfo::exists(QDir(songs1).filePath("local/aisong_s1.mgl")));
    const QString sha = QString::fromLatin1(QCryptographicHash::hash(bytes, QCryptographicHash::Sha256).toHex());
    const QStringList index = readLines(QDir(songs1).filePath("index.csv"));
    QVERIFY(index.size() >= 4 && index.front().startsWith("file,kind,experiment,arm,unit,seed,model,sha256"));
    QVERIFY2(index.filter("local/aisong_s1.mid,midi,rv-songs,local,aisong,1,").filter(sha).size() == 1, qPrintable(index.join('|')));
    // MG-3154: the origin of every file by column name; the local default model's slash is written as a hyphen.
    const QStringList columns = index.front().split(',');
    const std::map<QString, QString> origin = {
        {"experiment", "rv-songs"}, {"arm", "local"}, {"unit", "aisong"}, {"seed", "1"}, {"model", "qwen-qwen3.8-27b"}};
    for (qsizetype row = 1; row < index.size(); ++row) {
        const QStringList cells = index[row].split(',');
        QCOMPARE(cells.size(), columns.size());
        for (const auto& [name, value] : origin) QCOMPARE(cells.value(columns.indexOf(name)), value);
    }
    mid.close();
    const auto firstRun = filesBelow(songs1);
    QCOMPARE(firstRun.size(), qsizetype(4));  // .mid, .mgproj, .mgl, index.csv
    rest[rest.indexOf("--work") + 1] = path("work-local-songs-2");  // MG-4538: a used work folder is refused
    QCOMPARE(run(QStringList{"aisong", "--out", path("aisong-songs-2")} + rest), 0);
    const Json r2 = readJson(QDir(path("aisong-songs-2")).filePath("result.json"));
    QVERIFY(r2["final"]["songs_folder"].asString() != r1["final"]["songs_folder"].asString());
    QCOMPARE(QDir(QDir(songsRoot).filePath("rv-songs")).entryList(QDir::Dirs | QDir::NoDotAndDotDot).size(), 2);
    QVERIFY(QFileInfo::exists(mid.fileName()));
    // MG-3154: the first run's folder has the same files with the same bytes
    const auto afterSecondRun = filesBelow(songs1);
    QCOMPARE(afterSecondRun.keys(), firstRun.keys());
    for (auto it = firstRun.cbegin(); it != firstRun.cend(); ++it) QVERIFY2(!it.value().isEmpty() && afterSecondRun.value(it.key()) == it.value(), qPrintable(it.key()));
}

void TestRealValidationConnect::aisongPlanFailureIsRecordedNoFallback() {
    const QString out = path("aisong-planfail");
    const int code = run({"aisong", "--out", out, "--work", path("work-planfail"), "--provider", "claude", "--key-file", keyFile_,
                          "--spend-file", path("spend-planfail.jsonl"), "--mock", "yes", "--mock-script", "plan_fail"});
    QCOMPARE(code, 3);
    const Json r = readJson(QDir(out).filePath("result.json"));
    QCOMPARE(QString::fromStdString(r["plan"]["status"].asString()), QString("refused"));
    QCOMPARE(QString::fromStdString(r["plan"]["real_path"].asString()), QString("failed"));
    QCOMPARE(r["plan"]["offline_fallback_used"].asBool(), false);
    QVERIFY(!r["generation"].isObject());  // nothing was generated
    QCOMPARE(r["mock_adapter_calls"].asInt(), std::int64_t(2));  // first answer and exactly one repair turn
}

void TestRealValidationConnect::aisongCapRefusesBeforeSending() {
    // The shared spend file already holds charges just below the hard cap: the first request's worst case does not fit.
    const QString spend = path("spend-full.jsonl");
    QFile f(spend);
    QVERIFY(f.open(QIODevice::WriteOnly));
    f.write(R"({"event":"dispatch","id":"earlier#1","worst_usd":91.70})" "\n" R"({"event":"result","id":"earlier#1","charged_usd":91.70})" "\n");
    f.close();
    const QString out = path("aisong-cap");
    const int code = run({"aisong", "--out", out, "--work", path("work-cap"), "--provider", "claude", "--key-file", keyFile_, "--spend-file", spend,
                          "--mock", "yes"});
    QCOMPARE(code, 3);
    const Json r = readJson(QDir(out).filePath("result.json"));
    QCOMPARE(r["mock_adapter_calls"].asInt(), std::int64_t(0));
    QCOMPARE(r["wire_log_totals"]["dispatched"].asInt(), std::int64_t(0));
    QCOMPARE(QString::fromStdString(r["plan"]["real_path"].asString()), QString("failed"));
    QCOMPARE(readLines(spend).size(), 2);  // nothing was added to the spend file
}

void TestRealValidationConnect::aisongUnknownOutcomeNotResent() {
    // An earlier process dispatched the plan request and ended without a saved answer: the outcome is unknown.
    const QString cp = path("checkpoint-uncertain.jsonl");
    QFile f(cp);
    QVERIFY(f.open(QIODevice::WriteOnly));
    f.write(R"({"event":"practice_run","utc":"2026-12-02T00:00:00Z"})" "\n");  // MG-4538: begun by a practice run
    f.write(R"({"event":"dispatch","key":"single#1","utc":"2026-12-02T00:00:00Z"})" "\n");
    f.close();
    const QString out = path("aisong-uncertain");
    const int code = run({"aisong", "--out", out, "--work", path("work-uncertain"), "--provider", "claude", "--key-file", keyFile_, "--spend-file",
                          path("spend-uncertain.jsonl"), "--checkpoint", cp, "--mock", "yes"});
    QCOMPARE(code, 3);
    const Json r = readJson(QDir(out).filePath("result.json"));
    QCOMPARE(r["mock_adapter_calls"].asInt(), std::int64_t(0));
    QCOMPARE(r["checkpoint"]["uncertain_not_resent_this_process"].asInt(), std::int64_t(1));
    QCOMPARE(r["wire_log_totals"]["uncertain_not_resent"].asInt(), std::int64_t(1));
    QCOMPARE(QString::fromStdString(r["plan"]["real_path"].asString()), QString("failed"));
}

void TestRealValidationConnect::checkpointReplayRefusesChangedRequest() {
    // Fix (research audit gap 5): a saved checkpoint answer is served only to the request it answered (request hash).
    const QString cp = path("checkpoint-hash.jsonl");
    const QStringList base{"aisong", "--provider", "local", "--local-url", "http://127.0.0.1:9/", "--mock", "yes", "--checkpoint", cp};
    QCOMPARE(run(base + QStringList{"--out", path("cp-first"), "--work", path("work-cp-first")}), 0);
    const QStringList saved = readLines(cp);
    int answers = 0;
    for (const auto& line : saved) {
        const Json o = Json::parse(line.toStdString()).value();
        if (o["event"].asString() != "answer") continue;
        ++answers;
        QCOMPARE(o["request_hash"].asString().size(), std::size_t(64));  // every saved answer names its request
    }
    QVERIFY(answers >= 2);
    // Same requests again: every answer is replayed, nothing is sent.
    QCOMPARE(run(base + QStringList{"--out", path("cp-same"), "--work", path("work-cp-same")}), 0);
    const Json same = readJson(QDir(path("cp-same")).filePath("result.json"));
    QCOMPARE(same["mock_adapter_calls"].asInt(), std::int64_t(0));
    QCOMPARE(same["checkpoint"]["replayed_this_process"].asInt(), std::int64_t(answers));
    QCOMPARE(same["checkpoint"]["replay_refused_this_process"].asInt(), std::int64_t(0));
    // The first saved answer now claims a different request: it is refused, not served, and not resent.
    QStringList tampered;
    bool changed = false;
    for (const auto& line : saved) {
        Json o = Json::parse(line.toStdString()).value();
        if (!changed && o["event"].asString() == "answer") {
            o["request_hash"] = std::string(64, '0');
            changed = true;
        }
        tampered << QString::fromStdString(o.dump());
    }
    const QString cp2 = path("checkpoint-tampered.jsonl");
    QFile f(cp2);
    QVERIFY(f.open(QIODevice::WriteOnly));
    f.write((tampered.join('\n') + '\n').toUtf8());
    f.close();
    const QStringList base2{"aisong", "--provider", "local", "--local-url", "http://127.0.0.1:9/", "--mock", "yes", "--checkpoint", cp2};
    QCOMPARE(run(base2 + QStringList{"--out", path("cp-tampered"), "--work", path("work-cp-tampered")}), 3);
    const Json t = readJson(QDir(path("cp-tampered")).filePath("result.json"));
    QCOMPARE(t["mock_adapter_calls"].asInt(), std::int64_t(0));
    QCOMPARE(t["checkpoint"]["replay_refused_this_process"].asInt(), std::int64_t(1));
    QCOMPARE(t["wire_log_totals"]["replay_refused"].asInt(), std::int64_t(1));
    QCOMPARE(QString::fromStdString(t["plan"]["real_path"].asString()), QString("failed"));
    // A legacy answer without a request hash is refused the same way (unknown is not a match).
    QStringList legacy;
    for (const auto& line : saved) {
        Json o = Json::parse(line.toStdString()).value();
        auto obj = o.asObject();
        obj.erase("request_hash");
        legacy << QString::fromStdString(Json(obj).dump());
    }
    const QString cp3 = path("checkpoint-legacy.jsonl");
    QFile f3(cp3);
    QVERIFY(f3.open(QIODevice::WriteOnly));
    f3.write((legacy.join('\n') + '\n').toUtf8());
    f3.close();
    const QStringList base3{"aisong", "--provider", "local", "--local-url", "http://127.0.0.1:9/", "--mock", "yes", "--checkpoint", cp3};
    QCOMPARE(run(base3 + QStringList{"--out", path("cp-legacy"), "--work", path("work-cp-legacy")}), 3);
    const Json l = readJson(QDir(path("cp-legacy")).filePath("result.json"));
    QCOMPARE(l["mock_adapter_calls"].asInt(), std::int64_t(0));
    QCOMPARE(l["checkpoint"]["replay_refused_this_process"].asInt(), std::int64_t(1));
}

void TestRealValidationConnect::capIsClamped() {
    const QString out = path("aisong-clamp");
    const int code = run({"aisong", "--out", out, "--work", path("work-clamp"), "--provider", "claude", "--key-file", keyFile_, "--spend-file",
                          path("spend-clamp.jsonl"), "--cap", "1000", "--mock", "yes", "--mock-script", "plan_fail"});
    QCOMPARE(code, 3);
    const Json r = readJson(QDir(out).filePath("result.json"));
    QCOMPARE(r["cap_usd"].asDouble(), 91.711733);  // owner, 2026-12-03
}

// ---------------- chore C15: the Paper v2 plan shares on the MG-871 key ring (MOCK keys and MOCK adapter only) ----------------
void TestRealValidationConnect::shareFlagsRefusedWithoutSending() {
    const QString ledger = ringLedger("ring-flags", 200'000'000, 0);
    QVERIFY(!ledger.isEmpty());
    // The reserve is owner-only: no flag selects it.
    QStringList reserve = shareRun(ledger, path("share-reserve"));
    reserve[reserve.indexOf("research")] = "reserve";
    QCOMPARE(run(reserve), 2);
    QCOMPARE(run({"aisong", "--out", path("share-other"), "--work", path("share-other-w"), "--provider", "claude", "--share", "owner",
                  "--key-ring-ledger", ledger, "--mock", "yes"}),
             2);
    // A mock key-ring run must name its own ledger; --spend-file cannot redirect a share.
    QCOMPARE(run({"aisong", "--out", path("share-noledger"), "--work", path("share-noledger-w"), "--provider", "claude", "--share", "research",
                  "--mock", "yes"}),
             2);
    QCOMPARE(run(shareRun(ledger, path("share-spendfile")) + QStringList{"--spend-file", path("elsewhere.jsonl")}), 2);
    // A real (non-mock) Claude run without --share is refused before any chain exists: the album plan route is closed.
    // MG-1078: the authorization gate runs first, so the refusal is auth.missing (no --authorization record), exit 3,
    // written to authorization-refused.json; no wire log exists, nothing was sent.
    QCOMPARE(run({"aisong", "--out", path("share-none"), "--work", path("share-none-w"), "--provider", "claude", "--key-file", keyFile_,
                  "--checkpoint", path("share-none-cp.jsonl")}),
             3);
    const Json r = readJson(QDir(path("share-none")).filePath("authorization-refused.json"));
    QCOMPARE(QString::fromStdString(r["verdict"].asString()), QString("refused"));
    QVERIFY2(QString::fromStdString(r["code"].asString()) == QString("auth.missing"), r.dump().c_str());
    QVERIFY(!QFileInfo::exists(QDir(path("share-none")).filePath("wire.jsonl")));
}

void TestRealValidationConnect::shareCapRefusesBeforeSending() {
    const QString ledger = ringLedger("ring-cap", 200'000'000, 0);
    QVERIFY(!ledger.isEmpty());
    // The research share already holds 499.99 of its 500 USD (owner 2026-12-07, chore C32): the first request's worst
    // case does not fit.
    const QString share = QDir(QFileInfo(ledger).absolutePath()).filePath("r6-share-research.jsonl");
    QFile f(share);
    QVERIFY(f.open(QIODevice::WriteOnly));
    f.write(R"({"event":"dispatch","id":"earlier#1","worst_usd":499.99})" "\n" R"({"event":"result","id":"earlier#1","charged_usd":499.99})" "\n");
    f.close();
    const QString out = path("share-cap");
    QCOMPARE(run(shareRun(ledger, out) + QStringList{"--cap", "1000"}), 3);
    const Json r = readJson(QDir(out).filePath("result.json"));
    QCOMPARE(r["cap_usd"].asDouble(), 500.0);  // --cap is clamped to the research share (500 USD)
    QCOMPARE(r["mock_adapter_calls"].asInt(), std::int64_t(0));
    QCOMPARE(r["wire_log_totals"]["dispatched"].asInt(), std::int64_t(0));
    QCOMPARE(readLines(share).size(), 2);  // nothing was added to the share
    auto l = ai::loadKeyRingLedger(ledger.toStdString());
    QVERIFY(l.ok());
    QCOMPARE(l.value().combinedSpentMicros(), std::int64_t(0));
    QCOMPARE(l.value().combinedReservedMicros(), std::int64_t(0));  // the key ring's reservation was released
}

void TestRealValidationConnect::keyRingRolloverIsAnnouncedBeforeTheNextCall() {
    // k1 has 0.001 USD left: the first request's worst case rolls the ring over to k2, announced before the call.
    const QString ledger = ringLedger("ring-roll", 1'000'000, 999'000);
    QVERIFY(!ledger.isEmpty());
    const QString out = path("share-roll");
    QCOMPARE(run(shareRun(ledger, out)), 0);
    const Json r = readJson(QDir(out).filePath("result.json"));
    QCOMPARE(r["mock"].asBool(), true);
    QVERIFY(r["mock_adapter_calls"].asInt() >= 2);
    const QStringList wire = readLines(QDir(out).filePath("wire.jsonl"));
    QVERIFY(!wire.isEmpty());
    const Json first = Json::parse(wire.front().toStdString()).value();
    QCOMPARE(QString::fromStdString(first["event"].asString()), QString("key_ring"));  // before the first dispatch
    QCOMPARE(QString::fromStdString(first["kind"].asString()), QString("rollover"));
    const QString text = QString::fromStdString(first["text"].asString());
    QVERIFY2(text.contains("k1") && text.contains("k2") && !text.contains("sk-"), qPrintable(text));
    std::set<std::string> keys;
    for (const auto& kv : first.asObject()) keys.insert(kv.first);
    QVERIFY(keys == std::set<std::string>(std::begin(mgrv::kWireNoticeFields), std::end(mgrv::kWireNoticeFields)));
    int rollovers = 0;
    for (const auto& line : wire)
        if (Json::parse(line.toStdString()).value()["event"].asString() == "key_ring") ++rollovers;
    QCOMPARE(rollovers, 1);  // never a silent or repeated switch
    auto l = ai::loadKeyRingLedger(ledger.toStdString());
    QVERIFY(l.ok());
    QCOMPARE(QString::fromStdString(l.value().active), QString("k2"));
    QCOMPARE(l.value().rollovers.size(), std::size_t(1));
    QVERIFY(l.value().find("k2")->spentMicros > 0);
    QCOMPARE(l.value().find("k1")->spentMicros, std::int64_t(999'000));  // nothing charged to the key that could not cover it
    QCOMPARE(l.value().combinedReservedMicros(), std::int64_t(0));
}

void TestRealValidationConnect::spendTotalShowsOpeningBalanceOutsideTheCombinedCap() {
    const QString ledger = ringLedger("ring-total", 200'000'000, 0);
    QVERIFY(!ledger.isEmpty());
    const QString totals = path("spend-total-0.json");
    // Before any key-ring run: the worst-case seed applies and is shown, not yet recorded; spend-total writes nothing.
    QCOMPARE(run({"spend-total", "--key-ring-ledger", ledger, "--out", totals}), 0);
    Json t = readJson(totals);
    QVERIFY2(QString::fromStdString(t["lines"].asArray().front().asString()).startsWith("opening balance: 91.711733 USD (worst-case seed: Round 5 cap, spend file absent"),
             t.dump().c_str());
    QVERIFY(QString::fromStdString(t["lines"].asArray().front().asString()).contains("outside the combined cap"));
    QCOMPARE(t["opening_balance"]["recorded"].asBool(), false);
    const QString balance = QDir(QFileInfo(ledger).absolutePath()).filePath("r6-opening-balance.jsonl");
    QVERIFY(!QFileInfo::exists(balance));
    // The first key-ring run records the seed (one entry) and spends under the research share.
    QCOMPARE(run(shareRun(ledger, path("share-total-1"))), 0);
    QCOMPARE(readLines(balance).size(), 1);
    QCOMPARE(run({"spend-total", "--key-ring-ledger", ledger, "--out", totals}), 0);
    t = readJson(totals);
    QCOMPARE(t["opening_balance"]["recorded"].asBool(), true);
    QCOMPARE(t["opening_balance"]["entries"].asInt(), std::int64_t(1));
    QCOMPARE(t["opening_balance"]["amount_usd"].asDouble(), 91.711733);  // still recorded, on its own line
    QCOMPARE(t["opening_balance"]["counts_against_combined_cap"].asBool(), false);
    // Owner 2026-12-07 (chore C32): combined cap 1000 USD over the key ring only; shares 500 / 400 / 100 (reserve owner-only).
    QCOMPARE(t["combined"]["cap_usd"].asDouble(), 1000.0);
    QCOMPARE(t["combined"]["opening_balance_included"].asBool(), false);
    QVERIFY(!t["combined"].contains("opening_usd"));
    const double ring = t["key_ring"]["spent_usd"].asDouble() + t["key_ring"]["reserved_usd"].asDouble();
    QVERIFY(ring > 0.0);
    QCOMPARE(t["combined"]["total_usd"].asDouble(), ring);  // the opening balance is not added
    QCOMPARE(t["combined"]["hard_stop"].asString(), std::string("2026-12-12 23:59 EST"));
    QVERIFY(t["shares"]["research"]["spent_usd"].asDouble() > 0.0);
    QCOMPARE(t["shares"]["research"]["reserved_usd"].asDouble(), 0.0);
    QCOMPARE(t["shares"]["research"]["cap_usd"].asDouble(), 500.0);
    QCOMPARE(t["shares"]["engineering"]["cap_usd"].asDouble(), 400.0);
    QCOMPARE(t["shares"]["reserve"]["cap_usd"].asDouble(), 100.0);
    QCOMPARE(t["shares"]["reserve"]["selectable"].asBool(), false);
    QCOMPARE(mgrv::kShareResearchUsd + mgrv::kShareEngineeringUsd + mgrv::kShareReserveUsd, 1000.0);  // the shares fill the cap exactly
    const std::string all = t.dump();
    QVERIFY(all.find("sk-") == std::string::npos && all.find("keyring-ledger.json") == std::string::npos);  // no key text, no path
    // An owner-measured figure replaces the seed only by an appended entry. However large, it never refuses a request:
    // the opening balance is outside the combined cap.
    QFile f(balance);
    QVERIFY(f.open(QIODevice::Append | QIODevice::Text));
    f.write(R"J({"amount_usd":999.9,"source":"owner 2026-12-07 (test fixture quote)","date":"2026-12-07","note":"measured"})J" "\n");
    f.close();
    QCOMPARE(run({"spend-total", "--key-ring-ledger", ledger, "--out", totals}), 0);
    t = readJson(totals);
    QCOMPARE(t["opening_balance"]["entries"].asInt(), std::int64_t(2));
    QVERIFY(QString::fromStdString(t["lines"].asArray().front().asString()).startsWith("opening balance: 999.900000 USD (owner 2026-12-07"));
    QVERIFY(t["combined"]["total_usd"].asDouble() < 1.0);  // still the key ring only
    const QString out = path("share-total-2");
    QCOMPARE(run(shareRun(ledger, out)), 0);
    QVERIFY(readJson(QDir(out).filePath("result.json"))["mock_adapter_calls"].asInt() >= 1);
    // A later entry may not reuse the seed text (a replacement quotes the owner): the file is then refused.
    QVERIFY(f.open(QIODevice::Append | QIODevice::Text));
    f.write(R"({"amount_usd":0,"source":"worst-case seed: Round 5 cap, spend file absent","date":"2026-12-08","note":"x"})" "\n");
    f.close();
    QCOMPARE(run({"spend-total", "--key-ring-ledger", ledger, "--out", totals}), 3);
    QCOMPARE(run(shareRun(ledger, path("share-total-3"))), 3);
}

void TestRealValidationConnect::engineeringShareCapRefusesBeforeSending() {
    const QString ledger = ringLedger("ring-eng", 200'000'000, 0);
    QVERIFY(!ledger.isEmpty());
    // The engineering share holds 399.99 of its 400 USD (owner 2026-12-07, chore C32).
    const QString share = QDir(QFileInfo(ledger).absolutePath()).filePath("r6-share-engineering.jsonl");
    QFile f(share);
    QVERIFY(f.open(QIODevice::WriteOnly));
    f.write(R"({"event":"dispatch","id":"earlier#1","worst_usd":399.99})" "\n" R"({"event":"result","id":"earlier#1","charged_usd":399.99})" "\n");
    f.close();
    QStringList args = shareRun(ledger, path("share-eng"));
    args[args.indexOf("research")] = "engineering";
    QCOMPARE(run(args + QStringList{"--cap", "1000"}), 3);
    const Json r = readJson(QDir(path("share-eng")).filePath("result.json"));
    QCOMPARE(r["cap_usd"].asDouble(), 400.0);  // --cap is clamped to the engineering share
    QCOMPARE(r["mock_adapter_calls"].asInt(), std::int64_t(0));
    QCOMPARE(r["wire_log_totals"]["dispatched"].asInt(), std::int64_t(0));
    QCOMPARE(readLines(share).size(), 2);
    // The research share is separate: 0 spent there, so a research run still goes ahead on the same ring.
    QCOMPARE(run(shareRun(ledger, path("share-eng-research"))), 0);
}

void TestRealValidationConnect::combinedCapCountsTheKeyRingOnly() {
    // k1 (owner-override cap) holds 999.99 USD of ring spend; k2 has its full 200 USD. The combined cap of 1000 USD over
    // the ring refuses the next request before sending although k2 could cover it.
    QDir().mkpath(path("ring-combined"));
    ai::KeyRingLedger l;
    QVERIFY(ai::addKey(l, "k1", 999'995'000, true).ok());
    QVERIFY(ai::addKey(l, "k2").ok());
    for (auto& k : l.keys) k.terms = ai::KeyTerms{"2026-11-01", "test fixture terms", "2026-12-01T00:00:00.000Z"};  // MG-3528
    l.keys[0].spentMicros = 999'990'000;
    QCOMPARE(l.combinedCapMicros, std::int64_t(1'000'000'000));
    const QString ledger = QDir(path("ring-combined")).filePath("keyring-ledger.json");
    QVERIFY(ai::saveKeyRingLedger(ledger.toStdString(), l).ok());
    const QString out = path("share-combined");
    QCOMPARE(run(shareRun(ledger, out)), 3);
    const Json r = readJson(QDir(out).filePath("result.json"));
    QCOMPARE(r["mock_adapter_calls"].asInt(), std::int64_t(0));
    QCOMPARE(r["wire_log_totals"]["dispatched"].asInt(), std::int64_t(0));
    auto after = ai::loadKeyRingLedger(ledger.toStdString());
    QVERIFY(after.ok());
    QVERIFY(!after.value().rollovers.empty());
    QCOMPARE(QString::fromStdString(ai::rolloverReasonName(after.value().rollovers.back().reason)), QString("combined_cap"));
    QCOMPARE(after.value().combinedReservedMicros(), std::int64_t(0));
    // With 900 USD of ring spend instead, the same run goes ahead: the 91.711733 USD opening balance is not added.
    l.keys[0].spentMicros = 900'000'000;
    QVERIFY(ai::saveKeyRingLedger(ledger.toStdString(), l).ok());
    QCOMPARE(run(shareRun(ledger, path("share-combined-ok"))), 0);
    // A ledger saved under the 2026-12-05 default (491.711733 USD) loads with the new cap.
    ai::KeyRingLedger legacy;
    QVERIFY(ai::addKey(legacy, "k1").ok());
    Json j = ai::ledgerToJson(legacy);
    j["combined_cap_micros"] = Json(std::int64_t(491'711'733));
    auto migrated = ai::ledgerFromJson(j);
    QVERIFY(migrated.ok());
    QCOMPARE(migrated.value().combinedCapMicros, std::int64_t(1'000'000'000));
}

void TestRealValidationConnect::preflightProbeStopsBeforeDispatch() {
    // A planted TEST vault entry (unique MidiGenesis/test/ prefix, MOCK key) and a mock ledger; never the production
    // prefix, never a real key, no network.
    const QString ledger = ringLedger("ring-preflight", 200'000'000, 0);
    QVERIFY(!ledger.isEmpty());
    const QString prefix = QStringLiteral("MidiGenesis/test/c27-") + QString::number(QDateTime::currentMSecsSinceEpoch()) + QStringLiteral("/ring/");
    const std::string mockKey = "sk-ant-mock-c27-" + std::string(28, '7') + "WXYZ";
    const auto store = mgrv::testing::practiceCredentialStore();
    const QString target = prefix + QStringLiteral("k1");
    const auto cleanUp = qScopeGuard([&] { (void)store->remove(target); });  // also after a failed check (MG-4741)
    QVERIFY(store->write(target, QString::fromStdString(mockKey)).ok());
    {  // MG-5221: a fault of the store is named as one, not as used-up keys
        const auto back = store->read(target);
        QVERIFY2(back.has_value(), "the credential store of the test did not give back the mock key it has just stored");
        QVERIFY2(*back == QString::fromStdString(mockKey), "the credential store of the test gave back another text than the mock key it has just stored");
    }
    const QString out = path("preflight");
    const QStringList base{"aisong", "--preflight", "yes", "--provider", "claude", "--share", "research", "--key-ring-ledger", ledger, "--mock", "yes",
                           "--vault-prefix", prefix};
    const int code = run(base + QStringList{"--out", out, "--now-utc", "2026-12-13T04:58:59.999Z"});
    QVERIFY(code == 0 || code == 3);
    QCOMPARE(code, 0);
    Json r = readJson(QDir(out).filePath("result.json"));
    QCOMPARE(QString::fromStdString(r["verdict"].asString()), QString("ready"));
    QCOMPARE(r["key_loaded"].asBool(), true);
    QCOMPARE(QString::fromStdString(r["active_label"].asString()), QString("k1"));
    QCOMPARE(QString::fromStdString(r["key_masked"].asString()), QString("...WXYZ"));
    QCOMPARE(r["wire_log_totals"]["dispatched"].asInt(), std::int64_t(0));
    QCOMPARE(r["mock_adapter_calls"].asInt(), std::int64_t(0));
    QCOMPARE(r["stopped_before_dispatch"].asBool(), true);
    QVERIFY(QFileInfo::exists(QDir(QFileInfo(ledger).absolutePath()).filePath("r6-opening-balance.jsonl")));  // seeded
    // MG-4882: with the check value of another key the run is blocked, and that key's tail is not shown.
    auto marked = ai::loadKeyRingLedger(ledger.toStdString());
    QVERIFY(marked.ok());
    marked.value().find("k1")->mark = ai::makeKeyMark("sk-ant-mock-FAKE-another-ring-0123456789abcdef");
    QVERIFY(ai::saveKeyRingLedger(ledger.toStdString(), marked.value()).ok());
    const QString foreign = path("preflight-other-key");
    QCOMPARE(run(base + QStringList{"--out", foreign, "--now-utc", "2026-12-13T04:58:59.999Z"}), 3);
    const Json rf = readJson(QDir(foreign).filePath("result.json"));
    QVERIFY2(rf["blocked"].dump().find("keyring.other_key") != std::string::npos, rf.dump().c_str());
    QCOMPARE(rf["key_loaded"].asBool(), false);
    QVERIFY(rf["key_masked"].asString().empty());
    marked.value().find("k1")->mark = ai::makeKeyMark(mockKey);
    QVERIFY(ai::saveKeyRingLedger(ledger.toStdString(), marked.value()).ok());
    QCOMPARE(run(base + QStringList{"--out", path("preflight-own-key"), "--now-utc", "2026-12-13T04:58:59.999Z"}), 0);
    // Just after the hard stop: blocked with the named diagnostic, still nothing sent.
    const QString late = path("preflight-late");
    QCOMPARE(run(base + QStringList{"--out", late, "--now-utc", "2026-12-13T04:59:00.000Z"}), 3);
    const Json rl = readJson(QDir(late).filePath("result.json"));
    QCOMPARE(rl["hard_stop_reached"].asBool(), true);
    QVERIFY2(rl.dump().find("keyring.hard_stop") != std::string::npos, rl.dump().c_str());
    QCOMPARE(rl["wire_log_totals"]["dispatched"].asInt(), std::int64_t(0));
    // A mock probe never reads a non-test vault prefix.
    QCOMPARE(run({"aisong", "--preflight", "yes", "--share", "research", "--key-ring-ledger", ledger, "--mock", "yes", "--out", path("preflight-bad"),
                  "--vault-prefix", QString::fromLatin1(qt::kKeyRingCredentialPrefix)}),
             2);
    QVERIFY(store->remove(target).ok());
    QVERIFY(!store->read(target).has_value());
    // No key material in any output: result files, the ledger, the balance file and the share file.
    std::string scanned;
    for (const QString& f : {QDir(out).filePath("result.json"), QDir(late).filePath("result.json"), ledger,
                             QDir(QFileInfo(ledger).absolutePath()).filePath("r6-opening-balance.jsonl")}) {
        QFile x(f);
        if (x.open(QIODevice::ReadOnly)) scanned += x.readAll().toStdString();
    }
    for (std::size_t i = 0; i + 8 <= mockKey.size(); ++i) QVERIFY2(scanned.find(mockKey.substr(i, 8)) == std::string::npos, "planted key text found");
    // spend-total afterwards: research 0 spent and 0 reserved; the ring 0 spent and 0 reserved.
    const QString totals = path("preflight-total.json");
    QCOMPARE(run({"spend-total", "--key-ring-ledger", ledger, "--out", totals}), 0);
    const Json t = readJson(totals);
    QCOMPARE(t["shares"]["research"]["spent_usd"].asDouble(), 0.0);
    QCOMPARE(t["shares"]["research"]["reserved_usd"].asDouble(), 0.0);
    QCOMPARE(t["key_ring"]["spent_usd"].asDouble(), 0.0);
    QCOMPARE(t["key_ring"]["reserved_usd"].asDouble(), 0.0);
}

// ---------------- chore C33: dry run, strict options, aisong seed/brief id/hints, keep-copy (MOCKS ONLY) ----------------
void TestRealValidationConnect::c33DryRunPricesWithoutSending() {
    const QString repo = miniRepo();
    QVERIFY(!repo.isEmpty());
    const QString ledger = ringLedger("ring-c33-dry", 200'000'000, 0);
    QVERIFY(!ledger.isEmpty());
    const QString balance = QDir(QFileInfo(ledger).absolutePath()).filePath("r6-opening-balance.jsonl");
    const QString out = path("c33-bench-dry");
    const QStringList bench{"bench", "--provider", "claude", "--arms", "claude-direct-mgl,claude-tools", "--seeds", "7,8", "--repo", repo,
                            "--share", "research", "--key-ring-ledger", ledger, "--mock", "yes", "--songs-root", path("c33-dry-songs"), "--dry-run", "yes",
                            "--now-utc", kMockNowUtc};
    QCOMPARE(run(bench + QStringList{"--out", out}), 0);
    const Json d = readJson(QDir(out).filePath("dry-run.json"));
    QCOMPARE(QString::fromStdString(d["schema"].asString()), QString("mg.real.dry_run/1"));
    QCOMPARE(QString::fromStdString(d["verdict"].asString()), QString("accepted"));
    QCOMPARE(d["sent"].asInt(), std::int64_t(0));
    QCOMPARE(d["cells"].asArray().size(), std::size_t(8));  // 2 prompts x 2 seeds x 2 arms
    double sum = 0;
    for (const auto& c : d["cells"].asArray()) {
        sum += c["worst_usd"].asDouble();
        const bool tools = c["arm"].asString() == "claude-tools";
        QCOMPARE(c["requests"].asInt(), std::int64_t(tools ? 3 * 6 : 3));  // (1 + repairs 2) x tool iterations 6
        // the wire guard's formula at Opus 5.5 prices (input 4, cache write 5, output 20 USD per MTok), growing by the
        // earlier answer (8192) and one returned message (4096) per earlier request
        double expect = 0;
        for (int j = 0; j < c["requests"].asInt(); ++j)
            expect += (static_cast<double>(c["first_input_tokens"].asInt() + j * (8192 + 4096)) * 5.0 + 8192.0 * 20.0) / 1e6;
        QVERIFY2(std::abs(c["worst_usd"].asDouble() - expect) < 1e-9, c.dump().c_str());
    }
    QVERIFY(std::abs(d["run_worst_usd"].asDouble() - sum) < 1e-9);
    QCOMPARE(d["caps"]["cap_usd"].asDouble(), 500.0);
    QCOMPARE(d["caps"]["combined_cap_usd"].asDouble(), 1000.0);
    // Nothing was sent or charged: no wire log, no cells, no result, no songs, no seeded opening balance, ledger untouched.
    for (const char* f : {"wire.jsonl", "cells.jsonl", "result.json"}) QVERIFY2(!QFileInfo::exists(QDir(out).filePath(f)), f);
    QVERIFY(!QFileInfo::exists(path("c33-dry-songs")));
    QVERIFY(!QFileInfo::exists(balance));
    auto l = ai::loadKeyRingLedger(ledger.toStdString());
    QVERIFY(l.ok());
    QCOMPARE(l.value().combinedSpentMicros() + l.value().combinedReservedMicros(), std::int64_t(0));
    // The price table refuses an unknown model id (exit 3, nothing sent).
    const QString unknown = path("c33-bench-dry-unknown");
    QCOMPARE(run(bench + QStringList{"--out", unknown, "--model", "claude-unknown-9"}), 3);
    const Json du = readJson(QDir(unknown).filePath("dry-run.json"));
    QCOMPARE(QString::fromStdString(du["verdict"].asString()), QString("refused"));
    QVERIFY2(du["reasons"].dump().find("price table refuses an unknown model id") != std::string::npos, du.dump().c_str());
    QCOMPARE(du["run_worst_usd"].asDouble(), 0.0);
    // A run whose worst case does not fit the share's room is refused.
    const QString shareFile = QDir(QFileInfo(ledger).absolutePath()).filePath("r6-share-research.jsonl");
    QFile sf(shareFile);
    QVERIFY(sf.open(QIODevice::WriteOnly));
    sf.write(R"({"event":"dispatch","id":"earlier#1","worst_usd":499.99})" "\n" R"({"event":"result","id":"earlier#1","charged_usd":499.99})" "\n");
    sf.close();
    QCOMPARE(run(bench + QStringList{"--out", path("c33-bench-dry-full")}), 3);
    QCOMPARE(readLines(shareFile).size(), 2);
    QFile::remove(shareFile);
    // A real (non-mock) Claude dry run without --share is refused, and reads no key (none is given).
    QCOMPARE(run({"bench", "--out", path("c33-bench-dry-noshare"), "--provider", "claude", "--arms", "claude-direct-mgl", "--repo", repo, "--dry-run", "yes"}), 3);
    QVERIFY(readJson(QDir(path("c33-bench-dry-noshare")).filePath("dry-run.json"))["reasons"].dump().find("--share") != std::string::npos);
    // A local model costs nothing.
    QCOMPARE(run({"bench", "--out", path("c33-bench-dry-local"), "--provider", "local", "--arms", "local-llm", "--repo", repo, "--dry-run", "yes"}), 0);
    QCOMPARE(readJson(QDir(path("c33-bench-dry-local")).filePath("dry-run.json"))["run_worst_usd"].asDouble(), 0.0);
    // aisong: the plan requests (first + one continuation, MG-1128, + one repair) and the session's at most 32
    // coordinator calls; no --work needed.
    const QString aout = path("c33-aisong-dry");
    QCOMPARE(run({"aisong", "--out", aout, "--provider", "claude", "--share", "research", "--key-ring-ledger", ledger, "--mock", "yes", "--repo", repo,
                  "--seed", "5", "--brief-id", "P002", "--hints", "yes", "--dry-run", "yes", "--now-utc", kMockNowUtc}),
             0);
    const Json ad = readJson(QDir(aout).filePath("dry-run.json"));
    QCOMPARE(QString::fromStdString(ad["verdict"].asString()), QString("accepted"));
    QCOMPARE(ad["cells"].asArray().size(), std::size_t(2));
    QCOMPARE(QString::fromStdString(ad["cells"].asArray()[0]["cell"].asString()), QString("P002|s5|plan"));
    QCOMPARE(ad["cells"].asArray()[0]["requests"].asInt(), std::int64_t(3));
    QCOMPARE(ad["cells"].asArray()[1]["requests"].asInt(), std::int64_t(32));
    QVERIFY(std::abs(ad["run_worst_usd"].asDouble() - ad["cells"].asArray()[0]["worst_usd"].asDouble() - ad["cells"].asArray()[1]["worst_usd"].asDouble()) < 1e-9);
    QVERIFY(ad["run_worst_usd"].asDouble() > 0.0);
    QVERIFY(!QFileInfo::exists(QDir(aout).filePath("wire.jsonl")) && !QFileInfo::exists(QDir(aout).filePath("result.json")));
    QVERIFY(!QFileInfo::exists(balance));
}

void TestRealValidationConnect::c33StrictOptionsRefused() {
    const QString repo = miniRepo();
    const QStringList bench{"bench", "--out", path("c33-strict-b"), "--provider", "claude", "--arms", "claude-direct-mgl", "--repo", repo,
                            "--key-file", keyFile_, "--spend-file", path("c33-strict-spend.jsonl"), "--mock", "yes"};
    QCOMPARE(run(bench + QStringList{"--dry-run", "maybe"}), 2);
    QCOMPARE(run(bench + QStringList{"--effort", "turbo"}), 2);
    QCOMPARE(run(bench + QStringList{"--effort", "Medium"}), 2);  // no case folding
    QCOMPARE(run(bench + QStringList{"--keep-copy", ""}), 2);
    QCOMPARE(run({"bench", "--out", path("c33-strict-l"), "--provider", "local", "--arms", "local-llm", "--repo", repo, "--effort", "medium", "--dry-run", "yes"}), 2);
    const QStringList ais{"aisong", "--out", path("c33-strict-a"), "--provider", "local", "--local-url", "http://127.0.0.1:9/", "--mock", "yes",
                          "--repo", repo, "--dry-run", "yes"};
    for (const char* seed : {"-1", "abc", "1.5", "", "9007199254740992", "+3"}) QCOMPARE(run(ais + QStringList{"--seed", seed}), 2);
    QCOMPARE(run(ais + QStringList{"--seed", "9007199254740991"}), 0);
    for (const char* id : {"a b", "", "-x", "P/1", "x,y"}) QCOMPARE(run(ais + QStringList{"--brief-id", id}), 2);
    QCOMPARE(run(ais + QStringList{"--brief-id", "P999"}), 2);                         // not in the tuning set
    QCOMPARE(run(ais + QStringList{"--brief-id", "P999", "--brief", "My own brief"}), 0);  // a label for one's own brief
    QCOMPARE(run(ais + QStringList{"--hints", "maybe", "--brief-id", "P001"}), 2);
    QCOMPARE(run(ais + QStringList{"--hints", "yes"}), 2);                              // hints need a tuning-set prompt
    QCOMPARE(run(ais + QStringList{"--hints", "yes", "--brief-id", "P001", "--brief", "x"}), 2);
    QCOMPARE(run(ais + QStringList{"--keep-copy", ""}), 2);
    QStringList badDry = ais;
    badDry[badDry.indexOf("--dry-run") + 1] = "1";
    QCOMPARE(run(badDry), 2);
    QVERIFY(!QFileInfo::exists(QDir(path("c33-strict-b")).filePath("wire.jsonl")));
}

void TestRealValidationConnect::c33AisongSeedBriefIdAndHints() {
    const QString repo = miniRepo();
    const QString songsRoot = path("c33-songs");
    const QString out = path("c33-aisong-seed");
    QCOMPARE(run({"aisong", "--out", out, "--work", path("c33-aisong-seed-w"), "--provider", "local", "--local-url", "http://127.0.0.1:9/", "--mock", "yes",
                  "--repo", repo, "--seed", "5", "--brief-id", "P002", "--hints", "yes", "--songs-root", songsRoot, "--experiment", "c33"}),
             0);
    const Json r = readJson(QDir(out).filePath("result.json"));
    QCOMPARE(r["seed"].asInt(), std::int64_t(5));
    QCOMPARE(QString::fromStdString(r["brief"]["id"].asString()), QString("P002"));
    QCOMPARE(QString::fromStdString(r["brief"]["prompt"].asString()), QString("Bright pop chorus energy in G major with a punchy bass"));
    QCOMPARE(r["brief"]["hints"]["tempo"].asDouble(), 112.0);
    bool popProfile = false;  // a genre hint only when it is a known genre profile (the brief's rule)
    for (const auto& g : gen::genrePresets()) popProfile = popProfile || QString::fromStdString(g.id).compare("pop", Qt::CaseInsensitive) == 0;
    QCOMPARE(r["brief"]["hints"].contains("genre"), popProfile);
    const QString songs = QDir(songsRoot).filePath(QString::fromStdString(r["final"]["songs_folder"].asString()));
    QVERIFY2(QFileInfo::exists(QDir(songs).filePath("local/P002_s5.mid")), qPrintable(songs));  // the brief id names the kept song
    QVERIFY(readLines(QDir(songs).filePath("index.csv")).filter("local/P002_s5.mid,midi,c33,local,P002,5,").size() == 1);
    // Without the new flags: the brief, seed and kept name are unchanged (seed 1, "aisong", no id, no hints, no seed key).
    const QString plain = path("c33-aisong-plain");
    QCOMPARE(run({"aisong", "--out", plain, "--work", path("c33-aisong-plain-w"), "--provider", "local", "--local-url", "http://127.0.0.1:9/", "--mock", "yes",
                  "--songs-root", songsRoot, "--experiment", "c33-plain"}),
             0);
    const Json p = readJson(QDir(plain).filePath("result.json"));
    QVERIFY(!p.contains("seed") && !p["brief"].contains("id") && !p["brief"].contains("hints"));
    QCOMPARE(QString::fromStdString(p["brief"]["prompt"].asString()),
             QString("A short, bright pop song with a warm bass line, a simple drum groove and a singable melody."));
    const QString plainSongs = QDir(songsRoot).filePath(QString::fromStdString(p["final"]["songs_folder"].asString()));
    QVERIFY(QFileInfo::exists(QDir(plainSongs).filePath("local/aisong_s1.mid")));
    // --seed 1 given explicitly makes the same song as the default (the default seed is 1).
    const QString one = path("c33-aisong-one");
    QCOMPARE(run({"aisong", "--out", one, "--work", path("c33-aisong-one-w"), "--provider", "local", "--local-url", "http://127.0.0.1:9/", "--mock", "yes",
                  "--songs-root", songsRoot, "--experiment", "c33-one", "--seed", "1"}),
             0);
    const Json o = readJson(QDir(one).filePath("result.json"));
    QCOMPARE(o["final"]["score_hash"].asString(), p["final"]["score_hash"].asString());
}

void TestRealValidationConnect::c33KeepCopyCopiesAndVerifies() {
    const QString repo = miniRepo();
    const QString ledger = ringLedger("ring-c33-copy", 200'000'000, 0);
    QVERIFY(!ledger.isEmpty());
    const QString copy = path("c33-copy");
    const QString out = path("c33-bench-copy");
    // bench, mock adapter, 2 prompts x 2 seeds (k = 2 D candidates per prompt), effort medium
    QCOMPARE(run({"bench", "--out", out, "--provider", "claude", "--arms", "claude-direct-mgl", "--seeds", "7,8", "--repo", repo, "--share", "research",
                  "--key-ring-ledger", ledger, "--mock", "yes", "--effort", "medium", "--a4", "no", "--songs-root", path("c33-copy-songs"), "--keep-copy", copy,
                  "--now-utc", kMockNowUtc}),
             0);
    const Json r = readJson(QDir(out).filePath("result.json"));
    QCOMPARE(r["mock"].asBool(), true);
    QCOMPARE(QString::fromStdString(r["budget"]["effort"].asString()), QString("medium"));
    QCOMPARE(r["cells_run_this_process"].asInt(), std::int64_t(4));
    const Json k = readJson(QDir(out).filePath("keep-copy.json"));
    QVERIFY2(k["verified"].asBool(), k.dump().c_str());
    QCOMPARE(k["copied"].asInt(), std::int64_t(4));
    QCOMPARE(k["verify"]["checked"].asInt(), std::int64_t(4));
    const QStringList index = readLines(QDir(copy).filePath("index.csv"));
    QCOMPARE(index.size(), 5);
    QCOMPARE(index.front(), QString("path,sha256,brief_id,arm,engine_seed,d_candidate,model_id,cost_usd,plan_path,plan_sha256"));
    std::set<QString> candidates;
    for (int i = 1; i < index.size(); ++i) {
        const QStringList c = index[i].split(',');
        QCOMPARE(c.size(), 10);
        QCOMPARE(c[3], QString("claude-direct-mgl"));
        QCOMPARE(c[5], QString(c[4] == "7" ? "1" : "2"));  // the candidate number follows --seeds
        candidates.insert(c[2] + "#" + c[5]);
        QVERIFY(c[7].toDouble() > 0.0);
        QCOMPARE(c[6], QString("claude-opus-5-5"));
        QFile mid(QDir(copy).filePath(c[0]));
        QVERIFY(mid.open(QIODevice::ReadOnly));
        const QByteArray bytes = mid.readAll();
        QVERIFY(bytes.startsWith("MThd"));
        QCOMPARE(QString::fromStdString(sha256Hex(std::string(bytes.constData(), static_cast<std::size_t>(bytes.size())))), c[1]);
        QCOMPARE(QFileInfo(c[8]).path(), QFileInfo(c[0]).path());  // the plan beside the song
        QVERIFY(QFileInfo::exists(QDir(copy).filePath(c[8])));
    }
    QCOMPARE(candidates.size(), std::size_t(4));  // every D candidate of every prompt is copied
    // Only songs, plans and the index; no key material, no transcript.
    QDirIterator it(copy, QDir::Files, QDirIterator::Subdirectories);
    while (it.hasNext()) {
        const QString f = it.next();
        QVERIFY2(f.endsWith(".mid") || f.endsWith(".mgl") || f.endsWith("index.csv"), qPrintable(f));
        QFile x(f);
        QVERIFY(x.open(QIODevice::ReadOnly));
        const QByteArray t = x.readAll();
        QVERIFY2(!t.contains("sk-ant") && !t.contains("\"role\""), qPrintable(f));
    }
    // aisong (Claude mock adapter, legacy mock spend file): one song, its charge as cost, verified against result.json.
    const QString acopy = path("c33-copy-aisong");
    const QString aout = path("c33-aisong-copy");
    QCOMPARE(run({"aisong", "--out", aout, "--work", path("c33-aisong-copy-w"), "--provider", "claude", "--key-file", keyFile_, "--spend-file",
                  path("c33-copy-spend.jsonl"), "--mock", "yes", "--songs-root", path("c33-copy-songs"), "--keep-copy", acopy}),
             0);
    const Json ak = readJson(QDir(aout).filePath("keep-copy.json"));
    QVERIFY2(ak["verified"].asBool(), ak.dump().c_str());
    const QStringList aindex = readLines(QDir(acopy).filePath("index.csv"));
    QCOMPARE(aindex.size(), 2);
    const QStringList ac = aindex[1].split(',');
    QCOMPARE(ac[2], QString("aisong"));
    QCOMPARE(ac[3], QString("claude"));
    QCOMPARE(ac[4], QString("1"));
    QVERIFY(ac[5].isEmpty());
    QVERIFY(ac[7].toDouble() > 0.0);
    QFile aidx(QDir(acopy).filePath("index.csv"));
    QVERIFY(aidx.open(QIODevice::ReadOnly));
    QVERIFY(!aidx.readAll().contains(fakeKey().toUtf8()));  // the fake key of the mock key file is nowhere in the copy
    // A copy that cannot be written fails the run's copy step (exit 4), never silently.
    QFile blocker(path("c33-copy-blocker"));
    QVERIFY(blocker.open(QIODevice::WriteOnly));
    blocker.close();
    QCOMPARE(run({"aisong", "--out", path("c33-aisong-copy-bad"), "--work", path("c33-aisong-copy-bad-w"), "--provider", "local", "--local-url",
                  "http://127.0.0.1:9/", "--mock", "yes", "--songs-root", path("c33-copy-songs"), "--keep-copy", path("c33-copy-blocker")}),
             4);
    QCOMPARE(readJson(QDir(path("c33-aisong-copy-bad")).filePath("keep-copy.json"))["verified"].asBool(), false);
}

MG_QTEST_GUILESS_MAIN(test_real_validation_connect, TestRealValidationConnect)
#include "test_real_validation_connect.moc"
