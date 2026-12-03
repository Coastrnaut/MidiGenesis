// MG-180 session audit and replay (core, Qt-free library code; QtTest only as the harness). Scripted providers only:
// audit/replay protocol evidence, never a real model run. Hash expectations are recomputed here from the documented
// canonical JSON (research R2) as an independent oracle.
#include "mg_test_main.h"
#include <QtTest>

#include <regex>

#include "midigenesis/ai/audit.h"
#include "midigenesis/core/project.h"

using namespace mg;
using namespace mg::ai;

namespace {
Json schema() { return Json::parse(R"({"type":"object","properties":{"bpm":{"type":"number"}}})").value(); }
StructuredRequest req(const std::string& text = "plan a calm piece") {
    StructuredRequest r;
    r.model = "test-model";
    r.system = "system text";
    r.turns = {{"user", text}};
    r.tools = {{"set_tempo", "sets the tempo", schema(), true}};
    r.outputSchema = Json::parse(R"({"type":"object"})").value();
    r.maxTokens = 128;
    return r;
}
StructuredResponse ok(const std::string& text = R"({"title":"t"})") {
    StructuredResponse s;
    s.ok = true;
    s.text = text;
    s.model = "test-model";
    s.stopReason = StopReason::EndTurn;
    s.usage.inputTokens = 11;
    s.usage.outputTokens = 7;
    s.usage.reported = true;
    s.requestId = "req_abc Bearer abcdefghijklmnop1234";
    return s;
}
std::string oracleSchemaHash(const StructuredRequest& r) {
    JsonArray tools;
    for (const auto& t : r.tools) tools.push_back(Json(JsonObject{{"input_schema", t.inputSchema}, {"name", Json(t.name)}}));
    return sha256Hex(Json(JsonObject{{"output_schema", r.outputSchema ? *r.outputSchema : Json()}, {"tools", Json(tools)}}).dump());
}
std::string oracleRequestHash(const StructuredRequest& r) {
    JsonArray turns;
    for (const auto& t : r.turns) turns.push_back(Json(JsonObject{{"role", Json(t.role)}, {"text", Json(t.text)}}));
    return sha256Hex(Json(JsonObject{{"max_tokens", Json(r.maxTokens)}, {"model", Json(r.model)}, {"schema_hash", Json(oracleSchemaHash(r))},
                                     {"system", Json(r.system)}, {"turns", Json(turns)}})
                         .dump());
}
std::string oracleResponseHash(const StructuredResponse& s) {
    JsonArray calls;
    for (const auto& c : s.toolCalls) calls.push_back(Json(JsonObject{{"id", Json(c.id)}, {"input", c.input}, {"name", Json(c.name)}}));
    return sha256Hex(Json(JsonObject{{"stop_reason", Json(stopReasonName(s.stopReason))}, {"text", Json(s.text)}, {"tool_calls", Json(calls)}}).dump());
}
bool hex64(const std::string& s) { return std::regex_match(s, std::regex("[0-9a-f]{64}")); }
ProviderCapabilities caps() { return localCompatibleCapabilities(false); }
PrivacyPolicy policy() {
    PrivacyPolicy p;
    p.personalTerms = {"Alexandra"};
    return p;
}
}  // namespace

class TestAudit : public QObject {
    Q_OBJECT
private slots:
    void hashesMatchOracle();
    void recordsEveryExchange();
    void failuresHaveNoResponseHash();
    void noTextWithoutTranscript();
    void transcriptIsRedactedAndFlagsAlteredAnswers();
    void jsonRoundTripAndVersionGuard();
    void replayServesInOrderAndIsLabeled();
    void replayFailuresAreTyped();
    void recordCapAndTruncatedReplay();
    void acceptedHashAndNondeterminismNote();
    void replayReportsRedactionAlteredAnswers();
};

void TestAudit::replayReportsRedactionAlteredAnswers() {
    ScriptedModelProvider inner("scripted", caps(), {ok(R"(saved to C:\)" R"(Users\x\plan.mid)")});
    SessionAudit audit;
    RecordingProvider rec(inner, audit, true, policy());
    QVERIFY(rec.send(req()).ok);
    ReplayProvider replay(audit);
    QVERIFY(!replay.redactionAltered());
    const auto r = replay.send(req());
    QVERIFY(r.ok);
    QCOMPARE(r.text, std::string("saved to [path]"));  // the redacted text is what can be replayed
    QVERIFY(replay.redactionAltered());               // and the replay says the score may differ
}

