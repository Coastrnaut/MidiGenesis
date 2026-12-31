// MG-1366 (backlog CAP-0080): a reply without a word is a failure of its own, is paid for and is not asked for again; a reply that
// the output limit cut off is used by nobody as a whole answer. Scripted replies only: no network, no spend, never a real model.
#include "mg_test_main.h"

#include <cstdio>
#include <deque>
#include <string>

#include "midigenesis/ai/attempt_class.h"
#include "midigenesis/ai/budget.h"
#include "midigenesis/ai/key_ring.h"
#include "midigenesis/ai/provider.h"
#include "midigenesis/ai/resilience.h"
#include "midigenesis/ai/structured.h"
#include "midigenesis/ai/toolloop.h"

using namespace mg;
using namespace mg::ai;

namespace {
int g_fail = 0;
#define EXPECT(cond)                                                    \
    do {                                                                \
        if (!(cond)) {                                                  \
            std::printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond); \
            ++g_fail;                                                   \
        }                                                               \
    } while (0)

StructuredResponse reply(StopReason stop, std::string text) {
    StructuredResponse r;
    r.ok = true;
    r.providerName = "scripted";
    r.isMock = true;
    r.stopReason = stop;
    r.stopReasonRaw = stopReasonName(stop);
    r.text = std::move(text);
    r.usage.reported = true;
    r.usage.inputTokens = 900;
    r.usage.outputTokens = 12;
    return r;
}

// As the two network adapters do it: every reply goes through normalizeResponse once.
class Scripted final : public ModelProvider {
public:
    explicit Scripted(std::deque<StructuredResponse> s) : script(std::move(s)) {}
    std::string name() const override { return "scripted"; }
    bool isMock() const override { return true; }
    ProviderCapabilities capabilities() const override { return claudeCapabilities(); }
    StructuredResponse send(const StructuredRequest& r) override {
        ++sent;
        if (script.empty()) return reply(StopReason::EndTurn, "{}");
        auto next = script.front();
        script.pop_front();
        return normalizeResponse(std::move(next), !r.tools.empty());
    }
    void cancel() override {}
    std::deque<StructuredResponse> script;
    int sent = 0;
};

StructuredRequest question() {
    StructuredRequest r;
    r.model = "scripted-model";
    r.maxTokens = 1024;
    r.turns.push_back({"user", "a small plan", {}, {}});
    return r;
}
Json objectSchema() { return Json::parse(R"({"type":"object","properties":{"a":{"type":"integer"}},"required":["a"],"additionalProperties":false})").value(); }

void emptyReplies() {
    for (const StopReason stop : {StopReason::EndTurn, StopReason::StopSequence, StopReason::None})
        for (const char* text : {"", "  \n\t"}) {
            const auto r = normalizeResponse(reply(stop, text));
            EXPECT(!r.ok && r.failure.code == kEmptyReplyCode && r.failure.kind == FailureKind::MalformedResponse);
            EXPECT(r.text.empty() && r.usage.reported && r.usage.inputTokens == 900 && r.usage.outputTokens == 12);
            EXPECT(!r.failure.retryable);  // nothing asks again by itself
            EXPECT(r.failure.message == "the model sent no answer");
        }
    // Not empty: a word, a tool call, a refusal; and a model that ends without a word after its tool calls.
    EXPECT(normalizeResponse(reply(StopReason::EndTurn, "x")).ok);
    auto call = reply(StopReason::ToolUse, "");
    call.toolCalls.push_back({"t1", "note", Json::object()});
    EXPECT(normalizeResponse(call).ok);
    EXPECT(normalizeResponse(reply(StopReason::Refusal, "")).failure.code != kEmptyReplyCode);
    EXPECT(normalizeResponse(reply(StopReason::EndTurn, ""), true).ok);

    // It costs: without a reported usage the worst case is booked, as for any answer.
    auto unknown = reply(StopReason::EndTurn, "");
    unknown.usage = {};
    unknown = normalizeResponse(unknown);
    EXPECT(keyRingCostWithoutUsage(unknown.failure) == KeyRingCost::ChargeWorst);
    EXPECT(!noAnswerFromModel(unknown.failure));

    // The person reads what to do, and that nothing was sent again.
    const std::string words = messageWithRemedy(unknown.failure);
    EXPECT(words.find("the model sent no answer. The request may cost something all the same") == 0);
    EXPECT(words.find("does not resend it by itself") != std::string::npos);

    // A structured question is not repeated for it. Before, a second paid request asked for a repair.
    Scripted p({reply(StopReason::EndTurn, ""), reply(StopReason::EndTurn, R"({"a":1})")});
    const auto s = requestStructured(p, question(), objectSchema(), {});
    EXPECT(!s.ok && s.failure.code == kEmptyReplyCode);
    EXPECT(p.sent == 1);
}

void cutOffReplies() {
    // Cut off before a word: a failure of its own.
    const auto none = normalizeResponse(reply(StopReason::MaxTokens, " "));
    EXPECT(!none.ok && none.failure.code == "response.truncated" && none.usage.reported);

    // Cut off after some text, although the text parses: no caller takes it for an answer, and it is not asked for again.
    const std::string whole = R"({"a":1})";
    Scripted p({reply(StopReason::MaxTokens, whole), reply(StopReason::EndTurn, whole)});
    const auto s = requestStructured(p, question(), objectSchema(), {});
    EXPECT(!s.ok && s.failure.code == "structured.truncated" && p.sent == 1);

    Scripted q({reply(StopReason::MaxTokens, whole), reply(StopReason::EndTurn, whole)});
    ClientTool tool;
    tool.definition.name = "note";
    tool.definition.description = "a test tool";
    tool.definition.inputSchema = Json::parse(R"({"type":"object","properties":{},"additionalProperties":false})").value();
    tool.handler = [](const Json&) { return ToolOutcome{}; };
    const auto loop = runToolLoop(q, question(), {tool}, {});
    EXPECT(!loop.ok && loop.failure.code == "tool.truncated" && q.sent == 1);

    const auto cls = [](StructuredResponse r) { return classifyAttemptResponse(normalizeResponse(std::move(r)), "scripted-model", 1).cls; };
    EXPECT(cls(reply(StopReason::MaxTokens, whole)) == AttemptClass::Truncated);
    EXPECT(cls(reply(StopReason::EndTurn, "")) == AttemptClass::Failed);
    EXPECT(cls(reply(StopReason::EndTurn, whole)) == AttemptClass::Answered);
}
}  // namespace

MG_TEST_MAIN_ARGS(empty_reply_check, int argc, char** argv) {
    const std::string which = argc > 1 ? argv[1] : "";
    if (which == "ac01") emptyReplies();
    else if (which == "ac03") cutOffReplies();
    else ++g_fail;
    std::printf("empty_reply_check %s: %s\n", which.c_str(), g_fail ? "FAILED" : "OK");
    return g_fail ? 1 : 0;
}
