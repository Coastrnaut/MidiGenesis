// MG-167 provider contract (core, Qt-free library code; QtTest only as the harness). Every provider here is
// either the offline provider or a scripted mock: these tests prove the contract and protocol handling only,
// never model quality or a real model run (real-provider validation is MG-181).
#include "mg_test_main.h"
#include <QtTest>

#include "midigenesis/ai/provider.h"

using namespace mg;
using namespace mg::ai;

namespace {
const char* kPlanJson = R"({"title":"T","genre":"ambient","tempo":70,"key":{"tonic":0,"scale":"major"},"sections":[{"label":"a","type":"emerge","bars":8,"energy":0.3}],"tracks":[{"role":"pad","engine":"ambient_texture"}]})";
const char* kSecretPrompt = "SECRET-PROMPT-TEXT-1234";

StructuredRequest basicRequest() {
    StructuredRequest r;
    r.model = "test-model";
    r.system = "You are a test.";
    r.turns = {{"user", "hello"}};
    r.maxTokens = 64;
    return r;
}

StructuredResponse claudeToolReply() {
    StructuredResponse s;
    s.ok = true;
    s.text = "I will call a tool.";
    s.model = "claude-shaped-mock";
    s.stopReason = StopReason::ToolUse;
    s.stopReasonRaw = "tool_use";
    s.usage = {12, 34, 0, 5, true};
    s.requestId = "req_mock_1";
    JsonObject in;
    in["bars"] = Json(4);
    s.toolCalls.push_back({"toolu_1", "transpose", Json(in)});
    return s;
}

StructuredResponse failure(FailureKind k) {
    StructuredResponse s;
    s.failure = makeFailure(k, "mock." + failureKindName(k), "scripted failure");
    return s;
}

StructuredResponse textReply(const std::string& text) {
    StructuredResponse s;
    s.ok = true;
    s.text = text;
    s.model = "mock-model";
    s.stopReason = StopReason::EndTurn;
    s.stopReasonRaw = "end_turn";
    return s;
}
}  // namespace

class TestProviderContract : public QObject {
    Q_OBJECT
private slots:
    void httpStatusOracle();
    void stopReasonOracle();
    void capabilitiesPerFamily();
    void requestValidationNeverReachesTransport();
    void toolCallValidation();
    void claudeShapedMockStructuredResponse();
    void offlineProviderFails();
    void fallbackChainRefusesRemote();
    void planFallbackPreservesAlgorithmic();
    void failureTextHasNoPrompt();
};

// Independent oracle from the official error list (S071, fetched 2026-11-30).
void TestProviderContract::httpStatusOracle() {
    struct Row { int status; FailureKind kind; bool retry; };
    const Row rows[] = {
        {400, FailureKind::InvalidRequest, false}, {401, FailureKind::Authentication, false},
        {402, FailureKind::SpendLimit, false},     {403, FailureKind::Permission, false},
        {404, FailureKind::NotFound, false},       {408, FailureKind::Timeout, true},
        {413, FailureKind::InvalidRequest, false}, {418, FailureKind::InvalidRequest, false},
        {429, FailureKind::RateLimited, true},     {500, FailureKind::ServerError, true},
        {503, FailureKind::ServerError, true},     {504, FailureKind::Timeout, true},
        {529, FailureKind::Overloaded, true},
    };
    for (const auto& r : rows) {
        QCOMPARE(failureKindForHttpStatus(r.status), r.kind);
        QCOMPARE(isRetryable(r.kind), r.retry);
        QCOMPARE(makeFailure(r.kind, "c", "m", r.status).retryable, r.retry);
    }
    // Closed retryable set (FR-013).
    const FailureKind notRetryable[] = {FailureKind::Offline, FailureKind::PolicyRefused, FailureKind::ConsentRequired,
                                        FailureKind::CredentialMissing, FailureKind::Cancelled, FailureKind::MalformedResponse,
                                        FailureKind::Refusal, FailureKind::Unsupported, FailureKind::SpendLimit,
                                        FailureKind::RemoteFallbackRefused, FailureKind::LimitExceeded};
    for (auto k : notRetryable) QVERIFY2(!isRetryable(k), failureKindName(k).c_str());
    QVERIFY(isRetryable(FailureKind::Network));
}