void TestAudit::hashesMatchOracle() {
    const auto r = req();
    QCOMPARE(requestSchemaHash(r), oracleSchemaHash(r));
    QCOMPARE(requestHash(r), oracleRequestHash(r));
    QCOMPARE(responseHash(ok()), oracleResponseHash(ok()));
    QVERIFY(hex64(requestSchemaHash(r)) && hex64(requestHash(r)) && hex64(responseHash(ok())));
    QCOMPARE(requestSchemaHash(req("other text")), requestSchemaHash(r));  // same tools and schema
    auto changed = r;
    changed.tools[0].inputSchema = Json::parse(R"({"type":"object","properties":{"bpm":{"type":"integer"}}})").value();
    QVERIFY(requestSchemaHash(changed) != requestSchemaHash(r));
    QVERIFY(requestHash(req("other text")) != requestHash(r));
}

void TestAudit::recordsEveryExchange() {
    ScriptedModelProvider inner("scripted-local", caps(), {ok()});
    SessionAudit audit;
    audit.sessionId = "s1";
    RecordingProvider rec(inner, audit, false, policy());
    QVERIFY(rec.send(req()).ok);
    QVERIFY(rec.send(req("second")).ok);
    QCOMPARE(audit.records.size(), size_t(2));
    const auto& a = audit.records[0];
    QCOMPARE(a.seq, 1);
    QCOMPARE(a.provider, std::string("scripted-local"));
    QCOMPARE(a.providerKind, std::string("local-compatible"));
    QVERIFY(a.mock);
    QCOMPARE(a.model, std::string("test-model"));
    QCOMPARE(a.tools, std::vector<std::string>{"set_tempo"});
    QCOMPARE(a.schemaHash, oracleSchemaHash(req()));
    QCOMPARE(a.requestHash, oracleRequestHash(req()));
    QCOMPARE(a.responseHash, oracleResponseHash(ok()));
    QCOMPARE(a.usage.inputTokens, std::int64_t(11));
    QVERIFY(a.usage.reported);
    QCOMPARE(a.stopReason, std::string("end_turn"));
    QVERIFY(a.requestId.find("abcdefghijklmnop1234") == std::string::npos);  // secret-redacted
    QCOMPARE(audit.records[1].seq, 2);
}

void TestAudit::failuresHaveNoResponseHash() {
    StructuredResponse f;
    f.failure = makeFailure(FailureKind::Overloaded, "http.529", "HTTP 529", 529);
    ScriptedModelProvider inner("scripted", caps(), {f});
    SessionAudit audit;
    RecordingProvider rec(inner, audit, true, policy());
    QVERIFY(!rec.send(req()).ok);
    QCOMPARE(audit.records[0].failureCode, std::string("http.529"));
    QVERIFY(audit.records[0].responseHash.empty());
}

void TestAudit::noTextWithoutTranscript() {
    ScriptedModelProvider inner("scripted", caps(), {ok()});
    SessionAudit audit;
    RecordingProvider rec(inner, audit, false, policy());
    QVERIFY(rec.send(req("SECRET-PROMPT-TEXT")).ok);
    QVERIFY(!audit.transcriptIncluded);
    QVERIFY(!audit.records[0].transcript.has_value());
    const auto j = auditToJson(audit).dump();
    QVERIFY(j.find("SECRET-PROMPT-TEXT") == std::string::npos);
    QVERIFY(j.find(R"(\"title\")") == std::string::npos);
}

void TestAudit::transcriptIsRedactedAndFlagsAlteredAnswers() {
    ScriptedModelProvider inner("scripted", caps(), {ok(R"(plan by Alexandra saved to C:\)" R"(Users\x\a.mid)"), ok()});
    SessionAudit audit;
    RecordingProvider rec(inner, audit, true, policy());
    QVERIFY(rec.send(req("for Alexandra from C:/" "Users/x/b.mid")).ok);
    QVERIFY(rec.send(req()).ok);
    QVERIFY(audit.transcriptIncluded);
    const auto& t0 = *audit.records[0].transcript;
    QVERIFY(t0.request.find("Alexandra") == std::string::npos && t0.request.find("Users") == std::string::npos);
    QVERIFY(t0.responseText.find("Alexandra") == std::string::npos);
    QVERIFY(t0.redactionAltered);
    QVERIFY(!audit.records[1].transcript->redactionAltered);
    QCOMPARE(audit.records[1].transcript->responseText, std::string(R"({"title":"t"})"));
    QCOMPARE(audit.records[1].transcript->usage.outputTokens, std::int64_t(7));
}

