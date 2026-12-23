// MG-180 session audit and replay (core, Qt-free library code; QtTest only as the harness). Scripted providers only:
// audit/replay protocol evidence, never a real model run. Hash expectations are recomputed here from the documented
// canonical JSON (research R2) as an independent oracle.
#include "mg_test_main.h"
#include <QtTest>

#include <regex>

#include "midigenesis/ai/audit.h"
#include "midigenesis/ai/privacy.h"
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
// MG-4171: a tool call whose input holds a path and a personal name in a nested string and in an array.
const char* kPlantedPath = "C:/" "Users/x/b.mid";
ToolCall plantedCall() {
    return {"call_1", "set_tempo",
            Json::parse(std::string(R"({"bpm":96,"keep":true,"none":null,"note":{"who":"for Alexandra"},"files":[")") + kPlantedPath +
                        R"(",3]})")
                .value()};
}
StructuredResponse withCalls(std::vector<ToolCall> calls, const std::string& text = R"({"title":"t"})") {
    StructuredResponse s = ok(text);
    s.toolCalls = std::move(calls);
    return s;
}
// MG-4171 FR-001: the names under which the send path (MG-660) takes the whole value out, also in the spellings that only
// its rule for tool inputs knows (accessToken). Every value is invented and looks like an ordinary word to the text scan.
const char* const kCredentialNames[] = {"password",      "passwd",      "secret",     "api_key",      "apiKey",        "API-KEY",
                                        "x-api-key",     "accessToken", "access_token", "refresh_token", "auth_token", "api_token",
                                        "id_token",      "bearer_token", "session_token", "client_secret", "authorization"};
const std::string kInvented = "quiet-otter";
ToolCall credentialCall() {
    Json input = Json::object();
    int i = 0;
    for (const char* name : kCredentialNames) input[name] = Json(kInvented + "-" + std::to_string(++i));
    Json login = Json::object();
    login["password"] = Json(kInvented + "-nested");
    login["passwd"] = Json(471147);  // not a string: taken out as well
    login["secret"] = Json(JsonArray{Json(kInvented + "-list")});
    login["api_key"] = Json();  // no value: stays null
    input["logins"] = Json(JsonArray{login});
    input["token"] = Json("w1-7");  // a revision token of the product, no credential
    input["bpm"] = Json(96);
    return {"call_1", "set_tempo", input};
}
bool holdsNoInvented(const std::string& s) { return s.find(kInvented) == std::string::npos && s.find("471147") == std::string::npos; }
// The next request of a session: the answer goes back with the result of its call, or with the next words of the person.
StructuredRequest followUp(const StructuredResponse& answer, const std::string& result = "done") {
    StructuredRequest r = req();
    ChatTurn assistant;
    assistant.role = "assistant";
    assistant.text = answer.text;
    assistant.toolCalls = answer.toolCalls;
    ChatTurn user;
    user.role = "user";
    if (answer.toolCalls.empty())
        user.text = result;
    else
        user.toolResults = {{"call_1", result, false}};
    r.turns.push_back(assistant);
    r.turns.push_back(user);
    return r;
}
bool holdsNoPlanted(const std::string& s) { return s.find("Alexandra") == std::string::npos && s.find("Users") == std::string::npos; }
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
    void toolCallsAreRedactedLikeText();
    void flagCoversWhatAReplayServes();
    void nothingKeptWithoutTranscript();
    void credentialNamesAreRedactedInToolCalls();
    void divergenceAfterRedactionNamesTheRedaction();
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

