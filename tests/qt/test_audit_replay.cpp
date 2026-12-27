// MG-180 acceptance: a score accepted from a provider answer (127.0.0.1 mock, synthetic plan) is reproduced
// byte-for-byte by replaying the saved, redacted and encrypted transcript after the mock is gone. Also: audit file
// integrity, encryption, privacy and retention. Fake strings only; a mock reply never counts as a real model result.
#include "mg_test_main.h"
#include <QDir>
#include <QFile>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QTemporaryDir>
#include <QtTest>

#include <memory>

#include "../support/mock_http_server.h"
#include "midigenesis/ai/ai.h"
#include "midigenesis/ai/audit.h"
#include "midigenesis/core/platform.h"
#include "midigenesis/core/project.h"
#include "midigenesis/generators/song.h"
#include "midigenesis/midi/smf.h"
#include "midigenesis/qt/auditstore.h"
#include "midigenesis/qt/llm.h"

using namespace mg;
using namespace mg::ai;
using namespace mg::qt;
using mgtest::MockHttpServer;

namespace {
const char* kPlan = R"({"title":"Night drive","genre":"ambient","tempo":70,"key":{"tonic":0,"scale":"major"},"sections":[{"label":"a","type":"emerge","bars":8,"energy":0.3}],"tracks":[{"role":"pad","engine":"ambient_texture"}]})";
QByteArray completion(const QString& content) {
    QJsonObject msg{{"role", "assistant"}, {"content", content}};
    return QJsonDocument(QJsonObject{{"id", "c1"}, {"model", "test-model"},
                                     {"choices", QJsonArray{QJsonObject{{"index", 0}, {"message", msg}, {"finish_reason", "stop"}}}},
                                     {"usage", QJsonObject{{"prompt_tokens", 30}, {"completion_tokens", 40}}}})
        .toJson(QJsonDocument::Compact);
}
LlmEndpointConfig localFor(const QString& url) {
    LlmEndpointConfig c;
    c.baseUrl = url;
    c.model = "test-model";
    c.timeoutMs = 5000;
    c.maxTokens = 2048;
    c.network.mode = NetworkMode::LocalOnly;
    return c;
}
PrivacyPolicy policy() {
    PrivacyPolicy p;
    p.personalTerms = {"Alexandra"};
    return p;
}
// The deterministic part of the pipeline: plan (via the provider) -> compose (fixed seed) -> MIDI bytes -> SHA-256.
Result<std::string> scoreHash(ModelProvider& provider, const std::string& prompt) {
    FallbackReport report;
    auto plan = planWithModelFallback(&provider, prompt, 1, 7, &report);
    if (!plan.ok()) return plan.error();
    if (!report.usedProvider) return Result<std::string>::fail("test.no_provider", "the plan did not come from the provider: " + report.note);
    auto song = gen::composeSong(requestFromPlan(plan.value(), 7));
    if (!song.ok()) return song.error();
    return sha256Hex(midi::writeSmf(midi::compositionToSmf(song.value())));
}
const std::string kPrompt = "calm ambient piece for Alexandra, notes in C:\\Users\\alexandra\\Music";
// Encrypted audits use Windows data protection (DPAPI). Other platforms refuse an encrypted save cleanly with
// audit.encrypt_failed (docs/lab/macos.md MAC-TEST-029), so these checks save plain there and check that refusal.
constexpr bool kEncrypted = platform::kWindows;
}  // namespace

class TestAuditReplay : public QObject {
    Q_OBJECT
private slots:
    void replayReproducesAcceptedScore();
    void divergentReplayStops();
    void encryptedFileIsUnreadableAndRoundTrips();
    void plainFileHoldsNoSecretsAndDetectsTampering();
    void savedFileHoldsNoCredentialOfAToolCall();
    void storeRetentionAndDeletion();
};

