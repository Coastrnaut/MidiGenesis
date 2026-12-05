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
#include "midigenesis/core/json.h"
#include "midigenesis/qt/credentials.h"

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

private:
    QTemporaryDir dir_;
    QString keyFile_;
    int run(const QStringList& args) { return mgrv::run(QStringList{QStringLiteral("real_validation")} + args); }
    QString path(const QString& name) const { return dir_.filePath(name); }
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

MG_QTEST_GUILESS_MAIN(test_real_validation_connect, TestRealValidationConnect)
#include "test_real_validation_connect.moc"
