// MG-174 strict client tool use (core, Qt-free code under a QtTest harness). Scripted providers only: these tests
// prove the loop protocol (correlation ids, schema validation, refusal of unknown tools, bounds, stop reasons),
// never model quality. Real-provider behaviour is MG-181.
#include "mg_test_main.h"
#include <QtTest>

#include "midigenesis/ai/toolloop.h"

using namespace mg;
using namespace mg::ai;

namespace {
Json parse(const std::string& s) {
    auto j = Json::parse(s);
    if (!j) qFatal("fixture JSON invalid: %s", j.error().message.c_str());
    return j.value();
}
StructuredResponse toolUse(std::vector<ToolCall> calls, const std::string& text = "") {
    StructuredResponse r;
    r.text = text;
    r.toolCalls = std::move(calls);
    r.stopReason = StopReason::ToolUse;
    r.stopReasonRaw = "tool_use";
    r.usage = {10, 5, 0, 0, true};
    return r;
}
StructuredResponse endTurn(const std::string& text) {
    StructuredResponse r;
    r.text = text;
    r.stopReason = StopReason::EndTurn;
    r.stopReasonRaw = "end_turn";
    r.usage = {20, 7, 0, 0, true};
    return r;
}
StructuredResponse stopWith(StopReason s, const std::string& raw) {
    StructuredResponse r;
    r.text = "partial";
    r.stopReason = s;
    r.stopReasonRaw = raw;
    return r;
}

struct Fixture {
    std::vector<std::string> calls;  // handler invocations "name:input"
    std::vector<ClientTool> tools;
    Fixture() {
        ClientTool key;
        key.definition = {"get_key", "Current key of the song", parse(R"({"type":"object","properties":{},"additionalProperties":false})"), true};
        key.handler = [this](const Json& in) { calls.push_back("get_key:" + in.dump()); return ToolOutcome{true, "C minor"}; };
        ClientTool chord;
        chord.definition = {"suggest_chord", "Suggest a chord for a bar",
                            parse(R"({"type":"object","properties":{"bar":{"type":"integer"},"style":{"type":"string","enum":["pop","jazz"]}},"required":["bar"],"additionalProperties":false})"),
                            true};
        chord.handler = [this](const Json& in) {
            calls.push_back("suggest_chord:" + in.dump());
            if (in["bar"].asInt() > 100) return ToolOutcome{false, "bar out of range"};
            return ToolOutcome{true, "Cm7 at bar " + std::to_string(in["bar"].asInt())};
        };
        tools = {key, chord};
    }
};
StructuredRequest baseRequest() {
    StructuredRequest r;
    r.system = "You help with harmony.";
    r.turns = {{"user", "Suggest chords for bars 1 and 2."}};
    r.maxTokens = 512;
    return r;
}
}  // namespace

class TestToolLoop : public QObject {
    Q_OBJECT
private slots:
    void multiTurnSequence();
    void unknownToolIsRefused();
    void invalidInputGetsErrorResultThenRecovers();
    void tooManyInvalidInputsStop();
    void toolErrorsAreReportedWithIsError();
    void correlationIdsAreChecked();
    void loopIsBounded();
    void stopReasons();
    void pauseTurnResendsAssistantContent();
    void definitionsAreValidatedLocally();
    void providerFailurePropagates();
    void requestValidationOfToolTurns();
    void resultsAreClipped();
};

