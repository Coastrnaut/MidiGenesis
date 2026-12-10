// MG-607 real provider connect check: the harness commands `connect` and `aisong` of the real_validation developer tool,
// driven in process with MOCKS ONLY. The Claude model list is a scripted MOCK transport, the provider adapter is a
// scripted MOCK installed through the provider factory's test seam, and the local server is a scripted LOOPBACK MOCK
// (tests/support/mock_http_server.h) on a random 127.0.0.1 port - never port 1234 and never the Claude API. The test
// credential goes to a unique test-scoped Windows Credential Manager target and must be gone afterwards. Every result
// of these runs is labelled mock; none is a real model result.
#include "mg_test_main.h"
#include <QCryptographicHash>
#include <QDateTime>
#include <QFileInfo>
#include <QDir>
#include <QDirIterator>
#include <QFile>
#include <QRegularExpression>
#include <QTemporaryDir>
#include <QtTest>

#include <iterator>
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
}  // namespace

class TestRealValidationConnect : public QObject {
    Q_OBJECT
private slots:
    void initTestCase();
    void connectSelectsNewestOpusAndDeletesTestCredential();
    void connectHonoursPinnedModel();
    void connectBlockedWithoutKeyFile();
    void aisongClaudeMockEndToEnd();
    void aisongLocalMockEndToEnd();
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
    void shareReserveSelectableWithItsOwnCap();
    void combinedCapCountsTheKeyRingOnly();
    void preflightProbeStopsBeforeDispatch();
    void c33DryRunPricesWithoutSending();
    void c33StrictOptionsRefused();
    void c33AisongSeedBriefIdAndHints();
    void c33KeepCopyCopiesAndVerifies();
    void reserveRoleFlags();
    void reserveSessionOutputTokens();
    void reserveSessionOutputTokensDefaultsIdentity();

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
        return {"aisong", "--out", out, "--work", out + "-work", "--provider", "claude", "--share", "research", "--key-ring-ledger", ledger, "--mock", "yes"};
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
    QVERIFY(!qt::WindowsCredentialStore().read(target).has_value());  // a fresh store agrees: nothing left behind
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
            QVERIFY2(keys == dispatchFields, line.toUtf8().constData());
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
    QCOMPARE(run(QStringList{"aisong", "--out", path("aisong-songs-2")} + rest), 0);
    const Json r2 = readJson(QDir(path("aisong-songs-2")).filePath("result.json"));
    QVERIFY(r2["final"]["songs_folder"].asString() != r1["final"]["songs_folder"].asString());
    QCOMPARE(QDir(QDir(songsRoot).filePath("rv-songs")).entryList(QDir::Dirs | QDir::NoDotAndDotDot).size(), 2);
    QVERIFY(QFileInfo::exists(mid.fileName()));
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

// ---------------- chore C15: Round 6 shares on the MG-871 key ring (MOCK keys and MOCK adapter only) ----------------
void TestRealValidationConnect::shareFlagsRefusedWithoutSending() {
    const QString ledger = ringLedger("ring-flags", 200'000'000, 0);
    QVERIFY(!ledger.isEmpty());
    // --share reserve is selectable since owner 2026-12-09 (see shareReserveSelectableWithItsOwnCap); other names are not.
    QCOMPARE(run({"aisong", "--out", path("share-other"), "--work", path("share-other-w"), "--provider", "claude", "--share", "owner",
                  "--key-ring-ledger", ledger, "--mock", "yes"}),
             2);
    // A mock key-ring run must name its own ledger; --spend-file cannot redirect a share.
    QCOMPARE(run({"aisong", "--out", path("share-noledger"), "--work", path("share-noledger-w"), "--provider", "claude", "--share", "research",
                  "--mock", "yes"}),
             2);
    QCOMPARE(run(shareRun(ledger, path("share-spendfile")) + QStringList{"--spend-file", path("elsewhere.jsonl")}), 2);
    // A real (non-mock) Claude run without --share is refused before any chain exists: the Round 5 route is closed.
    QCOMPARE(run({"aisong", "--out", path("share-none"), "--work", path("share-none-w"), "--provider", "claude", "--key-file", keyFile_}), 3);
    const Json r = readJson(QDir(path("share-none")).filePath("result.json"));
    QVERIFY2(QString::fromStdString(r["error"].asString()).contains("--share research|engineering"), r.dump().c_str());
    QCOMPARE(r["wire_log_totals"]["dispatched"].asInt(), std::int64_t(0));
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
    QCOMPARE(t["shares"]["reserve"]["selectable"].asBool(), true);  // --share reserve (owner 2026-12-09, unfrozen build only)
    QCOMPARE(t["shares"]["reserve"]["spent_usd"].asDouble(), 0.0);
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

// Owner 2026-12-09 (PM session, verbatim): 'yes, increase the midi batches to use the leftover, its fine, spend the extra
// 100 on an unfrozen build if required'. Unfrozen build only; not RC1 evidence. One-off for the RC1 paid window only; NOT
// merged into main or round8/integ; X06 decides its fate. The proper Round 8 design is MG-1079's budget profile.
// MOCK keys, MOCK adapter, no network.
void TestRealValidationConnect::shareReserveSelectableWithItsOwnCap() {
    const QString ledger = ringLedger("ring-reserve", 200'000'000, 0);
    QVERIFY(!ledger.isEmpty());
    const QString folder = QFileInfo(ledger).absolutePath();
    // Preflight (no send) reports each share's cap; --cap 500 is clamped to the share. The test vault prefix holds no
    // entry (nothing is planted), so the probe may report blocked; only the caps are checked here.
    const QString prefix = QStringLiteral("MidiGenesis/test/reserve-") + QString::number(QDateTime::currentMSecsSinceEpoch()) + QStringLiteral("/ring/");
    auto probe = [&](const QString& share, const QString& out) {
        const int code = run({"aisong", "--preflight", "yes", "--provider", "claude", "--share", share, "--key-ring-ledger", ledger, "--mock", "yes",
                              "--vault-prefix", prefix, "--cap", "500", "--out", out});
        return code == 0 || code == 3 ? readJson(QDir(out).filePath("result.json")) : Json();
    };
    const Json rr = probe("reserve", path("reserve-probe"));
    QCOMPARE(QString::fromStdString(rr["share"].asString()), QString("reserve"));
    QCOMPARE(rr["share_cap_usd"].asDouble(), 100.0);
    QCOMPARE(rr["cap_usd"].asDouble(), 100.0);
    QCOMPARE(rr["wire_log_totals"]["dispatched"].asInt(), std::int64_t(0));
    QCOMPARE(probe("research", path("reserve-probe-research"))["share_cap_usd"].asDouble(), 500.0);
    QCOMPARE(probe("engineering", path("reserve-probe-engineering"))["share_cap_usd"].asDouble(), 400.0);
    // A mock run charges the reserve's own spend file; research and engineering stay untouched.
    QStringList args = shareRun(ledger, path("share-reserve"));
    args[args.indexOf("research")] = "reserve";
    QCOMPARE(run(args + QStringList{"--cap", "500"}), 0);
    const Json r = readJson(QDir(path("share-reserve")).filePath("result.json"));
    QCOMPARE(r["cap_usd"].asDouble(), 100.0);  // --cap 500 is clamped to the reserve (100 USD)
    QVERIFY(!readLines(QDir(folder).filePath("r6-share-reserve.jsonl")).isEmpty());
    QVERIFY(!QFileInfo::exists(QDir(folder).filePath("r6-share-research.jsonl")));
    QVERIFY(!QFileInfo::exists(QDir(folder).filePath("r6-share-engineering.jsonl")));
    const QString totals = path("reserve-total.json");
    QCOMPARE(run({"spend-total", "--key-ring-ledger", ledger, "--out", totals}), 0);
    const Json t = readJson(totals);
    QCOMPARE(t["shares"]["reserve"]["cap_usd"].asDouble(), 100.0);
    QVERIFY(t["shares"]["reserve"]["spent_usd"].asDouble() > 0.0);
    QCOMPARE(t["shares"]["research"]["cap_usd"].asDouble(), 500.0);
    QCOMPARE(t["shares"]["engineering"]["cap_usd"].asDouble(), 400.0);
    QCOMPARE(t["shares"]["research"]["spent_usd"].asDouble(), 0.0);
}

void TestRealValidationConnect::combinedCapCountsTheKeyRingOnly() {
    // k1 (owner-override cap) holds 999.99 USD of ring spend; k2 has its full 200 USD. The combined cap of 1000 USD over
    // the ring refuses the next request before sending although k2 could cover it.
    QDir().mkpath(path("ring-combined"));
    ai::KeyRingLedger l;
    QVERIFY(ai::addKey(l, "k1", 999'995'000, true).ok());
    QVERIFY(ai::addKey(l, "k2").ok());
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
    auto store = std::make_shared<qt::WindowsCredentialStore>();
    const QString target = prefix + QStringLiteral("k1");
    QVERIFY(store->write(target, QString::fromStdString(mockKey)).ok());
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
                            "--share", "research", "--key-ring-ledger", ledger, "--mock", "yes", "--songs-root", path("c33-dry-songs"), "--dry-run", "yes"};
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
    // aisong: the plan requests (first + one repair) and the session's at most 32 coordinator calls; no --work needed.
    const QString aout = path("c33-aisong-dry");
    QCOMPARE(run({"aisong", "--out", aout, "--provider", "claude", "--share", "research", "--key-ring-ledger", ledger, "--mock", "yes", "--repo", repo,
                  "--seed", "5", "--brief-id", "P002", "--hints", "yes", "--dry-run", "yes"}),
             0);
    const Json ad = readJson(QDir(aout).filePath("dry-run.json"));
    QCOMPARE(QString::fromStdString(ad["verdict"].asString()), QString("accepted"));
    QCOMPARE(ad["cells"].asArray().size(), std::size_t(2));
    QCOMPARE(QString::fromStdString(ad["cells"].asArray()[0]["cell"].asString()), QString("P002|s5|plan"));
    QCOMPARE(ad["cells"].asArray()[0]["requests"].asInt(), std::int64_t(2));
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
                  "--key-ring-ledger", ledger, "--mock", "yes", "--effort", "medium", "--a4", "no", "--songs-root", path("c33-copy-songs"), "--keep-copy", copy}),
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