// MG-4171 US1: tool calls in a kept transcript are redacted like the text; name, id, keys and non-strings stay.
void TestAudit::toolCallsAreRedactedLikeText() {
    const ToolCall clean{"call_2", "set_tempo", Json::parse(R"({"bpm":120,"mood":"calm"})").value()};
    ScriptedModelProvider inner("scripted", caps(), {withCalls({plantedCall()}), ok(), withCalls({clean})});
    SessionAudit audit;
    RecordingProvider rec(inner, audit, true, policy());
    QVERIFY(rec.send(req()).ok);
    // a request that sends back an earlier tool call and an error result naming a path
    StructuredRequest back = req();
    ChatTurn assistant;
    assistant.role = "assistant";
    assistant.toolCalls = {plantedCall()};
    ChatTurn user;
    user.role = "user";
    user.toolResults = {{"call_1", std::string("could not open ") + kPlantedPath, true}};
    back.turns.push_back(assistant);
    back.turns.push_back(user);
    QVERIFY(rec.send(back).ok);
    QVERIFY(rec.send(req()).ok);

    const auto& t0 = *audit.records[0].transcript;
    QCOMPARE(t0.toolCalls.size(), std::size_t(1));
    QCOMPARE(t0.toolCalls[0].id, std::string("call_1"));
    QCOMPARE(t0.toolCalls[0].name, std::string("set_tempo"));
    const Json& in = t0.toolCalls[0].input;
    QVERIFY(holdsNoPlanted(in.dump()));
    QCOMPARE(in["bpm"].asInt(), std::int64_t(96));
    QVERIFY(in["keep"].asBool() && in["none"].isNull());
    QVERIFY(in["note"]["who"].asString().find("[personal]") != std::string::npos);
    QCOMPARE(in["files"].asArray().size(), std::size_t(2));
    QVERIFY(in["files"].asArray()[0].asString().find("[path]") != std::string::npos);
    QCOMPARE(in["files"].asArray()[1].asInt(), std::int64_t(3));

    const auto& t1 = *audit.records[1].transcript;
    QVERIFY(holdsNoPlanted(t1.request));
    QVERIFY(t1.request.find("  tool_call set_tempo call_1: ") != std::string::npos);
    QVERIFY(t1.request.find("  tool_result call_1 (error): could not open [path]") != std::string::npos);
    // hashes stay over what was sent (FR-005), in the record's own fingerprint version (MG-4170)
    QCOMPARE(audit.records[1].requestHashVersion, kRequestHashVersion);
    QCOMPARE(audit.records[1].requestHash, requestHash(back, audit.records[1].requestHashVersion));

    const auto& t2 = *audit.records[2].transcript;
    QCOMPARE(t2.toolCalls.size(), std::size_t(1));
    QCOMPARE(t2.toolCalls[0].input.dump(), clean.input.dump());  // nothing to redact: kept exactly
    QVERIFY(holdsNoPlanted(auditToJson(audit).dump()));
}

// MG-4171 US2: the flag is set when redaction changed what a replay serves back (answer text or a tool call input).
void TestAudit::flagCoversWhatAReplayServes() {
    ScriptedModelProvider inner("scripted", caps(),
                                {ok(R"(plan by Alexandra)"), withCalls({plantedCall()}), ok(), ok()});
    SessionAudit audit;
    RecordingProvider rec(inner, audit, true, policy());
    QVERIFY(rec.send(req()).ok);                         // answer text only
    QVERIFY(rec.send(req()).ok);                         // tool call input only
    QVERIFY(rec.send(req("for Alexandra")).ok);          // request only
    QVERIFY(rec.send(req()).ok);                         // nothing
    QVERIFY(audit.records[0].transcript->redactionAltered);
    QVERIFY(audit.records[1].transcript->redactionAltered);
    QVERIFY(!audit.records[2].transcript->redactionAltered);
    QVERIFY(audit.records[2].transcript->request.find("[personal]") != std::string::npos);
    QVERIFY(!audit.records[3].transcript->redactionAltered);

    // a replay of the tool-call-only exchange serves the redacted input and says it may differ
    ScriptedModelProvider inner2("scripted", caps(), {withCalls({plantedCall()})});
    SessionAudit one;
    RecordingProvider rec2(inner2, one, true, policy());
    QVERIFY(rec2.send(req()).ok);
    ReplayProvider replay(one);
    QVERIFY(!replay.redactionAltered());
    const auto r = replay.send(req());
    QVERIFY(r.ok);
    QCOMPARE(r.toolCalls.size(), std::size_t(1));
    QVERIFY(holdsNoPlanted(r.toolCalls[0].input.dump()));
    QVERIFY(replay.redactionAltered());
}

// MG-4171 US3: with the transcript off nothing of the exchange is kept, tool calls included.
void TestAudit::nothingKeptWithoutTranscript() {
    ScriptedModelProvider inner("scripted", caps(), {withCalls({plantedCall()}, "answer for Alexandra")});
    SessionAudit audit;
    RecordingProvider rec(inner, audit, false, policy());
    StructuredRequest r = req(std::string("for Alexandra from ") + kPlantedPath);
    ChatTurn assistant;
    assistant.role = "assistant";
    assistant.toolCalls = {plantedCall()};
    ChatTurn user;
    user.role = "user";
    user.toolResults = {{"call_1", kPlantedPath, false}};
    r.turns.push_back(assistant);
    r.turns.push_back(user);
    QVERIFY(rec.send(r).ok);
    QVERIFY(!audit.transcriptIncluded);
    QVERIFY(!audit.records[0].transcript.has_value());
    const auto j = auditToJson(audit).dump();
    QVERIFY(holdsNoPlanted(j));
    QVERIFY(j.find("answer for") == std::string::npos);
}