void TestToolLoop::multiTurnSequence() {
    Fixture fx;
    ScriptedModelProvider p("claude-mock", claudeCapabilities(),
                            {toolUse({{"toolu_1", "get_key", parse("{}")}}, "Let me check the key."),
                             toolUse({{"toolu_2", "suggest_chord", parse(R"({"bar":1})")}, {"toolu_3", "suggest_chord", parse(R"({"bar":2,"style":"jazz"})")}}),
                             endTurn("Use Cm7 in bars 1 and 2.")});
    ToolLoopOptions o;
    o.correlationId = "corr-test-1";
    const auto r = runToolLoop(p, baseRequest(), fx.tools, o);
    QVERIFY2(r.ok, r.failure.message.c_str());
    QCOMPARE(r.text, std::string("Use Cm7 in bars 1 and 2."));
    QCOMPARE(r.iterations, 3);
    QCOMPARE(p.calls(), 3);
    QCOMPARE(r.toolCallsExecuted, 3);
    QCOMPARE(r.stopReason, StopReason::EndTurn);
    QCOMPARE(fx.calls, (std::vector<std::string>{"get_key:{}", R"(suggest_chord:{"bar":1})", R"(suggest_chord:{"bar":2,"style":"jazz"})"}));
    QCOMPARE(r.correlationId, std::string("corr-test-1"));
    QCOMPARE(int(r.log.size()), 3);
    for (const auto& e : r.log) QCOMPARE(e.correlationId, std::string("corr-test-1"));
    QCOMPARE(r.log[1].toolUseId, std::string("toolu_2"));
    QCOMPARE(r.usage.inputTokens, std::int64_t(40));
    QCOMPARE(r.usage.outputTokens, std::int64_t(17));
    QVERIFY(r.usage.reported);
    // The last request carried the whole conversation: user, assistant(tool_use), user(tool_result), ...
    const auto& turns = p.lastRequest().turns;
    QCOMPARE(int(turns.size()), 5);
    QCOMPARE(turns[1].role, std::string("assistant"));
    QCOMPARE(turns[1].text, std::string("Let me check the key."));
    QCOMPARE(int(turns[1].toolCalls.size()), 1);
    QCOMPARE(turns[2].role, std::string("user"));
    QCOMPARE(int(turns[2].toolResults.size()), 1);
    QCOMPARE(turns[2].toolResults[0].toolUseId, std::string("toolu_1"));
    QCOMPARE(turns[2].toolResults[0].content, std::string("C minor"));
    QCOMPARE(int(turns[4].toolResults.size()), 2);  // parallel calls answered in order
    QCOMPARE(turns[4].toolResults[0].toolUseId, std::string("toolu_2"));
    QCOMPARE(turns[4].toolResults[1].toolUseId, std::string("toolu_3"));
    QCOMPARE(int(p.lastRequest().tools.size()), 2);  // the same tools on every request
    QVERIFY(p.lastRequest().tools[0].strict);
    QCOMPARE(int(r.transcript.size()), 6);
}

void TestToolLoop::unknownToolIsRefused() {
    Fixture fx;
    ScriptedModelProvider p("claude-mock", claudeCapabilities(),
                            {toolUse({{"toolu_1", "get_key", parse("{}")}, {"toolu_2", "delete_all_files", parse("{}")}}), endTurn("done")});
    const auto r = runToolLoop(p, baseRequest(), fx.tools);
    QVERIFY(!r.ok);
    QCOMPARE(r.failure.code, std::string("tool.unknown"));
    QCOMPARE(r.failure.kind, FailureKind::Unsupported);
    QVERIFY(fx.calls.empty());  // nothing of that turn ran, not even the known tool
    QCOMPARE(p.calls(), 1);
    QCOMPARE(r.toolCallsExecuted, 0);
    QVERIFY(!r.log.empty());
    QCOMPARE(r.log.back().tool, std::string("delete_all_files"));
    QVERIFY(!r.log.back().executed);
}

void TestToolLoop::invalidInputGetsErrorResultThenRecovers() {
    Fixture fx;
    ScriptedModelProvider p("claude-mock", claudeCapabilities(),
                            {toolUse({{"toolu_1", "suggest_chord", parse(R"({"bar":"one"})")}}), toolUse({{"toolu_2", "suggest_chord", parse(R"({"bar":1})")}}),
                             endTurn("ok")});
    const auto r = runToolLoop(p, baseRequest(), fx.tools);
    QVERIFY2(r.ok, r.failure.message.c_str());
    QCOMPARE(fx.calls, (std::vector<std::string>{R"(suggest_chord:{"bar":1})"}));  // the invalid call never ran
    const auto& turns = p.lastRequest().turns;
    QVERIFY(turns[2].toolResults[0].isError);
    QVERIFY(turns[2].toolResults[0].content.find("/bar") != std::string::npos);
    QVERIFY(!r.log[0].executed);
    QVERIFY(r.log[0].isError);
}

void TestToolLoop::tooManyInvalidInputsStop() {
    Fixture fx;
    ScriptedModelProvider p("claude-mock", claudeCapabilities(), {toolUse({{"toolu_1", "suggest_chord", parse(R"({"extra":true,"bar":1})")}}),
                                                                   toolUse({{"toolu_2", "suggest_chord", parse(R"({})")}}),
                                                                   toolUse({{"toolu_3", "suggest_chord", parse(R"({"bar":1,"style":"metal"})")}})});
    const auto r = runToolLoop(p, baseRequest(), fx.tools);
    QVERIFY(!r.ok);
    QCOMPARE(r.failure.code, std::string("tool.invalid_input"));
    QVERIFY(fx.calls.empty());
    QCOMPARE(p.calls(), 3);
}

void TestToolLoop::toolErrorsAreReportedWithIsError() {
    Fixture fx;
    ScriptedModelProvider p("claude-mock", claudeCapabilities(), {toolUse({{"toolu_1", "suggest_chord", parse(R"({"bar":500})")}}), endTurn("sorry")});
    const auto r = runToolLoop(p, baseRequest(), fx.tools);
    QVERIFY(r.ok);
    const auto& res = p.lastRequest().turns[2].toolResults[0];
    QVERIFY(res.isError);
    QCOMPARE(res.content, std::string("bar out of range"));
    QVERIFY(r.log[0].executed && r.log[0].isError);
}