// Documented stop reasons (S067 + Messages reference, fetched 2026-11-30) and OpenAI-compatible finish reasons.
void TestProviderContract::stopReasonOracle() {
    QCOMPARE(parseStopReason("end_turn"), StopReason::EndTurn);
    QCOMPARE(parseStopReason("max_tokens"), StopReason::MaxTokens);
    QCOMPARE(parseStopReason("stop_sequence"), StopReason::StopSequence);
    QCOMPARE(parseStopReason("tool_use"), StopReason::ToolUse);
    QCOMPARE(parseStopReason("pause_turn"), StopReason::PauseTurn);
    QCOMPARE(parseStopReason("refusal"), StopReason::Refusal);
    QCOMPARE(parseStopReason("model_context_window_exceeded"), StopReason::ContextWindowExceeded);
    QCOMPARE(parseStopReason("some_future_reason"), StopReason::Unknown);
    QCOMPARE(parseStopReason(""), StopReason::None);
    QCOMPARE(stopReasonFromFinishReason("stop"), StopReason::EndTurn);
    QCOMPARE(stopReasonFromFinishReason("length"), StopReason::MaxTokens);
    QCOMPARE(stopReasonFromFinishReason("tool_calls"), StopReason::ToolUse);
    QCOMPARE(stopReasonFromFinishReason("content_filter"), StopReason::Refusal);
    QCOMPARE(stopReasonFromFinishReason("weird"), StopReason::Unknown);
    QCOMPARE(stopReasonName(StopReason::ContextWindowExceeded), std::string("model_context_window_exceeded"));
}

void TestProviderContract::capabilitiesPerFamily() {
    const auto off = offlineCapabilities();
    QCOMPARE(off.kind, ProviderKind::Offline);
    QVERIFY(!off.remote && !off.toolUse && !off.structuredOutput && !off.streaming && !off.systemPrompt);
    QVERIFY(!off.requiresCredential && !off.requiresConsent);
    QCOMPARE(off.maxOutputTokens, 0);
    const auto cl = claudeCapabilities();
    QCOMPARE(cl.kind, ProviderKind::Claude);
    QVERIFY(cl.remote && cl.toolUse && cl.structuredOutput && cl.systemPrompt && cl.requiresCredential && cl.requiresConsent);
    const auto loc = localCompatibleCapabilities(false);
    QCOMPARE(loc.kind, ProviderKind::LocalCompatible);
    QVERIFY(!loc.remote && !loc.requiresConsent && !loc.requiresCredential && loc.toolUse);
    QVERIFY(localCompatibleCapabilities(true).remote && localCompatibleCapabilities(true).requiresConsent);
    QCOMPARE(providerKindName(ProviderKind::LocalCompatible), std::string("local-compatible"));
}

void TestProviderContract::requestValidationNeverReachesTransport() {
    auto caps = localCompatibleCapabilities(false);
    caps.toolUse = false;
    caps.structuredOutput = false;
    ScriptedModelProvider p("local-mock", caps, {textReply("x")});
    auto expectKind = [&](StructuredRequest r, FailureKind k) {
        auto resp = p.send(r);
        QVERIFY(!resp.ok);
        QCOMPARE(resp.failure.kind, k);
        QCOMPARE(p.calls(), 0);
    };
    auto r = basicRequest();
    r.turns.clear();
    expectKind(r, FailureKind::InvalidRequest);
    r = basicRequest();
    r.maxTokens = 0;
    expectKind(r, FailureKind::InvalidRequest);
    r = basicRequest();
    r.turns = {{"assistant", "prefill"}};
    expectKind(r, FailureKind::InvalidRequest);
    r = basicRequest();
    r.turns = {{"user", "a"}, {"system", "b"}};
    expectKind(r, FailureKind::InvalidRequest);
    r = basicRequest();
    r.tools.push_back({"transpose", "Transpose notes", Json::object(), true});
    expectKind(r, FailureKind::Unsupported);
    r = basicRequest();
    r.outputSchema = Json::object();
    expectKind(r, FailureKind::Unsupported);
    ScriptedModelProvider toolsOk("claude-mock", claudeCapabilities(), {textReply("x")});
    r = basicRequest();
    r.tools.push_back({"bad name!", "x", Json::object(), true});
    auto bad = toolsOk.send(r);
    QCOMPARE(bad.failure.kind, FailureKind::InvalidRequest);
    r.tools = {{"ok_name", "x", Json(42), true}};
    QCOMPARE(toolsOk.send(r).failure.kind, FailureKind::InvalidRequest);  // schema must be an object
    QCOMPARE(toolsOk.calls(), 0);
    // A valid request reaches the script.
    QVERIFY(p.send(basicRequest()).ok);
    QCOMPARE(p.calls(), 1);
}

