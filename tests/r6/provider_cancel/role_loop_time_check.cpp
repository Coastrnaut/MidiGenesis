// MG-4649: a role's tool loop keeps its time budget. Before each turn the time since the loop's first request in this run is
// compared with the loop's budget (ProviderBudget::maxLoopMillis, 0 = maxMillis x turns); at or over it nothing is sent and the
// role ends with budget.time, keeping the proposals staged before. One late answer alone never stops a loop (MG-832). Replayed
// turns count no time. The answer times are simulated with the budget's injected clock (no real waiting). Scripted providers
// only: Qt-free, no network, 0 USD.
// Usage: role_loop_time_check <case>
#include "mg_test_main.h"

#include <atomic>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <limits>
#include <memory>
#include <string>
#include <vector>

#include "midigenesis/ai/budget.h"
#include "midigenesis/ai/toolloop.h"
#include "midigenesis/mcp/role_tools.h"
#include "midigenesis/mgl/compiler.h"
#include "midigenesis/mgl/parser.h"
#include "midigenesis/orchestration/role.h"
#include "midigenesis/orchestration/role_tool_session.h"
#include "midigenesis/orchestration/role_tools.h"
#include "midigenesis/orchestration/state.h"

using namespace mg;
using namespace mg::orch;

#define LT_CHECK(x)                                                                                    \
    do {                                                                                               \
        if (!(x)) {                                                                                    \
            std::printf("role_loop_time_check: FAIL %s (line %d) [%s]\n", #x, __LINE__, g_case.c_str()); \
            return 1;                                                                                  \
        }                                                                                              \
    } while (0)

namespace {
std::string g_case;

// Each send takes `steps[i]` ms of the fake clock (the last value repeats); counts the requests that reach it.
class ClockProvider : public ai::ModelProvider {
public:
    ClockProvider(ai::ModelProvider& inner, std::atomic<std::int64_t>& now, std::vector<std::int64_t> steps)
        : inner_(inner), now_(now), steps_(std::move(steps)) {}
    std::string name() const override { return inner_.name(); }
    bool isMock() const override { return inner_.isMock(); }
    ai::ProviderCapabilities capabilities() const override { return inner_.capabilities(); }
    ai::StructuredResponse send(const ai::StructuredRequest& r) override {
        const std::int64_t step = steps_.empty() ? 0 : steps_[std::min(sent_, steps_.size() - 1)];
        ++sent_;
        now_ += step;
        return inner_.send(r);
    }
    void cancel() override { inner_.cancel(); }
    void resetCancel() override { inner_.resetCancel(); }
    int sent() const { return static_cast<int>(sent_); }

private:
    ai::ModelProvider& inner_;
    std::atomic<std::int64_t>& now_;
    std::vector<std::int64_t> steps_;
    std::size_t sent_ = 0;
};

ai::ProviderCapabilities caps() {
    auto c = ai::claudeCapabilities();
    c.kind = ai::ProviderKind::Mock;
    c.remote = false;
    c.requiresConsent = false;
    c.requiresCredential = false;
    c.toolUse = true;
    return c;
}
ai::StructuredResponse finalAnswer() {
    ai::StructuredResponse r;
    r.ok = true;
    r.text = R"({"commentary":"Symbolic findings summarized."})";
    r.model = "loop-model";
    r.stopReason = ai::StopReason::EndTurn;
    r.usage.reported = true;
    r.usage.inputTokens = 300;
    r.usage.outputTokens = 60;
    return r;
}
ai::StructuredResponse toolUse(const std::string& tool = "song_summary", Json input = Json::object()) {
    static int n = 0;
    ai::StructuredResponse r;
    r.ok = true;
    r.model = "loop-model";
    r.toolCalls = {{"c" + std::to_string(++n), tool, std::move(input)}};
    r.stopReason = ai::StopReason::ToolUse;
    r.stopReasonRaw = "tool_use";
    r.usage.reported = true;
    r.usage.inputTokens = 200;
    r.usage.outputTokens = 40;
    return r;
}
Json proposeInput() {
    Json j = Json::object();
    j["kind"] = Json("transaction");
    j["change"] = Json(R"({"ops":[{"op":"adjust_track","track":"MEL","program":12}]})");
    j["reason"] = Json("brighter lead");
    return j;
}
ai::StructuredRequest request() {
    ai::StructuredRequest r;
    r.model = "loop-model";
    r.system = "You are the harmony specialist. Answer with one JSON object.";
    r.turns = {{"user", "Improve the harmony.", {}, {}}};
    r.maxTokens = 400;
    return r;
}
const char* kPlan = "MGL 1\nCOMPOSITION \"Loop time\"\nPPQ 96\nTEMPO 100\nKEY C_MAJOR\nMETER 4/4\n"
                    "SECTION A 2 BARS\nHARMONY { C | G }\nTHEME T { MOTIF C5 E5 G5 R; RHYTHM 1/4 1/4 1/4 1/4 }\n"
                    "TRACK MEL { ROLE lead; THEME T }\nTRACK BASS { ENGINE bass_octave; ROLE bass }\n";

constexpr std::int64_t kStart = 1000;

struct Loop {
    std::unique_ptr<CompositionState> state;
    std::shared_ptr<RoleToolPolicy> policy = std::make_shared<RoleToolPolicy>();
    mcp::ToolRegistry registry = mcp::inAppRegistry();  // the resolver refers to it
    std::shared_ptr<RoleToolSession> session;
    std::atomic<std::int64_t> now{kStart};
    ProviderBudget budget;
    Provenance prov;
    int providerSent = 0;
    ProviderAnswer answer;

    bool make() {
        mgl::Project p;
        p.plan = *mgl::parseText(kPlan).document;
        p.score = *mgl::compile(p.plan).composition;
        auto created = CompositionState::create(std::move(p));
        if (!created.ok()) return false;
        state = std::move(created.state);
        policy->maxTurnsPerRole = 6;
        policy->registryTool = mcp::registryToolResolver(registry);
        budget.maxCalls = 8;
        budget.maxOutputTokens = 1024;
        budget.nowMs = [this] { return now.load(); };
        prov.role = "harmony_specialist";
        return true;
    }
    void run(std::vector<ai::StructuredResponse> script, std::vector<std::int64_t> steps) {
        session = std::make_shared<RoleToolSession>("harmony_specialist", state->current(), policy);
        ai::ScriptedModelProvider mock("scripted-loop", caps(), std::move(script));
        ClockProvider clock(mock, now, std::move(steps));
        answer = askProvider(clock, request(), budget, prov, session.get());
        providerSent = clock.sent();
    }
    bool refusedForTime() const { return prov.failure && prov.failure->code == "budget.time"; }
};

std::vector<ai::StructuredResponse> tools(int n) {
    std::vector<ai::StructuredResponse> s;
    for (int i = 0; i < n; ++i) s.push_back(toolUse());
    s.push_back(finalAnswer());
    return s;
}

const char* kTimeWords = "the role's time for this run is used up (";
const char* kNothingSent = "); nothing more was sent";

// FR-002, FR-003: over the budget the next turn is not sent; the role ends with budget.time as a limit.
int overBudgetRefused() {
    Loop l;
    LT_CHECK(l.make());
    l.budget.maxLoopMillis = 150000;
    l.run(tools(5), {80000});  // turn 2 at 80 s, turn 3 at 160 s: over
    LT_CHECK(l.prov.toolLoop);
    LT_CHECK(!l.answer.ok);
    LT_CHECK(l.providerSent == 2);
    LT_CHECK(l.prov.calls == 2);
    LT_CHECK(l.refusedForTime());
    LT_CHECK(l.prov.failure->kind == ai::FailureKind::LimitExceeded && ai::failedBeforeSending(*l.prov.failure));
    LT_CHECK(l.prov.fallbackCode == kFallbackBudget);
    LT_CHECK(l.prov.limitText.find(kTimeWords) == 0);
    return 0;
}
// FR-002: at the budget exactly nothing is sent.
int atBudgetRefused() {
    Loop l;
    LT_CHECK(l.make());
    l.budget.maxLoopMillis = 150000;
    l.run(tools(5), {75000});  // turn 3 at exactly 150 s
    LT_CHECK(l.providerSent == 2);
    LT_CHECK(l.refusedForTime());
    return 0;
}
// FR-002: just under the budget the turn is sent (no new refusal).
int underBudgetSent() {
    Loop l;
    LT_CHECK(l.make());
    l.budget.maxLoopMillis = 150000;
    l.run(tools(2), {74999});  // turn 3 at 149.998 s
    LT_CHECK(l.answer.ok);
    LT_CHECK(l.providerSent == 3);
    LT_CHECK(!l.prov.failure);
    return 0;
}
// FR-004 (MG-832): one answer over one request's time is kept and marked late; the loop goes on.
int lateSingleAnswerKept() {
    Loop l;
    LT_CHECK(l.make());
    l.budget.maxMillis = 60000;  // the loop's budget is 60 s x 6 turns
    l.run(tools(1), {90000, 1000});
    LT_CHECK(l.answer.ok);
    LT_CHECK(l.providerSent == 2);
    LT_CHECK(l.prov.lateMillis == 90000);
    LT_CHECK(!l.prov.failure);
    return 0;
}
// FR-001: with no loop budget set it is maxMillis x the loop's turns (6 here: 6 min).
int defaultBudget() {
    Loop l;
    LT_CHECK(l.make());
    l.budget.maxMillis = 60000;
    l.run(tools(5), {130000});  // turns at 0, 130, 260 s; turn 4 at 390 s is over 360 s
    LT_CHECK(l.providerSent == 3);
    LT_CHECK(l.refusedForTime());
    LT_CHECK(l.prov.limitText.find("limit 6 min 0 s") != std::string::npos);
    return 0;
}
// research R3: no time set at all (maxMillis 0, loop budget 0) means no time check, not a refusal of every second turn.
int noTimeSet() {
    Loop l;
    LT_CHECK(l.make());
    l.budget.maxMillis = 0;
    l.run(tools(2), {1000000000});
    LT_CHECK(l.answer.ok);
    LT_CHECK(l.providerSent == 3);
    return 0;
}
// FR-003: the proposal staged in turn 1 is still there after the refusal of turn 3.
int stagedKept() {
    Loop l;
    LT_CHECK(l.make());
    l.budget.maxLoopMillis = 150000;
    l.run({toolUse("song_propose_change", proposeInput()), toolUse(), toolUse(), finalAnswer()}, {80000});
    LT_CHECK(l.refusedForTime());
    LT_CHECK(l.providerSent == 2);
    LT_CHECK(l.session->proposalCount() == 1);
    return 0;
}
// FR-007: the refusal's sentence names the time used, the limit and that nothing more was sent.
int words() {
    Loop l;
    LT_CHECK(l.make());
    l.budget.maxLoopMillis = 150000;
    l.run(tools(5), {80000});
    LT_CHECK(l.refusedForTime());
    const std::string want = std::string(kTimeWords) + "2 min 40 s since its first request, limit 2 min 30 s" + kNothingSent;
    if (l.prov.failure->message != want) std::printf("role_loop_time_check: message was: %s\n", l.prov.failure->message.c_str());
    LT_CHECK(l.prov.failure->message == want);
    LT_CHECK(l.prov.limitText == want);
    return 0;
}

// FR-005: turns replayed from the record count no time; the time starts with the first request this run sends. The runner
// stands in for a durable loop: an hour passes before it (the app was closed), it replays two turns and sends the rest.
int replayedNoTime() {
    Loop l;
    LT_CHECK(l.make());
    l.budget.maxLoopMillis = 150000;
    std::atomic<std::int64_t>* now = &l.now;
    l.policy->runner = [now](std::string_view, ai::ModelProvider& p, const ai::StructuredRequest& req, const std::vector<ai::ClientTool>& t,
                             const ai::ToolLoopOptions& o) {
        *now += 3600000;
        ai::ToolLoopResult r = ai::runToolLoop(p, req, t, o);
        r.replayedTurns += 2;
        return r;
    };
    l.run(tools(2), {10000});
    LT_CHECK(l.answer.ok);
    LT_CHECK(l.providerSent == 3);
    LT_CHECK(!l.prov.failure);
    LT_CHECK(l.prov.calls == 5);  // the replayed turns still count against the calls (MG-611)
    return 0;
}
// FR-005: a loop that only replays sends nothing and is never refused for time.
int replayOnlyNeverRefused() {
    Loop l;
    LT_CHECK(l.make());
    l.budget.maxLoopMillis = 1000;
    std::atomic<std::int64_t>* now = &l.now;
    l.policy->runner = [now](std::string_view, ai::ModelProvider&, const ai::StructuredRequest&, const std::vector<ai::ClientTool>&,
                             const ai::ToolLoopOptions&) {
        *now += 36000000;
        ai::ToolLoopResult r;
        r.ok = true;
        r.text = R"({"commentary":"From the record."})";
        r.stopReason = ai::StopReason::EndTurn;
        r.replayedTurns = 3;
        return r;
    };
    l.run(tools(0), {0});
    LT_CHECK(l.answer.ok);
    LT_CHECK(l.providerSent == 0);
    LT_CHECK(!l.prov.failure);
    return 0;
}
// FR-008: a clock that goes back further than 64 bits can count gives no time: the loop is not refused.
int clockBack() {
    Loop l;
    LT_CHECK(l.make());
    l.now = 5000000000000000000LL;
    l.budget.maxLoopMillis = 150000;
    // The clock reads 5e18 at the first request, -4e18 after turn 1 and -5e18 after turn 2 (then 1 s forward). Each step fits in
    // 64 bits. From the first request to the third it is -1e19, which doesn't fit (the least is about -9.2e18), so elapsedMs
    // must answer 0 before it subtracts. One jump of -9e18 would fit, and a plain subtraction would pass here unnoticed.
    l.run(tools(2), {-9000000000000000000LL, -1000000000000000000LL, 1000});
    LT_CHECK(l.answer.ok);
    LT_CHECK(l.providerSent == 3);
    LT_CHECK(!l.prov.failure);
    return 0;
}
// FR-008: maxMillis x turns does not overflow (saturates): the loop is not refused.
int saturating() {
    Loop l;
    LT_CHECK(l.make());
    l.budget.maxMillis = 4000000000000000000LL;
    l.run(tools(2), {1000});
    LT_CHECK(l.answer.ok);
    LT_CHECK(l.providerSent == 3);
    LT_CHECK(!l.prov.failure);
    return 0;
}

struct Case {
    const char* name;
    int (*fn)();
};
const Case kCases[] = {{"over_budget_refused", overBudgetRefused}, {"at_budget_refused", atBudgetRefused},
                       {"under_budget_sent", underBudgetSent},     {"late_single_answer_kept", lateSingleAnswerKept},
                       {"default_budget", defaultBudget},         {"no_time_set", noTimeSet},
                       {"staged_kept", stagedKept},               {"words", words},
                       {"replayed_no_time", replayedNoTime},      {"replay_only_never_refused", replayOnlyNeverRefused},
                       {"clock_back", clockBack},                 {"saturating", saturating}};
}  // namespace

MG_TEST_MAIN_ARGS(role_loop_time_check, int argc, char** argv) {
    if (argc < 2) {
        std::printf("usage: role_loop_time_check <case>\n");
        return 2;
    }
    g_case = argv[1];
    for (const auto& c : kCases)
        if (g_case == c.name) {
            const int rc = c.fn();
            if (rc == 0) std::printf("role_loop_time_check: OK (%s)\n", c.name);
            return rc;
        }
    std::printf("role_loop_time_check: unknown case %s\n", argv[1]);
    return 2;
}
