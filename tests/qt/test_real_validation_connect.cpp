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
#include <QFile>
#include <QTemporaryDir>
#include <QtTest>

#include <iterator>
#include <set>

#include "../support/mock_http_server.h"
#include "../tools/real_validation.h"
#include "midigenesis/ai/key_ring.h"
#include "midigenesis/core/json.h"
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
    void combinedCapCountsTheKeyRingOnly();
    void preflightProbeStopsBeforeDispatch();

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

MG_QTEST_GUILESS_MAIN(test_real_validation_connect, TestRealValidationConnect)
#include "test_real_validation_connect.moc"