void TestProviderContract::toolCallValidation() {
    JsonObject o;
    QVERIFY(!validateToolCalls({{"a", "t", Json(o)}}).has_value());
    QCOMPARE(validateToolCalls({{"", "t", Json(o)}})->kind, FailureKind::MalformedResponse);
    QCOMPARE(validateToolCalls({{"a", "", Json(o)}})->kind, FailureKind::MalformedResponse);
    QCOMPARE(validateToolCalls({{"a", "t", Json(o)}, {"a", "u", Json(o)}})->kind, FailureKind::MalformedResponse);
    QCOMPARE(validateToolCalls({{"a", "t", Json("text")}})->kind, FailureKind::MalformedResponse);
    // A scripted response carrying a malformed tool call is reported as malformed, not passed through.
    auto bad = claudeToolReply();
    bad.toolCalls.push_back(bad.toolCalls.front());
    ScriptedModelProvider p("claude-mock", claudeCapabilities(), {bad});
    auto r = p.send(basicRequest());
    QVERIFY(!r.ok);
    QCOMPARE(r.failure.kind, FailureKind::MalformedResponse);
}

void TestProviderContract::claudeShapedMockStructuredResponse() {
    ScriptedModelProvider p("claude-mock", claudeCapabilities(), {claudeToolReply()});
    auto req = basicRequest();
    JsonObject schema;
    schema["type"] = Json("object");
    req.tools.push_back({"transpose", "Transpose a selection", Json(schema), true});
    auto r = p.send(req);
    QVERIFY(r.ok);
    QVERIFY(r.isMock);
    QCOMPARE(r.providerKind, ProviderKind::Claude);
    QCOMPARE(r.providerName, std::string("claude-mock"));
    QCOMPARE(r.text, std::string("I will call a tool."));
    QCOMPARE(r.stopReason, StopReason::ToolUse);
    QCOMPARE(r.toolCalls.size(), std::size_t(1));
    QCOMPARE(r.toolCalls[0].id, std::string("toolu_1"));
    QCOMPARE(r.toolCalls[0].name, std::string("transpose"));
    QCOMPARE(r.toolCalls[0].input["bars"].asInt(), std::int64_t(4));
    QVERIFY(r.usage.reported);
    QCOMPARE(r.usage.inputTokens, std::int64_t(12));
    QCOMPARE(r.usage.outputTokens, std::int64_t(34));
    QCOMPARE(r.usage.cacheReadInputTokens, std::int64_t(5));
    QCOMPARE(r.requestId, std::string("req_mock_1"));
    QCOMPARE(r.failure.kind, FailureKind::None);
    QCOMPARE(p.lastRequest().tools.size(), std::size_t(1));
    // Scripts repeat the last entry.
    QVERIFY(p.send(basicRequest()).ok);
    QCOMPARE(p.calls(), 2);
    // A scripted failure keeps ok == false and identity fields.
    ScriptedModelProvider f("claude-mock", claudeCapabilities(), {failure(FailureKind::Overloaded)});
    auto fr = f.send(basicRequest());
    QVERIFY(!fr.ok);
    QCOMPARE(fr.failure.kind, FailureKind::Overloaded);
    QVERIFY(fr.failure.retryable);
    QVERIFY(fr.isMock);
}