void TestToolLoop::correlationIdsAreChecked() {
    Fixture fx;
    ScriptedModelProvider reused("claude-mock", claudeCapabilities(),
                                 {toolUse({{"toolu_1", "get_key", parse("{}")}}), toolUse({{"toolu_1", "get_key", parse("{}")}}), endTurn("x")});
    auto r = runToolLoop(reused, baseRequest(), fx.tools);
    QVERIFY(!r.ok);
    QCOMPARE(r.failure.code, std::string("tool.bad_id"));
    QCOMPARE(int(fx.calls.size()), 1);  // first turn ran; the reused id is refused before running anything
    // Distinct loops get distinct generated correlation ids.
    ScriptedModelProvider a("claude-mock", claudeCapabilities(), {endTurn("a")});
    ScriptedModelProvider b("claude-mock", claudeCapabilities(), {endTurn("b")});
    const auto ra = runToolLoop(a, baseRequest(), fx.tools);
    const auto rb = runToolLoop(b, baseRequest(), fx.tools);
    QVERIFY(ra.correlationId.rfind("toolloop-", 0) == 0);
    QVERIFY(ra.correlationId != rb.correlationId);
}

void TestToolLoop::loopIsBounded() {
    Fixture fx;
    std::vector<StructuredResponse> script;
    for (int i = 0; i < 40; ++i) script.push_back(toolUse({{"toolu_" + std::to_string(i), "get_key", parse("{}")}}));
    ScriptedModelProvider p("claude-mock", claudeCapabilities(), script);
    ToolLoopOptions o;
    o.maxIterations = 3;
    const auto r = runToolLoop(p, baseRequest(), fx.tools, o);
    QVERIFY(!r.ok);
    QCOMPARE(r.failure.code, std::string("tool.loop_limit"));
    QCOMPARE(r.failure.kind, FailureKind::LimitExceeded);
    QCOMPARE(p.calls(), 3);
    // Too many calls in one turn are refused before running any of them.
    std::vector<ToolCall> many;
    for (int i = 0; i < 9; ++i) many.push_back({"toolu_m" + std::to_string(i), "get_key", parse("{}")});
    Fixture fx2;
    ScriptedModelProvider q("claude-mock", claudeCapabilities(), {toolUse(many)});
    const auto rq = runToolLoop(q, baseRequest(), fx2.tools);
    QCOMPARE(rq.failure.code, std::string("tool.too_many_calls"));
    QVERIFY(fx2.calls.empty());
}

void TestToolLoop::stopReasons() {
    struct Case { StructuredResponse r; const char* code; };
    StructuredResponse endWithCalls = endTurn("x");
    endWithCalls.toolCalls = {{"toolu_1", "get_key", parse("{}")}};
    StructuredResponse toolUseNoCalls = toolUse({});
    const std::vector<Case> cases = {
        {stopWith(StopReason::MaxTokens, "max_tokens"), "tool.truncated"},
        {stopWith(StopReason::ContextWindowExceeded, "model_context_window_exceeded"), "tool.truncated"},
        {stopWith(StopReason::Refusal, "refusal"), "tool.refusal"},
        {stopWith(StopReason::Unknown, "future_reason"), "tool.protocol"},
        {endWithCalls, "tool.protocol"},
        {toolUseNoCalls, "tool.protocol"},
    };
    for (const auto& c : cases) {
        Fixture fx;
        ScriptedModelProvider p("claude-mock", claudeCapabilities(), {c.r, endTurn("never")});
        const auto r = runToolLoop(p, baseRequest(), fx.tools);
        QVERIFY(!r.ok);
        QCOMPARE(r.failure.code, std::string(c.code));
        QCOMPARE(p.calls(), 1);
        QVERIFY(fx.calls.empty());
    }
    Fixture fx;
    ScriptedModelProvider s("claude-mock", claudeCapabilities(), {stopWith(StopReason::StopSequence, "stop_sequence")});
    QVERIFY(runToolLoop(s, baseRequest(), fx.tools).ok);
}

void TestToolLoop::pauseTurnResendsAssistantContent() {
    Fixture fx;
    StructuredResponse pause = stopWith(StopReason::PauseTurn, "pause_turn");
    ScriptedModelProvider p("claude-mock", claudeCapabilities(), {pause, endTurn("finished")});
    const auto r = runToolLoop(p, baseRequest(), fx.tools);
    QVERIFY(r.ok);
    QCOMPARE(p.calls(), 2);
    const auto& turns = p.lastRequest().turns;
    QCOMPARE(int(turns.size()), 2);
    QCOMPARE(turns.back().role, std::string("assistant"));  // no user message added after a pause
    QCOMPARE(turns.back().text, std::string("partial"));
}