// Reserve lane, unfrozen build (owner 2026-12-09 23:09 EST, "Both T1 and T2 (Recommended)"; MIDI-lane 2x2, never RC1):
// aisong --role-max-tokens N (400..4096, default 400) and --role-tool-turns N (2..8, default 4). Mock adapters only.
void TestRealValidationConnect::reserveRoleFlags() {
    const QString repo = miniRepo();
    QVERIFY(!repo.isEmpty());
    // Range refusals: usage exit 2 before anything is written or sent.
    const QStringList dry{"aisong", "--provider", "local", "--local-url", "http://127.0.0.1:9/", "--mock", "yes", "--repo", repo, "--dry-run", "yes"};
    for (const char* v : {"399", "4097", "0", "-400", "abc", "", "1.5", "+500", "400x", "99999999"})
        QCOMPARE(run(dry + QStringList{"--out", path("rf-bad-t"), "--role-max-tokens", v}), 2);
    for (const char* v : {"1", "9", "0", "-4", "x", "", "4.0"}) QCOMPARE(run(dry + QStringList{"--out", path("rf-bad-n"), "--role-tool-turns", v}), 2);
    QVERIFY(!QFileInfo::exists(QDir(path("rf-bad-t")).filePath("dry-run.json")) && !QFileInfo::exists(QDir(path("rf-bad-n")).filePath("dry-run.json")));
    QCOMPARE(run({"aisong", "--out", path("rf-bad-run"), "--work", path("rf-bad-run-w"), "--provider", "local", "--local-url", "http://127.0.0.1:9/",
                  "--mock", "yes", "--role-max-tokens", "5000"}),
             2);
    QVERIFY(!QFileInfo::exists(QDir(path("rf-bad-run")).filePath("wire.jsonl")) && !QFileInfo::exists(QDir(path("rf-bad-run")).filePath("result.json")));
    for (const char* v : {"400", "4096"}) QCOMPARE(run(dry + QStringList{"--out", path("rf-ok"), "--role-max-tokens", v}), 0);
    for (const char* v : {"2", "8"}) QCOMPARE(run(dry + QStringList{"--out", path("rf-ok"), "--role-tool-turns", v}), 0);

    // Dry run: role calls priced at max(--max-tokens, --role-max-tokens); both settings recorded.
    const QString ledger = ringLedger("ring-rf-dry", 200'000'000, 0);
    QVERIFY(!ledger.isEmpty());
    const QStringList cdry{"aisong", "--provider", "claude", "--share", "research", "--key-ring-ledger", ledger, "--mock", "yes", "--repo", repo,
                           "--dry-run", "yes", "--max-tokens", "1000"};
    QCOMPARE(run(cdry + QStringList{"--out", path("rf-dry-def")}), 0);
    QCOMPARE(run(cdry + QStringList{"--out", path("rf-dry-big"), "--role-max-tokens", "4096", "--role-tool-turns", "6"}), 0);
    const Json dd = readJson(QDir(path("rf-dry-def")).filePath("dry-run.json"));
    const Json db = readJson(QDir(path("rf-dry-big")).filePath("dry-run.json"));
    QCOMPARE(dd["role_max_tokens"].asInt(), std::int64_t(400));
    QCOMPARE(dd["role_tool_turns"].asInt(), std::int64_t(4));
    QCOMPARE(db["role_max_tokens"].asInt(), std::int64_t(4096));
    QCOMPARE(db["role_tool_turns"].asInt(), std::int64_t(6));
    QCOMPARE(dd["cells"].asArray()[1]["max_tokens"].asInt(), std::int64_t(1000));  // the existing request limit when larger
    QCOMPARE(db["cells"].asArray()[1]["max_tokens"].asInt(), std::int64_t(4096));
    QCOMPARE(db["cells"].asArray()[0]["worst_usd"].asDouble(), dd["cells"].asArray()[0]["worst_usd"].asDouble());  // plan cell unchanged
    QVERIFY(db["cells"].asArray()[1]["worst_usd"].asDouble() > dd["cells"].asArray()[1]["worst_usd"].asDouble());
    QVERIFY(db["run_worst_usd"].asDouble() > dd["run_worst_usd"].asDouble());

    // Defaults are byte-identical: no flags and explicit 400/4 send the same requests (request hashes) and make the same song.
    const QStringList base{"aisong", "--provider", "local", "--local-url", "http://127.0.0.1:9/", "--mock", "yes"};
    auto hashes = [&](const QString& cp) {
        QStringList h;
        for (const auto& line : readLines(cp)) {
            const Json o = Json::parse(line.toStdString()).value();
            if (o["event"].asString() == "dispatch") h << QString::fromStdString(o["request_hash"].asString());
        }
        return h;
    };
    QCOMPARE(run(base + QStringList{"--out", path("rf-def"), "--work", path("rf-def-w"), "--checkpoint", path("rf-def.jsonl")}), 0);
    QCOMPARE(run(base + QStringList{"--out", path("rf-400"), "--work", path("rf-400-w"), "--checkpoint", path("rf-400.jsonl"), "--role-max-tokens", "400",
                                    "--role-tool-turns", "4"}),
             0);
    const Json rdef = readJson(QDir(path("rf-def")).filePath("result.json"));
    const Json r400 = readJson(QDir(path("rf-400")).filePath("result.json"));
    QVERIFY(hashes(path("rf-def.jsonl")).size() >= 3);
    QCOMPARE(hashes(path("rf-def.jsonl")), hashes(path("rf-400.jsonl")));
    QCOMPARE(rdef["final"]["score_hash"].asString(), r400["final"]["score_hash"].asString());
    QCOMPARE(rdef["role_max_tokens"].asInt(), std::int64_t(400));
    QCOMPARE(rdef["role_tool_turns"].asInt(), std::int64_t(4));
    // A raised cap changes the role requests (max_tokens is part of the request hash) and is recorded.
    QCOMPARE(run(base + QStringList{"--out", path("rf-big"), "--work", path("rf-big-w"), "--checkpoint", path("rf-big.jsonl"), "--role-max-tokens", "1500"}), 0);
    QVERIFY(hashes(path("rf-big.jsonl")) != hashes(path("rf-def.jsonl")));
    QCOMPARE(readJson(QDir(path("rf-big")).filePath("result.json"))["role_max_tokens"].asInt(), std::int64_t(1500));

    // A resume must use its checkpoint's flags: other values are refused (exit 2) before anything is sent.
    QCOMPARE(run(base + QStringList{"--out", path("rf-resume-bad"), "--work", path("rf-resume-bad-w"), "--checkpoint", path("rf-big.jsonl")}), 2);
    const Json rb = readJson(QDir(path("rf-resume-bad")).filePath("result.json"));
    QCOMPARE(rb["mock_adapter_calls"].asInt(), std::int64_t(0));
    QVERIFY2(rb["error"].asString().find("checkpoint settings differ") != std::string::npos, rb.dump().c_str());
    QCOMPARE(run(base + QStringList{"--out", path("rf-resume-ok"), "--work", path("rf-resume-ok-w"), "--checkpoint", path("rf-big.jsonl"), "--role-max-tokens",
                                    "1500"}),
             0);
    QCOMPARE(readJson(QDir(path("rf-resume-ok")).filePath("result.json"))["mock_adapter_calls"].asInt(), std::int64_t(0));  // all replayed
    // A checkpoint written without a settings line (the build before these flags) ran with the defaults.
    QStringList legacy;
    for (const auto& line : readLines(path("rf-def.jsonl")))
        if (Json::parse(line.toStdString()).value()["event"].asString() != "aisong_settings") legacy << line;
    QCOMPARE(legacy.size(), readLines(path("rf-def.jsonl")).size() - 1);
    QFile lf(path("rf-legacy.jsonl"));
    QVERIFY(lf.open(QIODevice::WriteOnly));
    lf.write((legacy.join('\n') + '\n').toUtf8());
    lf.close();
    QCOMPARE(run(base + QStringList{"--out", path("rf-legacy-bad"), "--work", path("rf-legacy-bad-w"), "--checkpoint", path("rf-legacy.jsonl"), "--role-tool-turns",
                                    "6"}),
             2);
    QCOMPARE(run(base + QStringList{"--out", path("rf-legacy-ok"), "--work", path("rf-legacy-ok-w"), "--checkpoint", path("rf-legacy.jsonl")}), 0);
    QCOMPARE(readJson(QDir(path("rf-legacy-ok")).filePath("result.json"))["mock_adapter_calls"].asInt(), std::int64_t(0));

    // A tool call that needs about 1200 output tokens (--mock-script long_tool) fits at 1500 and is cut off at 400.
    const QStringList lt = base + QStringList{"--mock-script", "long_tool"};
    run(lt + QStringList{"--out", path("rf-long-1500"), "--work", path("rf-long-1500-w"), "--role-max-tokens", "1500"});
    run(lt + QStringList{"--out", path("rf-long-400"), "--work", path("rf-long-400-w")});
    const Json g15 = readJson(QDir(path("rf-long-1500")).filePath("result.json"))["generation"];
    const Json g4 = readJson(QDir(path("rf-long-400")).filePath("result.json"))["generation"];
    QVERIFY2(g15["tool_calls_by_name"]["song_summary"].asInt() >= 1, g15.dump().c_str());
    // At 1500 the first loops fit; a later role is cut off only once the session's output tokens (8192, the coordinator
    // default the role cap is bounded by) are nearly spent, never while 1200 or more are left.
    const auto& f15 = g15["tool_loop_failures"].asArray();
    QVERIFY2(f15.empty() || f15.front().asString().rfind("harmonic_analyst", 0) != 0, g15.dump().c_str());
    if (g15["tool_loop_failures"].dump().find("response.truncated") != std::string::npos)
        QVERIFY2(g15["usage"]["output_tokens"].asInt() > 8192 - 1200, g15.dump().c_str());
    QVERIFY2(g4["tool_loop_failures"].dump().find("response.truncated") != std::string::npos, g4.dump().c_str());
    QCOMPARE(g4["tool_calls_by_name"]["song_summary"].asInt(), std::int64_t(0));

    // --role-tool-turns 2: every tool loop is offered at most 2 provider calls.
    QCOMPARE(run(base + QStringList{"--out", path("rf-turns2"), "--work", path("rf-turns2-w"), "--role-tool-turns", "2"}), 0);
    const Json t2 = readJson(QDir(path("rf-turns2")).filePath("result.json"));
    QCOMPARE(t2["role_tool_turns"].asInt(), std::int64_t(2));
    int offered = 0;
    for (const auto& e : t2["generation"]["tool_decisions"].asArray()) {
        const std::string m = e.asString();
        if (m.find("tool loop offered") == std::string::npos) continue;
        ++offered;
        QVERIFY2(m.find("up to 2 provider call(s)") != std::string::npos, m.c_str());
    }
    QVERIFY(offered >= 1);
}