// MG-4171 FR-001, FR-003: a value under a credential name is taken out of a kept tool call by the send path's own rule.
// Planted fault: each string value is checked without its name, so {"password": "..."} stays in clear and the flag false.
void TestAudit::credentialNamesAreRedactedInToolCalls() {
    ToolCall gone{"call_2", "set_tempo", Json::object()};
    gone.input["password"] = Json("[secret]");  // already taken out: nothing changes
    const auto answer = withCalls({credentialCall()});
    ScriptedModelProvider inner("scripted", caps(), {answer, ok(), withCalls({gone})});
    SessionAudit audit;
    RecordingProvider rec(inner, audit, true, policy());
    QVERIFY(rec.send(req()).ok);
    const StructuredRequest back = followUp(answer);
    QVERIFY(rec.send(back).ok);
    QVERIFY(rec.send(req()).ok);

    // the kept tool call
    const auto& t0 = *audit.records[0].transcript;
    QCOMPARE(t0.toolCalls.size(), std::size_t(1));
    const Json& in = t0.toolCalls[0].input;
    QVERIFY2(holdsNoInvented(in.dump()), in.dump().c_str());
    for (const char* name : kCredentialNames) QVERIFY2(in[name].isString() && in[name].asString() == "[secret]", name);
    const Json& login = in["logins"].asArray()[0];
    for (const char* name : {"password", "passwd", "secret"})
        QVERIFY2(login[name].isString() && login[name].asString() == "[secret]", name);
    QVERIFY(login.contains("api_key") && login["api_key"].isNull());
    QCOMPARE(in["token"].asString(), std::string("w1-7"));
    QCOMPARE(in["bpm"].asInt(), std::int64_t(96));
    QVERIFY(t0.redactionAltered);  // the flag: only the tool call was changed here

    // the kept request line, equal to what the send path makes of the same call
    const auto& t1 = *audit.records[1].transcript;
    QVERIFY2(holdsNoInvented(t1.request), t1.request.c_str());
    const std::string sent = sanitizeRequest(back, policy()).turns[1].toolCalls[0].input.dump();
    QCOMPARE(in.dump(), sent);
    QVERIFY(t1.request.find("  tool_call set_tempo call_1: " + sent + "\n") != std::string::npos);

    QVERIFY(!audit.records[2].transcript->redactionAltered);
    QVERIFY(holdsNoInvented(auditToJson(audit).dump()));
}

// MG-4170 FR-008: after a redacted answer the replay sends the replaced text back, so it stops at the next record; the
// message names the redaction, not a tool with new ids. Planted fault: the message that always blames the tool.
void TestAudit::divergenceAfterRedactionNamesTheRedaction() {
    const std::string kRedacted = "was redacted when this session was recorded";
    const std::vector<StructuredResponse> answers = {withCalls({plantedCall()}), withCalls({credentialCall()}), ok("plan by Alexandra")};
    for (const auto& answer : answers) {
        ScriptedModelProvider inner("scripted", caps(), {answer, ok()});
        SessionAudit audit;
        RecordingProvider rec(inner, audit, true, policy());
        QVERIFY(rec.send(req()).ok);
        QVERIFY(rec.send(followUp(answer)).ok);
        ReplayProvider replay(audit);
        const auto served = replay.send(req());
        QVERIFY(served.ok && replay.redactionAltered());
        const auto stopped = replay.send(followUp(served));  // the same tool result as recorded
        const std::string& why = stopped.failure.message;
        QCOMPARE(stopped.failure.code, std::string("replay.diverged"));
        QVERIFY2(why.find("record 2") != std::string::npos, why.c_str());
        QVERIFY2(why.find(kRedacted) != std::string::npos && why.find("even if the song is unchanged") != std::string::npos, why.c_str());
        QVERIFY2(why.find("new id or revision") == std::string::npos, why.c_str());
        // a recording from before fingerprint version 2 is still replayed as it was
        if (!answer.toolCalls.empty()) {
            SessionAudit old = audit;
            for (auto& r : old.records) {
                r.requestHash = r.requestHashV1;
                r.requestHashVersion = 1;
                r.requestHashV1.clear();
            }
            ReplayProvider before(old);
            const auto first = before.send(req());
            QVERIFY(first.ok && before.send(followUp(first)).ok && before.served() == 2);
        }
    }
    // without a redacted answer the other causes keep their messages
    const auto clean = withCalls({ToolCall{"call_1", "set_tempo", Json::parse(R"({"bpm":120})").value()}});
    ScriptedModelProvider inner("scripted", caps(), {clean, ok()});
    SessionAudit audit;
    RecordingProvider rec(inner, audit, true, policy());
    QVERIFY(rec.send(req()).ok);
    QVERIFY(rec.send(followUp(clean, "revision 1")).ok);
    ReplayProvider replay(audit);
    const auto stopped = replay.send(followUp(replay.send(req()), "revision 2"));
    QVERIFY(stopped.failure.message.find("new id or revision") != std::string::npos);
    QVERIFY(stopped.failure.message.find("redacted") == std::string::npos);
}

MG_QTEST_GUILESS_MAIN(test_audit, TestAudit)
#include "test_audit.moc"
