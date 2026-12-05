// MG-832 (R6-256): core.r6_role_late_answer_kept (RP-178 F5-03). A role answer that arrives complete after the role
// deadline is kept with its token count and cost, never discarded. The 90 s answer time is simulated with the role
// budget's injected clock (no real waiting). The default role deadline is no shorter than the provider timeouts
// (120 s Claude, 300 s LM Studio preset). A late ok tool-loop turn is kept too. Scripted providers only: Qt-free, no
// network, 0 USD.
#include "mg_test_main.h"

#include <atomic>
#include <cstdio>
#include <memory>
#include <string>

#include "midigenesis/ai/budget.h"
#include "midigenesis/mgl/compiler.h"
#include "midigenesis/mgl/parser.h"
#include "midigenesis/orchestration/role.h"
#include "midigenesis/orchestration/role_tool_session.h"
#include "midigenesis/orchestration/role_tools.h"
#include "midigenesis/orchestration/state.h"

using namespace mg;
using namespace mg::orch;

#define LA_CHECK(x) do { if (!(x)) { std::printf("r6_role_late_answer_kept_check: FAIL %s (line %d)\n", #x, __LINE__); return 1; } } while (0)

namespace {
constexpr std::int64_t kAnswerMs = 90000;

// Advances the fake clock by the answer time during every send (the answer "arrives" 90 s later).
class SlowClockProvider : public ai::ModelProvider {
public:
    SlowClockProvider(ai::ModelProvider& inner, std::atomic<std::int64_t>& now) : inner_(inner), now_(now) {}
    std::string name() const override { return inner_.name(); }
    bool isMock() const override { return inner_.isMock(); }
    ai::ProviderCapabilities capabilities() const override { return inner_.capabilities(); }
    ai::StructuredResponse send(const ai::StructuredRequest& r) override {
        now_ += kAnswerMs;
        return inner_.send(r);
    }
    void cancel() override { inner_.cancel(); }
    void resetCancel() override { inner_.resetCancel(); }

private:
    ai::ModelProvider& inner_;
    std::atomic<std::int64_t>& now_;
};

ai::ProviderCapabilities caps(bool tools) {
    auto c = ai::claudeCapabilities();
    c.kind = ai::ProviderKind::Mock;
    c.remote = false;
    c.requiresConsent = false;
    c.requiresCredential = false;
    c.toolUse = tools;
    return c;
}
ai::StructuredResponse okText(const std::string& text) {
    ai::StructuredResponse r;
    r.ok = true;
    r.text = text;
    r.model = "slow-model";
    r.stopReason = ai::StopReason::EndTurn;
    r.usage.reported = true;
    r.usage.inputTokens = 1200;
    r.usage.outputTokens = 300;
    return r;
}
ai::StructuredResponse toolUse() {
    ai::StructuredResponse r;
    r.ok = true;
    r.model = "slow-model";
    r.toolCalls = {{"c1", "song_summary", Json::object()}};
    r.stopReason = ai::StopReason::ToolUse;
    r.stopReasonRaw = "tool_use";
    r.usage.reported = true;
    r.usage.inputTokens = 200;
    r.usage.outputTokens = 40;
    return r;
}
ai::PriceTable prices() {
    ai::PriceTable t;
    ai::ModelPrice p;
    p.model = "slow-model";
    p.inputPerMTok = 3.0;
    p.outputPerMTok = 15.0;
    (void)t.set(p);
    return t;
}
ai::StructuredRequest request() {
    ai::StructuredRequest r;
    r.model = "slow-model";
    r.system = "You are the harmony specialist. Answer with one JSON object.";
    r.turns = {{"user", "Improve the harmony.", {}, {}}};
    r.maxTokens = 400;
    return r;
}
const char* kAnswer = R"({"commentary":"Symbolic findings summarized."})";
const char* kPlan = "MGL 1\nCOMPOSITION \"Late check\"\nPPQ 96\nTEMPO 100\nKEY C_MAJOR\nMETER 4/4\n"
                    "SECTION A 2 BARS\nHARMONY { C | G }\nTRACK BASS { ENGINE bass_octave; ROLE bass }\n";
}  // namespace