// Reserve lane (owner 2026-12-10 "Add the setting (Recommended)", research amendment A4 (b)): aisong
// --session-output-tokens N (1024..65536, default 8192) sets the coordinator session's output-token total. Mock adapters only.
void TestRealValidationConnect::reserveSessionOutputTokens() {
    const QString repo = miniRepo();
    QVERIFY(!repo.isEmpty());
    // Range and form refusals: usage exit 2 before anything is written or sent.
    const QStringList dry{"aisong", "--provider", "local", "--local-url", "http://127.0.0.1:9/", "--mock", "yes", "--repo", repo, "--dry-run", "yes"};
    for (const char* v : {"1023", "65537", "0", "-8192", "abc", "", "8192.0", "+8192", "8192x", "99999999", " 8192", "0x2000"})
        QCOMPARE(run(dry + QStringList{"--out", path("so-bad"), "--session-output-tokens", v}), 2);
    QVERIFY(!QFileInfo::exists(QDir(path("so-bad")).filePath("dry-run.json")));
    QCOMPARE(run({"aisong", "--out", path("so-bad-run"), "--work", path("so-bad-run-w"), "--provider", "local", "--local-url", "http://127.0.0.1:9/",
                  "--mock", "yes", "--checkpoint", path("so-bad-run.jsonl"), "--session-output-tokens", "70000"}),
             2);
    QVERIFY(!QFileInfo::exists(QDir(path("so-bad-run")).filePath("wire.jsonl")) && !QFileInfo::exists(QDir(path("so-bad-run")).filePath("result.json")));
    QVERIFY(!QFileInfo::exists(path("so-bad-run.jsonl")));
    // The bounds and the T2 value are accepted and recorded in dry-run.json; absent records the default 8192.
    for (const char* v : {"1024", "32768", "65536"}) {
        const QString o = path(QStringLiteral("so-dry-%1").arg(v));
        QCOMPARE(run(dry + QStringList{"--out", o, "--session-output-tokens", v}), 0);
        QCOMPARE(readJson(QDir(o).filePath("dry-run.json"))["session_output_tokens"].asInt(), std::int64_t(QString(v).toInt()));
    }
    QCOMPARE(run(dry + QStringList{"--out", path("so-dry-def")}), 0);
    QCOMPARE(readJson(QDir(path("so-dry-def")).filePath("dry-run.json"))["session_output_tokens"].asInt(), std::int64_t(8192));

    // Every other command refuses the option (exit 2) before it runs.
    const QString ledger = ringLedger("ring-so", 200'000'000, 0);
    QVERIFY(!ledger.isEmpty());
    QCOMPARE(run({"spend-total", "--key-ring-ledger", ledger}), 0);
    QCOMPARE(run({"spend-total", "--key-ring-ledger", ledger, "--session-output-tokens", "32768"}), 2);
    for (const char* c : {"bench", "fullsong", "production", "connect", "resume", "resolve"}) {
        const QString o = path(QStringLiteral("so-other-%1").arg(c));
        QCOMPARE(run({c, "--out", o, "--provider", "local", "--local-url", "http://127.0.0.1:9/", "--mock", "yes", "--session-output-tokens", "32768"}), 2);
        QVERIFY2(!QFileInfo::exists(QDir(o).filePath("result.json")) && !QFileInfo::exists(QDir(o).filePath("wire.jsonl")), c);
    }

    // A run records the value in result.json and in the checkpoint's aisong_settings line.
    const QStringList base{"aisong", "--provider", "local", "--local-url", "http://127.0.0.1:9/", "--mock", "yes"};
    QCOMPARE(run(base + QStringList{"--out", path("so-32k"), "--work", path("so-32k-w"), "--checkpoint", path("so-32k.jsonl"), "--session-output-tokens",
                                    "32768"}),
             0);
    QCOMPARE(readJson(QDir(path("so-32k")).filePath("result.json"))["session_output_tokens"].asInt(), std::int64_t(32768));
    auto settingsOf = [&](const QString& cp) {
        for (const auto& line : readLines(cp)) {
            const Json o = Json::parse(line.toStdString()).value();
            if (o["event"].asString() == "aisong_settings") return o;
        }
        return Json();
    };
    QCOMPARE(settingsOf(path("so-32k.jsonl"))["session_output_tokens"].asInt(), std::int64_t(32768));
    QCOMPARE(run(base + QStringList{"--out", path("so-def"), "--work", path("so-def-w"), "--checkpoint", path("so-def.jsonl")}), 0);
    QCOMPARE(settingsOf(path("so-def.jsonl"))["session_output_tokens"].asInt(), std::int64_t(8192));
    QCOMPARE(readJson(QDir(path("so-def")).filePath("result.json"))["session_output_tokens"].asInt(), std::int64_t(8192));

    // A resume with another value (or without the option against a recorded non-default) is refused, exit 2, nothing sent.
    auto refused = [&](const QString& name, const QString& cp, const QStringList& extra) {
        const int rc = run(base + QStringList{"--out", path(name), "--work", path(name + "-w"), "--checkpoint", cp} + extra);
        const Json r = readJson(QDir(path(name)).filePath("result.json"));
        return rc == 2 && r["mock_adapter_calls"].asInt() == 0 && r["error"].asString().find("checkpoint settings differ") != std::string::npos &&
               r["error"].asString().find("--session-output-tokens") != std::string::npos;
    };
    QVERIFY(refused("so-res-absent", path("so-32k.jsonl"), {}));
    QVERIFY(refused("so-res-16k", path("so-32k.jsonl"), {"--session-output-tokens", "16384"}));
    QVERIFY(refused("so-res-def-32k", path("so-def.jsonl"), {"--session-output-tokens", "32768"}));
    QCOMPARE(run(base + QStringList{"--out", path("so-res-ok"), "--work", path("so-res-ok-w"), "--checkpoint", path("so-32k.jsonl"), "--session-output-tokens",
                                    "32768"}),
             0);
    QCOMPARE(readJson(QDir(path("so-res-ok")).filePath("result.json"))["mock_adapter_calls"].asInt(), std::int64_t(0));  // all replayed
    // A checkpoint of the previous build (854a9d5ec: settings line without session_output_tokens) and one without any settings
    // line (102204dcb) ran with 8192.
    QStringList prev, legacy;
    for (const auto& line : readLines(path("so-def.jsonl"))) {
        const Json o = Json::parse(line.toStdString()).value();
        if (o["event"].asString() == "aisong_settings") {
            Json s = Json::object();
            s["event"] = "aisong_settings";
            s["role_max_tokens"] = o["role_max_tokens"];
            s["role_tool_turns"] = o["role_tool_turns"];
            s["utc"] = o["utc"];
            prev << QString::fromStdString(s.dump());
        } else {
            prev << line;
            legacy << line;
        }
    }
    QVERIFY(!prev.join('\n').contains("session_output_tokens"));
    for (const auto& [name, lines] : {std::pair{QStringLiteral("so-prev.jsonl"), prev}, std::pair{QStringLiteral("so-legacy.jsonl"), legacy}}) {
        QFile f(path(name));
        QVERIFY(f.open(QIODevice::WriteOnly));
        f.write((lines.join('\n') + '\n').toUtf8());
    }
    QVERIFY(refused("so-prev-32k", path("so-prev.jsonl"), {"--session-output-tokens", "32768"}));
    QVERIFY(refused("so-legacy-32k", path("so-legacy.jsonl"), {"--session-output-tokens", "32768"}));
    QCOMPARE(run(base + QStringList{"--out", path("so-prev-ok"), "--work", path("so-prev-ok-w"), "--checkpoint", path("so-prev.jsonl")}), 0);
    QCOMPARE(readJson(QDir(path("so-prev-ok")).filePath("result.json"))["mock_adapter_calls"].asInt(), std::int64_t(0));
    QCOMPARE(run(base + QStringList{"--out", path("so-legacy-ok"), "--work", path("so-legacy-ok-w"), "--checkpoint", path("so-legacy.jsonl")}), 0);
    QCOMPARE(readJson(QDir(path("so-legacy-ok")).filePath("result.json"))["mock_adapter_calls"].asInt(), std::int64_t(0));
    QCOMPARE(run(base + QStringList{"--out", path("so-res-def8192"), "--work", path("so-res-def8192-w"), "--checkpoint", path("so-def.jsonl"),
                                    "--session-output-tokens", "8192"}),
             0);  // explicit 8192 equals the recorded default
    QCOMPARE(readJson(QDir(path("so-res-def8192")).filePath("result.json"))["mock_adapter_calls"].asInt(), std::int64_t(0));

    // The total takes effect: with 1200-token tool calls (--mock-script long_tool) at --role-max-tokens 1500, the default
    // session stops near 8192 output tokens, and 32768 lets the session spend more than 8192.
    const QStringList lt = base + QStringList{"--mock-script", "long_tool", "--role-max-tokens", "1500"};
    run(lt + QStringList{"--out", path("so-long-def"), "--work", path("so-long-def-w")});
    run(lt + QStringList{"--out", path("so-long-32k"), "--work", path("so-long-32k-w"), "--session-output-tokens", "32768"});
    const Json gd = readJson(QDir(path("so-long-def")).filePath("result.json"))["generation"];
    const Json g32 = readJson(QDir(path("so-long-32k")).filePath("result.json"))["generation"];
    const std::int64_t usedDef = gd["usage"]["output_tokens"].asInt(), used32 = g32["usage"]["output_tokens"].asInt();
    QVERIFY2(usedDef > 0 && used32 > usedDef, (gd.dump() + "\n" + g32.dump()).c_str());
    QVERIFY2(used32 > 8192 && used32 <= 32768 + 1500, g32.dump().c_str());
}