void TestProviderContract::offlineProviderFails() {
    OfflineProvider off;
    QVERIFY(!off.isMock());
    auto r = off.send(basicRequest());
    QVERIFY(!r.ok);
    QCOMPARE(r.failure.kind, FailureKind::Offline);
    QVERIFY(!r.failure.retryable);
    QVERIFY(!r.usage.reported);
    QCOMPARE(r.usage.inputTokens, std::int64_t(0));
    QVERIFY(r.text.empty());
    QCOMPARE(r.providerKind, ProviderKind::Offline);
}

void TestProviderContract::fallbackChainRefusesRemote() {
    ScriptedModelProvider primary("local-mock", localCompatibleCapabilities(false), {failure(FailureKind::Network)});
    ScriptedModelProvider remote("claude-mock", claudeCapabilities(), {textReply("remote")});
    auto refused = sendWithLocalFallback(primary, &remote, basicRequest());
    QVERIFY(!refused.ok);
    QCOMPARE(refused.failure.kind, FailureKind::RemoteFallbackRefused);
    QCOMPARE(primary.calls(), 0);
    QCOMPARE(remote.calls(), 0);
    ScriptedModelProvider local("local-mock-2", localCompatibleCapabilities(false), {textReply("local")});
    auto ok = sendWithLocalFallback(primary, &local, basicRequest());
    QVERIFY(ok.ok);
    QCOMPARE(ok.text, std::string("local"));
    QCOMPARE(primary.calls(), 1);
    QCOMPARE(local.calls(), 1);
    // No fallback: the primary failure is returned unchanged.
    auto none = sendWithLocalFallback(primary, nullptr, basicRequest());
    QCOMPARE(none.failure.kind, FailureKind::Network);
}

void TestProviderContract::planFallbackPreservesAlgorithmic() {
    OfflineProvider off;
    FallbackReport rep;
    auto plan = planWithModelFallback(&off, "ambient, 60 bpm, 1 minute", 2, 7, &rep);
    QVERIFY(plan.ok());
    QVERIFY(!rep.usedProvider);
    QCOMPARE(plan.value().provenance, std::string("algorithmic"));
    QVERIFY2(rep.note.find("offline") != std::string::npos, rep.note.c_str());
    ScriptedModelProvider broken("local-mock", localCompatibleCapabilities(false), {failure(FailureKind::MalformedResponse)});
    auto p2 = planWithModelFallback(&broken, "jazz", 1, 7, &rep);
    QVERIFY(p2.ok());
    QCOMPARE(p2.value().provenance, std::string("algorithmic"));
    QVERIFY2(rep.note.find("malformed_response") != std::string::npos, rep.note.c_str());
    ScriptedModelProvider good("claude-mock", claudeCapabilities(), {textReply(kPlanJson)});
    auto p3 = planWithModelFallback(&good, "ambient", 1, 7, &rep);
    QVERIFY(p3.ok());
    QVERIFY(rep.usedProvider);
    QCOMPARE(p3.value().provenance, std::string("mock"));  // never labelled as a real model
    auto p4 = planWithModelFallback(nullptr, "ambient", 1, 7, &rep);
    QVERIFY(p4.ok());
    QCOMPARE(p4.value().provenance, std::string("algorithmic"));
}

void TestProviderContract::failureTextHasNoPrompt() {
    ScriptedModelProvider p("local-mock", localCompatibleCapabilities(false), {failure(FailureKind::ServerError)});
    auto req = basicRequest();
    req.turns = {{"user", kSecretPrompt}};
    auto r = p.send(req);
    const std::string d = describeFailure(r.failure);
    QVERIFY(d.find(kSecretPrompt) == std::string::npos);
    QVERIFY(d.rfind("[server_error]", 0) == 0);
    ModelPlanProvider adapter(p, "m", 64, mg::ai::SongContent::noSong());
    auto pr = adapter.complete("sys", kSecretPrompt);
    QVERIFY(!pr.ok);
    QVERIFY(pr.error.find(kSecretPrompt) == std::string::npos);
    QCOMPARE(adapter.lastFailure().kind, FailureKind::ServerError);
}

MG_QTEST_GUILESS_MAIN(test_provider_contract, TestProviderContract)
#include "test_provider_contract.moc"