void TestToolLoop::definitionsAreValidatedLocally() {
    Fixture fx;
    auto dup = fx.tools;
    dup.push_back(fx.tools[0]);
    ScriptedModelProvider p("claude-mock", claudeCapabilities(), {endTurn("x")});
    QCOMPARE(runToolLoop(p, baseRequest(), dup).failure.code, std::string("tool.definition"));
    auto badSchema = fx.tools;
    badSchema[1].definition.inputSchema = parse(R"({"type":"object","properties":{"bar":{"type":"integer","minimum":1}},"additionalProperties":false})");
    QCOMPARE(runToolLoop(p, baseRequest(), badSchema).failure.code, std::string("tool.schema_unsupported"));
    std::vector<ClientTool> lots;
    for (int i = 0; i < 21; ++i) {
        ClientTool t = fx.tools[0];
        t.definition.name = "tool_" + std::to_string(i);
        lots.push_back(t);
    }
    QCOMPARE(runToolLoop(p, baseRequest(), lots).failure.code, std::string("tool.schema_unsupported"));
    ClientTool noHandler = fx.tools[0];
    noHandler.handler = nullptr;
    QCOMPARE(runToolLoop(p, baseRequest(), {noHandler}).failure.code, std::string("tool.definition"));
    auto noTools = localCompatibleCapabilities(false);
    noTools.toolUse = false;
    ScriptedModelProvider q("local-mock", noTools, {endTurn("x")});
    QCOMPARE(runToolLoop(q, baseRequest(), fx.tools).failure.code, std::string("tool.unsupported"));
    QCOMPARE(p.calls(), 0);
    QCOMPARE(q.calls(), 0);
}

void TestToolLoop::providerFailurePropagates() {
    Fixture fx;
    StructuredResponse f;
    f.failure = makeFailure(FailureKind::ConsentRequired, "consent.required", "no consent");
    ScriptedModelProvider p("claude-mock", claudeCapabilities(), {toolUse({{"toolu_1", "get_key", parse("{}")}}), f});
    const auto r = runToolLoop(p, baseRequest(), fx.tools);
    QVERIFY(!r.ok);
    QCOMPARE(r.failure.kind, FailureKind::ConsentRequired);
    QCOMPARE(p.calls(), 2);
}

void TestToolLoop::requestValidationOfToolTurns() {
    const auto caps = claudeCapabilities();
    StructuredRequest r = baseRequest();
    r.turns.push_back({"assistant", "", {{"toolu_1", "get_key", parse("{}")}}, {}});
    QVERIFY(validateRequest(r, caps).has_value());  // tool_use without a following tool_result
    r.turns.push_back({"user", "", {}, {{"toolu_9", "x", false}}});
    QVERIFY(validateRequest(r, caps).has_value());  // result id does not match
    r.turns.back().toolResults[0].toolUseId = "toolu_1";
    QVERIFY(!validateRequest(r, caps).has_value());
    StructuredRequest bad = baseRequest();
    bad.turns[0].toolCalls = {{"toolu_1", "get_key", parse("{}")}};
    QVERIFY(validateRequest(bad, caps).has_value());  // user turns cannot carry tool calls
}

void TestToolLoop::resultsAreClipped() {
    ClientTool big;
    big.definition = {"big", "Returns a long text", parse(R"({"type":"object","properties":{},"additionalProperties":false})"), true};
    big.handler = [](const Json&) { return ToolOutcome{true, std::string(20000, 'a')}; };
    ScriptedModelProvider p("claude-mock", claudeCapabilities(), {toolUse({{"toolu_1", "big", parse("{}")}}), endTurn("ok")});
    QVERIFY(runToolLoop(p, baseRequest(), {big}).ok);
    QCOMPARE(p.lastRequest().turns[2].toolResults[0].content.size(), std::size_t(16000 + 3));  // default bound + "..."
    // A small custom bound never splits a multi-byte UTF-8 sequence.
    ClientTool utf;
    utf.definition = big.definition;
    utf.definition.name = "utf";
    utf.handler = [](const Json&) { return ToolOutcome{true, std::string("\xC3\xA9\xC3\xA9\xC3\xA9")}; };
    ScriptedModelProvider q("claude-mock", claudeCapabilities(), {toolUse({{"toolu_2", "utf", parse("{}")}}), endTurn("ok")});
    ToolLoopOptions o;
    o.maxResultChars = 3;
    QVERIFY(runToolLoop(q, baseRequest(), {utf}, o).ok);
    QCOMPARE(q.lastRequest().turns[2].toolResults[0].content, std::string("\xC3\xA9..."));
}

MG_QTEST_GUILESS_MAIN(test_tool_loop, TestToolLoop)
#include "test_tool_loop.moc"