void TestAudit::jsonRoundTripAndVersionGuard() {
    ScriptedModelProvider inner("scripted", caps(), {ok()});
    SessionAudit audit;
    audit.sessionId = "round-trip";
    audit.appVersion = "test";
    audit.createdUtc = "2026-11-30T12:00:00Z";
    RecordingProvider rec(inner, audit, true, policy());
    QVERIFY(rec.send(req()).ok);
    markAccepted(audit, std::string(64, 'a'));
    const auto j = auditToJson(audit);
    const auto back = auditFromJson(j);
    QVERIFY2(back.ok(), back.ok() ? "" : back.error().message.c_str());
    QCOMPARE(auditToJson(back.value()).dump(), j.dump());  // lossless
    QVERIFY(audit.records[0].latencyMs.has_value() && *audit.records[0].latencyMs >= 0);  // measured, never left unknown
    QCOMPARE(back.value().records[0].latencyMs, audit.records[0].latencyMs);
    QCOMPARE(j["version"].asInt(), std::int64_t(kAuditFormatVersion));
    auto newer = Json::parse(j.dump()).value();
    auto obj = newer.asObject();
    obj["version"] = Json(kAuditFormatVersion + 1);
    const auto refused = auditFromJson(Json(obj));
    QVERIFY(!refused.ok());
    QCOMPARE(refused.error().code, std::string("audit.version"));
    QCOMPARE(auditFromJson(Json("nope")).error().code, std::string("audit.format"));
}

void TestAudit::replayServesInOrderAndIsLabeled() {
    ScriptedModelProvider inner("scripted", caps(), {ok("first"), ok("second")});
    SessionAudit audit;
    RecordingProvider rec(inner, audit, true, policy());
    QVERIFY(rec.send(req("a")).ok);
    QVERIFY(rec.send(req("b")).ok);
    ReplayProvider replay(audit);
    QVERIFY(replay.isMock());  // a replay is never a real model result
    QCOMPARE(replay.name(), std::string("replay:scripted"));
    QVERIFY(!replay.capabilities().remote);
    const auto r1 = replay.send(req("a"));
    QVERIFY(r1.ok);
    QCOMPARE(r1.text, std::string("first"));
    QCOMPARE(r1.usage.outputTokens, std::int64_t(7));
    QCOMPARE(replay.send(req("b")).text, std::string("second"));
    QCOMPARE(replay.served(), 2);
    QVERIFY(!replay.redactionAltered());
}

void TestAudit::replayFailuresAreTyped() {
    ScriptedModelProvider inner("scripted", caps(), {ok()});
    SessionAudit audit;
    RecordingProvider rec(inner, audit, true, policy());
    QVERIFY(rec.send(req("a")).ok);
    {
        ReplayProvider replay(audit);
        const auto d = replay.send(req("something else"));
        QCOMPARE(d.failure.code, std::string("replay.diverged"));
        QVERIFY(d.failure.message.find("record 1") != std::string::npos);
    }
    {
        ReplayProvider replay(audit);
        QVERIFY(replay.send(req("a")).ok);
        QCOMPARE(replay.send(req("a")).failure.code, std::string("replay.exhausted"));
    }
    SessionAudit noText;
    RecordingProvider rec2(inner, noText, false, policy());
    QVERIFY(rec2.send(req("a")).ok);
    QCOMPARE(ReplayProvider(noText).send(req("a")).failure.code, std::string("replay.no_transcript"));
    // a recorded failure is replayed as that failure
    StructuredResponse f;
    f.failure = makeFailure(FailureKind::RateLimited, "http.429", "HTTP 429", 429);
    ScriptedModelProvider failing("scripted", caps(), {f});
    SessionAudit withFailure;
    RecordingProvider rec3(failing, withFailure, true, policy());
    QVERIFY(!rec3.send(req("a")).ok);
    const auto rf = ReplayProvider(withFailure).send(req("a"));
    QCOMPARE(rf.failure.kind, FailureKind::RateLimited);
    QCOMPARE(rf.failure.code, std::string("http.429"));
}

void TestAudit::recordCapAndTruncatedReplay() {
    ScriptedModelProvider inner("scripted", caps(), {ok()});
    SessionAudit audit;
    RecordingProvider rec(inner, audit, true, policy());
    for (std::size_t i = 0; i < kMaxAuditRecords + 3; ++i) QVERIFY(rec.send(req()).ok);
    QCOMPARE(audit.records.size(), kMaxAuditRecords);
    QCOMPARE(audit.overflow, 3);
    QCOMPARE(ReplayProvider(audit).send(req()).failure.code, std::string("replay.truncated_audit"));
}

void TestAudit::acceptedHashAndNondeterminismNote() {
    SessionAudit audit;
    markAccepted(audit, "abc");
    QCOMPARE(audit.acceptedScoreHash, std::string("abc"));
    const auto j = auditToJson(audit);
    QVERIFY(j["nondeterminism"].asString().find("nondeterministic") != std::string::npos);
    QCOMPARE(j["nondeterminism"].asString(), std::string(kNondeterminismNote));
}

MG_QTEST_GUILESS_MAIN(test_audit, TestAudit)
#include "test_audit.moc"