// Reserve lane, A4 (b): the same mock aisong run with the option absent and with an explicit 8192 writes byte-identical
// files once the run-specific parts listed in kRules are normalised. Each file is compared; the report lists every file,
// its raw and normalised sha256 for both runs and which rules applied. With MG_DEFAULTS_IDENTITY_DIR set, both runs and the
// report are copied there (the lane's saved logs).
void TestRealValidationConnect::reserveSessionOutputTokensDefaultsIdentity() {
    struct Rule {
        const char* name;
        QRegularExpression re;
        const char* reason;
    };
    const std::vector<Rule> kRules{
        {"utc", QRegularExpression(R"(\d{4}-\d{2}-\d{2}T\d{2}:\d{2}:\d{2}(?:\.\d+)?Z)"),
         "wall-clock time of writing (the utc fields and the wire ids '<target>#N@<utc>')"},
        {"uuidv7", QRegularExpression(R"([0-9a-f]{8}-[0-9a-f]{4}-7[0-9a-f]{3}-[0-9a-f]{4}-[0-9a-f]{12})"),
         "time-ordered UUIDv7 ids of the fresh per-process workspace (ses_, rev_, evt_ ...)"},
        {"wall_ms", QRegularExpression(R"("wall_ms":\d+)"), "elapsed wall time of the run"},
        {"run_utc", QRegularExpression(R"(\d{8}T\d{6}Z(?:-\d+)?)"), "the kept-songs run folder is named by the run's start time"},
    };
    const QStringList base{"aisong", "--provider", "local", "--local-url", "http://127.0.0.1:9/", "--mock", "yes"};
    struct RunDirs {
        QString out, work, cp;
    };
    const RunDirs A{path("soi-absent/out"), path("soi-absent/work"), path("soi-absent/checkpoint.jsonl")};
    const RunDirs B{path("soi-8192/out"), path("soi-8192/work"), path("soi-8192/checkpoint.jsonl")};
    QCOMPARE(run(base + QStringList{"--out", A.out, "--work", A.work, "--checkpoint", A.cp}), 0);
    QCOMPARE(run(base + QStringList{"--out", B.out, "--work", B.work, "--checkpoint", B.cp, "--session-output-tokens", "8192"}), 0);

    auto sha = [](const QByteArray& b) { return QString::fromLatin1(QCryptographicHash::hash(b, QCryptographicHash::Sha256).toHex()); };
    auto readAll = [](const QString& f) {
        QFile q(f);
        return q.open(QIODevice::ReadOnly) ? q.readAll() : QByteArray();
    };
    // Run paths first (both slash forms and the JSON-escaped one), then the rules; .mid files are compared raw.
    auto normalise = [&](QByteArray bytes, const QString& file, const RunDirs& d, QStringList& hits) {
        if (file.endsWith(".mid")) return bytes;
        QString t = QString::fromUtf8(bytes);
        for (const auto& [p, tag] : {std::pair{d.out, QStringLiteral("<OUT>")}, std::pair{d.work, QStringLiteral("<WORK>")}, std::pair{d.cp, QStringLiteral("<CHECKPOINT>")}}) {
            const QString fw = QDir::fromNativeSeparators(p), nat = QDir::toNativeSeparators(p), esc = QString(nat).replace("\\", "\\\\");
            for (const QString& form : {fw, nat, esc})
                if (t.contains(form)) {
                    t.replace(form, tag);
                    if (!hits.contains("run_path")) hits << "run_path";
                }
        }
        for (const auto& r : kRules)
            if (r.re.match(t).hasMatch()) {
                t.replace(r.re, QStringLiteral("<%1>").arg(r.name));
                hits << r.name;
            }
        return t.toUtf8();
    };
    auto files = [&](const RunDirs& d) {
        std::map<QString, QString> m;  // normalised relative name -> absolute path
        QDirIterator it(d.out, QDir::Files, QDirIterator::Subdirectories);
        while (it.hasNext()) {
            const QString f = it.next();
            QString rel = "out/" + QDir(d.out).relativeFilePath(f);
            rel.replace(kRules[3].re, "<run_utc>");
            m[rel] = f;
        }
        m["checkpoint.jsonl"] = d.cp;
        return m;
    };
    const auto fa = files(A), fb = files(B);
    QStringList report;
    report << "reserve lane defaults identity: aisong --mock yes (local, scripted adapter, nothing sent), option absent (A) vs --session-output-tokens 8192 (B)";
    report << "A: " + QDir::fromNativeSeparators(A.out) + "  B: " + QDir::fromNativeSeparators(B.out);
    report << "normalisation rules (only these parts may differ):";
    report << "  run_path: each run writes into its own out, work and checkpoint paths";
    for (const auto& r : kRules) report << QStringLiteral("  %1: %2").arg(r.name, r.reason);
    report << "excluded: work/aisong.sqlite (SQLite workspace store of the fresh per-process workspace: its pages hold UUIDv7 ids and commit "
              "times; the song it holds is compared through result.json's score hashes and the kept .mid/.mgproj/.mgl)";
    report << "file | A raw sha256 | B raw sha256 | A normalised sha256 | B normalised sha256 | identical | rules";
    QStringList names;
    for (const auto& [k, v] : fa) names << k;
    for (const auto& [k, v] : fb)
        if (!fa.count(k)) names << k;
    bool allSame = true;
    for (const QString& n : names) {
        if (!fa.count(n) || !fb.count(n)) {
            report << n + " | missing in " + (fa.count(n) ? "B" : "A");
            allSame = false;
            continue;
        }
        const QByteArray ra = readAll(fa.at(n)), rb = readAll(fb.at(n));
        QStringList ha, hb;
        const QByteArray na = normalise(ra, n, A, ha), nb = normalise(rb, n, B, hb);
        const bool same = na == nb;
        allSame = allSame && same;
        QStringList hits = ha;
        for (const auto& h : hb)
            if (!hits.contains(h)) hits << h;
        report << QStringLiteral("%1 | %2 | %3 | %4 | %5 | %6 | %7").arg(n, sha(ra), sha(rb), sha(na), sha(nb), same ? "yes" : "NO",
                                                                         hits.isEmpty() ? "none (raw bytes equal)" : hits.join(","));
    }
    // The setting itself is recorded identically in both runs.
    const Json ja = readJson(QDir(A.out).filePath("result.json")), jb = readJson(QDir(B.out).filePath("result.json"));
    report << QStringLiteral("result.json session_output_tokens: A %1, B %2; final score_hash A %3, B %4")
                  .arg(ja["session_output_tokens"].asInt())
                  .arg(jb["session_output_tokens"].asInt())
                  .arg(QString::fromStdString(ja["final"]["score_hash"].asString()), QString::fromStdString(jb["final"]["score_hash"].asString()));
    report << QStringLiteral("verdict: %1").arg(allSame ? "IDENTICAL (every file equal after the listed normalisation)" : "DIFFERENT");
    const QString text = report.join('\n') + '\n';
    QFile rf(path("soi-report.txt"));
    QVERIFY(rf.open(QIODevice::WriteOnly));
    rf.write(text.toUtf8());
    rf.close();
    const QByteArray saveDir = qgetenv("MG_DEFAULTS_IDENTITY_DIR");
    if (!saveDir.isEmpty()) {
        const QString dst = QString::fromLocal8Bit(saveDir);
        QDir().mkpath(dst);
        QFile::remove(QDir(dst).filePath("report.txt"));
        QVERIFY(QFile::copy(path("soi-report.txt"), QDir(dst).filePath("report.txt")));
        for (const auto& [tag, d] : {std::pair{QStringLiteral("absent"), A}, std::pair{QStringLiteral("explicit-8192"), B}})
            for (const auto& [rel, f] : files(d)) {
                // out/<path below the run's out folder, run folder name kept> or checkpoint.jsonl
                const QString sub = rel.startsWith("out/") ? "out/" + QDir(d.out).relativeFilePath(f) : rel;
                const QString to = QDir(dst).filePath(tag + "/" + sub);
                QDir().mkpath(QFileInfo(to).absolutePath());
                QFile::remove(to);
                QVERIFY2(QFile::copy(f, to), qPrintable(to));
            }
    }
    QVERIFY2(allSame, qPrintable(text));
    QCOMPARE(ja["session_output_tokens"].asInt(), std::int64_t(8192));
    QCOMPARE(jb["session_output_tokens"].asInt(), std::int64_t(8192));
    QVERIFY(!ja["final"]["score_hash"].asString().empty());
}

MG_QTEST_GUILESS_MAIN(test_real_validation_connect, TestRealValidationConnect)
#include "test_real_validation_connect.moc"