void TestAuditReplay::replayReproducesAcceptedScore() {
    QTemporaryDir dir;
    std::string accepted;
    {
        auto srv = std::make_unique<MockHttpServer>();
        srv->body = completion(kPlan);
        OpenAiCompatibleProvider local(localFor(srv->url()));
        PrivacyFilteredProvider filtered(local, policy());
        SessionAudit audit;
        audit.sessionId = "accepted-session";
        RecordingProvider rec(filtered, audit, true, policy());
        const auto h = scoreHash(rec, kPrompt);
        QVERIFY2(h.ok(), h.ok() ? "" : h.error().message.c_str());
        accepted = h.value();
        markAccepted(audit, accepted);
        QCOMPARE(srv->requests.size(), 1);
        AuditStore store(dir.path(), 30);
        if constexpr (!kEncrypted) {
            const auto refused = store.save(audit, true);
            QVERIFY(!refused.ok());
            QCOMPARE(refused.error().code, std::string("audit.encrypt_failed"));
        }
        const auto saved = store.save(audit, kEncrypted);
        QVERIFY2(saved.ok(), saved.ok() ? "" : saved.error().message.c_str());
        QVERIFY(saved.value());
    }  // the mock server is gone: any network attempt would fail
    AuditStore store(dir.path(), 30);
    const auto loaded = store.load("accepted-session");
    QVERIFY2(loaded.ok(), loaded.ok() ? "" : loaded.error().message.c_str());
    QCOMPARE(loaded.value().acceptedScoreHash, accepted);
    ReplayProvider replay(loaded.value());
    const auto h2 = scoreHash(replay, kPrompt);
    QVERIFY2(h2.ok(), h2.ok() ? "" : h2.error().message.c_str());
    QCOMPARE(h2.value(), accepted);  // byte-identical MIDI from the redacted, encrypted transcript
    QCOMPARE(replay.served(), 1);
    QVERIFY(!replay.redactionAltered());
}

void TestAuditReplay::divergentReplayStops() {
    MockHttpServer srv;
    srv.body = completion(kPlan);
    OpenAiCompatibleProvider local(localFor(srv.url()));
    SessionAudit audit;
    RecordingProvider rec(local, audit, true, policy());
    QVERIFY(scoreHash(rec, kPrompt).ok());
    ReplayProvider replay(audit);
    StructuredRequest other;
    other.model = "test-model";
    other.turns = {{"user", "a different prompt"}};
    other.maxTokens = 64;
    const auto r = replay.send(other);
    QCOMPARE(r.failure.code, std::string("replay.diverged"));
}

void TestAuditReplay::encryptedFileIsUnreadableAndRoundTrips() {
    MockHttpServer srv;
    srv.body = completion(kPlan);
    OpenAiCompatibleProvider local(localFor(srv.url()));
    SessionAudit audit;
    audit.sessionId = "enc";
    RecordingProvider rec(local, audit, true, policy());
    QVERIFY(scoreHash(rec, kPrompt).ok());
    const auto bytes = encodeAuditFile(audit, true);
    if constexpr (!kEncrypted) {
        QVERIFY(!bytes.ok());
        QCOMPARE(bytes.error().code, std::string("audit.encrypt_failed"));
        return;
    }
    QVERIFY(bytes.ok());
    QVERIFY(bytes.value().startsWith("MGAUDIT1 dpapi\n"));
    for (const char* s : {"Night drive", "ambient_texture", "calm ambient", "test-model", "nondeterministic"})
        QVERIFY2(!bytes.value().contains(s), s);
    const auto back = decodeAuditFile(bytes.value());
    QVERIFY2(back.ok(), back.ok() ? "" : back.error().message.c_str());
    QCOMPARE(QByteArray::fromStdString(auditToJson(back.value()).dump()), QByteArray::fromStdString(auditToJson(audit).dump()));
    QByteArray tampered = bytes.value();
    tampered[tampered.size() - 8] = tampered[tampered.size() - 8] == 'A' ? 'B' : 'A';
    const auto bad = decodeAuditFile(tampered);
    QVERIFY(!bad.ok());
    QCOMPARE(bad.error().code, std::string("audit.decrypt_failed"));
}

void TestAuditReplay::plainFileHoldsNoSecretsAndDetectsTampering() {
    MockHttpServer srv;
    srv.body = completion(kPlan);
    auto cfg = localFor(srv.url());
    OpenAiCompatibleProvider local(cfg);
    PrivacyFilteredProvider filtered(local, policy());
    SessionAudit audit;
    audit.sessionId = "plain";
    RecordingProvider rec(filtered, audit, true, policy());
    QVERIFY(scoreHash(rec, kPrompt + " key sk-ant-api03-test-key-not-real-000000").ok());
    const auto bytes = encodeAuditFile(audit, false);
    QVERIFY(bytes.ok());
    QVERIFY(bytes.value().startsWith("MGAUDIT1 plain "));
    for (const char* s : {"sk-ant", "Alexandra", "alexandra", "Users"}) QVERIFY2(!bytes.value().contains(s), s);
    QVERIFY(bytes.value().contains("nondeterministic"));
    QVERIFY(decodeAuditFile(bytes.value()).ok());
    QByteArray tampered = bytes.value();
    tampered.replace("test-model", "test-modem");  // any edit of the JSON body
    QVERIFY(tampered != bytes.value());
    QCOMPARE(decodeAuditFile(tampered).error().code, std::string("audit.integrity"));
    QCOMPARE(decodeAuditFile("garbage").error().code, std::string("audit.format"));
}

