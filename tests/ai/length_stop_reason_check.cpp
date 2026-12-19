// MG-1293: a no-answer length stop keeps one typed reason, and its visible message states the reasoning share only when
// the provider reported it. The planted stop with no breakdown must not assert a cause. Mock replies only.
#include "mg_test_main.h"

#include <cstdio>
#include <string>

#include "midigenesis/ai/provider.h"
#include "midigenesis/ai/resilience.h"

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

bool has(const std::string& s, const char* part) { return s.find(part) != std::string::npos; }

// Words that would name hidden reasoning as the cause (spec Clarifications, FR-004).
bool assertsCause(const std::string& s) {
    return has(s, "reasoning used") || has(s, "spent on hidden reasoning") || has(s, "reasoning models use") ||
           has(s, "hidden reasoning");
}

StructuredResponse lengthStop(bool usageReported, bool breakdown, std::int64_t out, std::int64_t reasoning) {
    StructuredResponse r;
    r.ok = true;
    r.stopReason = StopReason::MaxTokens;
    r.stopReasonRaw = "length";
    r.text = "  \n";  // no answer
    r.usage.reported = usageReported;
    r.usage.outputTokens = out;
    r.usage.reasoningTokens = reasoning;
    r.usage.reasoningReported = breakdown;
    return r;
}

bool typedCutOff(const StructuredResponse& r) {
    return !r.ok && r.failure.kind == FailureKind::LimitExceeded && r.failure.code == "response.truncated" &&
           r.stopReason == StopReason::MaxTokens;
}

// The acceptance check a surface applies: same typed reason, and the message matches what is known.
bool meetsAcceptance(const StructuredResponse& r) {
    if (!typedCutOff(r)) return false;
    const auto& m = r.failure.message;
    if (!has(m, "output limit")) return false;
    if (r.usage.reported && r.usage.reasoningReported)
        return has(m, (std::to_string(r.usage.reasoningTokens) + " of the " + std::to_string(r.usage.outputTokens) +
                       " output tokens were reasoning tokens").c_str());
    return !assertsCause(m) && has(m, "did not report");
}
}  // namespace

MG_TEST_MAIN(length_stop_reason_check) {
    // 1. reported breakdown: the typed reason and the numbers
    const auto known = normalizeResponse(lengthStop(true, true, 8192, 8128));
    EXPECT(typedCutOff(known));
    EXPECT(has(known.failure.message, "8128 of the 8192 output tokens were reasoning tokens"));
    EXPECT(known.usage.outputTokens == 8192);  // usage kept for the budget
    EXPECT(meetsAcceptance(known));

    // 2. planted: the same stop with no breakdown -> same typed reason, no cause asserted
    const auto unknown = normalizeResponse(lengthStop(true, false, 8192, 0));
    EXPECT(typedCutOff(unknown));
    EXPECT(unknown.failure.code == known.failure.code && unknown.failure.kind == known.failure.kind);
    EXPECT(has(unknown.failure.message, "did not report how many were reasoning tokens"));
    EXPECT(has(unknown.failure.message, "8192 output tokens"));
    EXPECT(!assertsCause(unknown.failure.message));
    EXPECT(meetsAcceptance(unknown));

    // 3. a known zero is not "unknown"
    const auto zero = normalizeResponse(lengthStop(true, true, 512, 0));
    EXPECT(has(zero.failure.message, "0 of the 512 output tokens were reasoning tokens"));
    EXPECT(meetsAcceptance(zero));

    // 4. no usage at all
    const auto none = normalizeResponse(lengthStop(false, false, 0, 0));
    EXPECT(typedCutOff(none));
    EXPECT(has(none.failure.message, "did not report its token counts"));
    EXPECT(!assertsCause(none.failure.message));

    // 5. the advice is neutral for every case
    for (const auto* r : {&known, &unknown, &zero, &none}) {
        const auto a = adviseFailure(r->failure);
        EXPECT(has(a.remediation, "output limit"));
        EXPECT(!assertsCause(a.remediation));
        EXPECT(a.userAction);
    }
    // no prompt, reply or credential text in the message (counts only)
    EXPECT(!has(unknown.failure.message, "sk-") && !has(known.failure.message, "\n"));

    // 6. a cut-off reply that still has an answer stays a (truncated) success
    auto partial = lengthStop(true, true, 64, 10);
    partial.text = "partial answer";
    const auto p = normalizeResponse(partial);
    EXPECT(p.ok && p.stopReason == StopReason::MaxTokens && p.text == "partial answer");

    // 7. planted surface that asserts a cause without a breakdown fails the acceptance check
    auto planted = unknown;
    planted.failure.message = "the output limit was reached before any answer was produced; raise the output limit "
                              "(reasoning models use part of it for hidden reasoning)";
    EXPECT(!meetsAcceptance(planted));
    auto mismatch = known;  // a message that drops the reported numbers also fails
    mismatch.failure.message = unknown.failure.message;
    EXPECT(!meetsAcceptance(mismatch));

    if (g_fail) return 1;
    std::printf("length_stop_reason_check: OK\n");
    return 0;
}