MG_TEST_MAIN(r6_role_late_answer_kept_check) {
    // US3 scenario 4: the default deadline is no shorter than either provider timeout.
    static_assert(kRoleDeadlineMs >= 120000, "role deadline shorter than the Claude adapter timeout");
    static_assert(kRoleDeadlineMs >= 300000, "role deadline shorter than the LM Studio preset (kLocalDefaultTimeoutMs)");
    LA_CHECK(ProviderBudget{}.maxMillis == kRoleDeadlineMs);

    // US3 scenarios 1-2: a 90 s answer at the default deadline is used with its tokens; the ledger has its cost.
    {
        std::atomic<std::int64_t> now{1000};
        ai::ScriptedModelProvider mock("scripted-slow", caps(false), {okText(kAnswer)});
        ai::BudgetedProvider budget(mock, {}, prices());
        SlowClockProvider slow(budget, now);
        ProviderBudget b;
        b.nowMs = [&] { return now.load(); };
        Provenance prov;
        prov.role = "music_theorist";
        const auto ans = askProvider(slow, request(), b, prov);
        LA_CHECK(ans.ok);
        LA_CHECK(prov.fallbackReason.empty());
        LA_CHECK(prov.source == ProvenanceSource::Mock);
        LA_CHECK(prov.usage.reported && prov.usage.inputTokens == 1200 && prov.usage.outputTokens == 300);
        LA_CHECK(prov.lateMillis == 0);  // on time under the 300 s deadline
        LA_CHECK(budget.ledger().attempts().size() == 1);
        const auto& a = budget.ledger().attempts().back();
        LA_CHECK(a.sent && a.usageReported && a.cost.known && a.cost.amount > 0);
    }
    // US3 scenario 3: with a 60 s deadline the 90 s ok answer is still kept, marked late with its arrival time.
    {
        std::atomic<std::int64_t> now{1000};
        ai::ScriptedModelProvider mock("scripted-slow", caps(false), {okText(kAnswer)});
        ai::BudgetedProvider budget(mock, {}, prices());
        SlowClockProvider slow(budget, now);
        ProviderBudget b;
        b.maxMillis = 60000;
        b.nowMs = [&] { return now.load(); };
        Provenance prov;
        prov.role = "music_theorist";
        const auto ans = askProvider(slow, request(), b, prov);
        LA_CHECK(ans.ok);
        LA_CHECK(prov.fallbackReason.empty());
        LA_CHECK(prov.lateMillis == kAnswerMs);
        LA_CHECK(prov.label().find("late answer kept") != std::string::npos);
        LA_CHECK(provenanceToJson(prov)["late_ms"].asInt() == kAnswerMs);
        LA_CHECK(prov.usage.outputTokens == 300);
        LA_CHECK(budget.ledger().attempts().back().cost.known);
        // an on-time provenance has no late_ms field (earlier records keep their bytes)
        Provenance onTime;
        LA_CHECK(!provenanceToJson(onTime).contains("late_ms"));
        // an error answer after the deadline is still a failure (only ok answers are kept late)
        ai::StructuredResponse bad;
        bad.failure = ai::makeFailure(ai::FailureKind::ServerError, "provider.server", "server error", 500);
        ai::ScriptedModelProvider failing("scripted-fail", caps(false), {bad});
        SlowClockProvider slowFail(failing, now);
        Provenance prov2;
        LA_CHECK(!askProvider(slowFail, request(), b, prov2).ok);
    }
    // US3 scenario 5: a tool-loop turn answered ok after the deadline is kept (not turned into a timeout).
    {
        mgl::Project p;
        p.plan = *mgl::parseText(kPlan).document;
        p.score = *mgl::compile(p.plan).composition;
        auto created = CompositionState::create(std::move(p));
        LA_CHECK(created.ok());
        auto policy = std::make_shared<RoleToolPolicy>();
        auto session = std::make_shared<RoleToolSession>("harmony_specialist", created.state->current(), policy);
        std::atomic<std::int64_t> now{1000};
        ai::ScriptedModelProvider mock("scripted-tools", caps(true), {toolUse(), okText(R"({"done":true})")});
        SlowClockProvider slow(mock, now);
        ProviderBudget b;
        b.maxCalls = 4;
        b.maxMillis = 60000;
        b.nowMs = [&] { return now.load(); };
        Provenance prov;
        prov.role = "harmony_specialist";
        const auto ans = askProvider(slow, request(), b, prov, session.get());
        LA_CHECK(prov.toolLoop);
        LA_CHECK(ans.ok);
        LA_CHECK(prov.calls == 2);
        LA_CHECK(prov.lateMillis == kAnswerMs);
        LA_CHECK(prov.usage.outputTokens == 340);
    }
    std::printf("r6_role_late_answer_kept_check: OK\n");
    return 0;
}