// MG-4171 FR-001: the file on disk is read back byte for byte; a value that a model wrote under a credential name in a tool
// call is in none of it. Planted fault: the kept tool call is redacted without looking at the names. Invented values.
void TestAuditReplay::savedFileHoldsNoCredentialOfAToolCall() {
    StructuredResponse answer;
    answer.ok = true;
    answer.model = "test-model";
    answer.stopReason = StopReason::ToolUse;
    Json login = Json::object();
    login["password"] = Json("quiet-otter-1");
    login["accessToken"] = Json("quiet-otter-2");
    login["bars"] = Json(8);
    Json input = Json::object();
    input["login"] = login;
    answer.toolCalls = {ToolCall{"call_1", "sign_in", input}};
    StructuredResponse done = answer;
    done.toolCalls.clear();
    done.text = "the bass walks";
    done.stopReason = StopReason::EndTurn;
    ScriptedModelProvider inner("scripted", localCompatibleCapabilities(false), {answer, done});
    SessionAudit audit;
    audit.sessionId = "credential";
    RecordingProvider rec(inner, audit, true, policy());
    StructuredRequest request;
    request.model = "test-model";
    request.turns = {{"user", "write a bass"}};
    request.maxTokens = 64;
    QVERIFY(rec.send(request).ok);
    ChatTurn assistant;
    assistant.role = "assistant";
    assistant.toolCalls = answer.toolCalls;
    ChatTurn result;
    result.role = "user";
    result.toolResults = {{"call_1", "signed in", false}};
    request.turns.push_back(assistant);
    request.turns.push_back(result);
    QVERIFY(rec.send(request).ok);

    QTemporaryDir dir;
    AuditStore store(dir.path(), 30);
    const auto saved = store.save(audit, false);
    QVERIFY2(saved.ok(), saved.ok() ? "" : saved.error().message.c_str());
    QVERIFY(saved.value());
    QFile file(dir.filePath("credential.mgaudit"));
    QVERIFY(file.open(QIODevice::ReadOnly));
    const QByteArray bytes = file.readAll();
    QVERIFY(bytes.contains("tool_call sign_in call_1: ") && bytes.contains("the bass walks"));  // this session's text is in it
    QVERIFY2(!bytes.contains("quiet-otter"), "a value under a credential name is in the file");
    const auto back = store.load("credential");
    QVERIFY(back.ok());
    const auto& kept = *back.value().records[0].transcript;
    QVERIFY(kept.redactionAltered);
    QCOMPARE(kept.toolCalls[0].input["login"]["password"].asString(), std::string("[secret]"));
    QCOMPARE(kept.toolCalls[0].input["login"]["accessToken"].asString(), std::string("[secret]"));
    QCOMPARE(kept.toolCalls[0].input["login"]["bars"].asInt(), std::int64_t(8));
}

void TestAuditReplay::storeRetentionAndDeletion() {
    QTemporaryDir dir;
    SessionAudit a;
    a.sessionId = "one";
    AuditStore off(dir.path(), 0);
    const auto none = off.save(a, false);
    QVERIFY(none.ok() && !none.value());  // retention off: not saved
    QVERIFY(QDir(dir.path()).entryList(QDir::Files).isEmpty());
    AuditStore store(dir.path(), 7);
    QVERIFY(store.save(a, false).value());
    SessionAudit b;
    b.sessionId = "two";
    if constexpr (!kEncrypted) QCOMPARE(store.save(b, true).error().code, std::string("audit.encrypt_failed"));
    const auto savedB = store.save(b, kEncrypted);
    QVERIFY(savedB.ok() && savedB.value());
    QCOMPARE(store.sessions(), (QStringList{"one", "two"}));
    QFile old(dir.filePath("one.mgaudit"));
    QVERIFY(old.open(QIODevice::ReadWrite));
    QVERIFY(old.setFileTime(QDateTime::currentDateTimeUtc().addDays(-8), QFileDevice::FileModificationTime));
    old.close();
    QCOMPARE(store.purgeExpired(QDateTime::currentDateTimeUtc()), 1);
    QCOMPARE(store.sessions(), QStringList{"two"});
    SessionAudit bad;
    bad.sessionId = "../escape";
    QCOMPARE(store.save(bad, false).error().code, std::string("audit.bad_session"));
    QCOMPARE(store.deleteAll(), 1);
    QVERIFY(store.sessions().isEmpty());
}

MG_QTEST_GUILESS_MAIN(test_audit_replay, TestAuditReplay)
#include "test_audit_replay.moc"
