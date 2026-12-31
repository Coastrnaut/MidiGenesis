// MG-1300 Qt-free check (backlog.cap_0014.ac02 / ac03): wrong values are refused before any request, and connection,
// plan check and test-generation consent are kept apart. Every provider here is a scripted MOCK (model list and plan
// reply): no network, no real key (every key-shaped text contains "fake"), never a real model or connection.
#include "mg_test_main.h"
#include <cstdio>
#include <deque>
#include <string>
#include <vector>

#include "midigenesis/ai/claude_connect.h"
#include "midigenesis/ai/provider_readiness.h"
#include "midigenesis/orchestration/llm_song_plan.h"
#include "midigenesis/orchestration/plan_editing.h"

namespace {
int failures = 0;
void check(bool ok, const std::string& what) {
    if (!ok) {
        std::printf("FAIL %s\n", what.c_str());
        ++failures;
    }
}

using namespace mg;
using namespace mg::ai;

std::string model(const std::string& id, const std::string& created, const std::string& line, const std::string& lifecycle = "active") {
    return "{\"type\":\"model\",\"id\":\"" + id + "\",\"display_name\":\"" + id + "\",\"created_at\":\"" + created + "\",\"lifecycle\":\"" +
           lifecycle + "\",\"max_input_tokens\":200000,\"max_tokens\":64000,\"line\":\"" + line + "\"}";
}
std::string page(const std::vector<std::string>& models) {
    std::string s = "{\"data\":[";
    for (std::size_t i = 0; i < models.size(); ++i) s += (i ? "," : "") + models[i];
    return s + "],\"has_more\":false,\"last_id\":null}";
}

// Counting scripted MOCK of the model list (the model lookup).
struct CountingModels : ClaudeModelsPort {
    std::deque<std::string> bodies;
    mutable int calls = 0;
    ModelsPageResponse fetchPage(const std::string&, const std::string&, const std::atomic<bool>&) override {
        ++calls;
        if (bodies.empty()) return {makeFailure(FailureKind::Network, "mock.empty", "no scripted reply"), {}};
        auto b = bodies.front();
        bodies.pop_front();
        return {ProviderFailure{}, b};
    }
    bool isMock() const override { return true; }
};
struct NullCommit : ClaudeConnectCommitPort {
    Status storeKey(const std::string&) override { return okStatus(); }
    Status recordConsent(const ListedClaudeModel&) override { return okStatus(); }
    Status applyProfile(const ListedClaudeModel&) override { return okStatus(); }
    mg::Status rollback() override { return mg::okStatus(); }
};

// PLANT: a connector that checks the value only after it has contacted the endpoint (one model-list request).
ConnectError plantCheckAfterContact(CountingModels& models, const std::string& value) {
    std::atomic<bool> cancel{false};
    (void)models.fetchPage(value, {}, cancel);
    ConnectError e;
    if (auto shaped = validateKeyShape(value); !shaped.ok()) {
        e = makeConnectError(ConnectErrorKind::KeyFormat);
        e.reason = keyShapeIssueName(keyShapeIssue(value));
    }
    return e;
}

void ac02() {
    const std::vector<std::pair<std::string, std::string>> wrong = {
        {"sk-proj-fakeFAKEfake0000000000000000000000", "wrong_provider"},
        {"sk-svcacct-fake00000000000000000000000000", "wrong_provider"},
        {"sk-or-v1-fake000000000000000000000000000000", "wrong_provider"},
        {"AIzaFakeFakeFakeFakeFakeFakeFakeFake0000", "wrong_provider"},
        {"gsk_fake0000000000000000000000000000000", "wrong_provider"},
        {"xai-fake00000000000000000000000000000000", "wrong_provider"},
        {"hf_fakefakefakefakefakefakefakefake00", "wrong_provider"},
        {"pplx-fake000000000000000000000000000000", "wrong_provider"},
        {"https://console.anthropic.com/settings/keys", "url"},
        {"console.anthropic.com/settings/keys", "url"},
        {"  HTTPS://CONSOLE.ANTHROPIC.COM/settings/keys  ", "url"},
        {"www.anthropic.com/api", "url"},
        {"api.anthropic.com/v1/models", "url"},
        {"claude.ai/settings", "url"},
        {"https://platform.claude.com/settings/keys", "url"},  // MG-4060: today's console address
        {"platform.claude.com/settings/keys", "url"},
    };
    for (const auto& [value, reason] : wrong) {
        CountingModels models;
        models.bodies.push_back(page({model("claude-opus-fake", "2026-09-01T00:00:00Z", "opus")}));
        NullCommit commit;
        ClaudeConnector conn(models, commit);
        std::atomic<bool> cancel{false};
        const auto v = conn.validate(value, true, cancel);
        check(!v.ok && v.error.kind == ConnectErrorKind::KeyFormat && v.error.code == "connect.key_format", "key_format: " + reason);
        check(v.error.reason == reason, "typed reason " + reason + " got " + v.error.reason);
        check(v.requests == 0 && models.calls == 0, "zero calls including model lookup: " + reason);
        check(v.error.message.find("fake") == std::string::npos && v.error.message.find("anthropic.com/") == std::string::npos &&
                  v.error.message.find("claude.com") == std::string::npos,
              "message never repeats the value: " + reason);
        check(keyShapeIssueName(keyShapeIssue(value)) == reason, "keyShapeIssue " + reason);
        // The full connect (what the dialog's Connect runs) also sends nothing.
        const auto r = conn.connect(value, true, cancel);
        check(!r.connected && models.calls == 0, "connect sends nothing: " + reason);
    }
    // No regression: a Claude-shaped synthetic key still lists.
    {
        CountingModels models;
        models.bodies.push_back(page({model("claude-opus-fake", "2026-09-01T00:00:00Z", "opus")}));
        NullCommit commit;
        ClaudeConnector conn(models, commit);
        std::atomic<bool> cancel{false};
        const auto v = conn.validate("sk-ant-api03-fake-key-guard-check-000000", true, cancel);
        check(v.ok && models.calls == 1 && v.error.reason.empty(), "claude-shaped key lists once");
        check(keyShapeIssue("sk-fake-legacy-shape-000000000000") == KeyShapeIssue::None, "plain sk- not refused");
    }
    // PLANT: checking after contacting the endpoint is caught by the call counter.
    {
        CountingModels models;
        const auto e = plantCheckAfterContact(models, "sk-proj-fakeFAKEfake0000000000000000000000");
        check(e.reason == "wrong_provider", "plant still types the error");
        check(models.calls == 1, "plant detected: the endpoint was contacted before the check");
    }
    std::printf("ac02: wrong-provider and url values refused with 0 calls; post-contact plant detected\n");
}

void ac03() {
    // Ambiguous listing: two Opus models with the same release date and lifecycle; the provider's order decides.
    CountingModels models;
    models.bodies.push_back(page({model("claude-opus-fake-a", "2026-09-01T00:00:00Z", "opus"),
                                  model("claude-opus-fake-b", "2026-09-01T00:00:00Z", "opus"),
                                  model("claude-opus-fake-c", "2026-09-01T00:00:00Z", "opus", "retired"),
                                  model("claude-sonnet-fake", "2026-09-01T00:00:00Z", "sonnet")}));
    NullCommit commit;
    ClaudeConnector conn(models, commit);
    std::atomic<bool> cancel{false};
    const auto v = conn.validate("sk-ant-api03-fake-key-guard-check-000000", true, cancel);
    check(v.ok, "listing succeeded");
    auto r = readinessFromListing(v);
    check(r.listed && r.model == "claude-opus-fake-a", "selected the first listed of the tie");
    check(r.ambiguous && r.tiedModels == std::vector<std::string>{"claude-opus-fake-b"}, "tie names b only (retired and other line excluded)");
    const auto conn1 = connectionStatusLine(r);
    check(conn1.find("connected, claude-opus-fake-a") != std::string::npos && conn1.find("ambiguous") != std::string::npos &&
              conn1.find("list order") != std::string::npos,
          "connection line names the tie: " + conn1);
    check(planStatusLine(r) == "Plan check: not checked", "plan starts not checked");
    check(conn1.find("Plan") == std::string::npos, "connection line never speaks for the plan");

    // A non-ambiguous listing is not ambiguous.
    {
        CountingModels one;
        one.bodies.push_back(page({model("claude-opus-fake-a", "2026-09-01T00:00:00Z", "opus"),
                                   model("claude-opus-fake-old", "2026-01-01T00:00:00Z", "opus")}));
        ClaudeConnector c2(one, commit);
        auto r2 = readinessFromListing(c2.validate("sk-ant-api03-fake-key-guard-check-000000", true, cancel));
        check(r2.listed && !r2.ambiguous, "single newest is not ambiguous");
    }

    // The model then returns an invalid plan (scripted reply), checked by the real plan checker.
    const auto plan = mg::orch::checkLlmPlanReply("Sure! Here is a lovely song idea without any plan text.", mg::orch::defaultPlanDraft());
    check(!plan.ok && !plan.reasons.empty(), "plan checker refuses the reply");
    recordPlanCheck(r, plan.ok, plan.reasons.empty() ? std::string() : plan.reasons.front().code);
    const auto planLine = planStatusLine(r);
    const auto conn2 = connectionStatusLine(r);
    check(planLine.rfind("Plan check: invalid (", 0) == 0 && planLine.find(plan.reasons.front().code) != std::string::npos,
          "plan line invalid with first code: " + planLine);
    check(conn2 == conn1, "connection line unchanged by the plan check");
    check(planLine != conn2, "the two statuses differ");
    check(planLine.find("lovely") == std::string::npos, "no reply text kept");

    // Separate consent before a test generation.
    auto gate = mayStartTestGeneration(r);
    check(!gate.ok() && gate.error().code == "connect.plan_invalid", "invalid plan refuses generation");
    r.generationConsent = true;
    gate = mayStartTestGeneration(r);
    check(!gate.ok() && gate.error().code == "connect.plan_invalid", "consent does not override an invalid plan");
    auto fresh = readinessFromListing(v);  // connect consent only, plan not checked
    gate = mayStartTestGeneration(fresh);
    check(!gate.ok() && gate.error().code == "connect.generation_consent", "connect consent is not generation consent");
    recordPlanCheck(fresh, true, "");
    gate = mayStartTestGeneration(fresh);
    check(!gate.ok() && gate.error().code == "connect.generation_consent", "valid plan still needs generation consent");
    fresh.generationConsent = true;
    check(mayStartTestGeneration(fresh).ok(), "listed + valid plan + generation consent allows");
    check(planStatusLine(fresh) == "Plan check: valid", "valid line");
    ProviderReadiness none;
    none.generationConsent = true;
    gate = mayStartTestGeneration(none);
    check(!gate.ok() && gate.error().code == "connect.not_listed", "no listing refuses");
    check(connectionStatusLine(none) == "Connection: not connected", "not connected line");
    std::printf("ac03: connection '%s' / plan '%s'\n", conn2.c_str(), planLine.c_str());
}
}  // namespace

MG_TEST_MAIN_ARGS(provider_key_guard_check, int argc, char** argv) {
    const std::string which = argc > 1 ? argv[1] : "all";
    if (which == "ac02" || which == "all") ac02();
    if (which == "ac03" || which == "all") ac03();
    if (failures) {
        std::printf("provider_key_guard_check: %d failure(s)\n", failures);
        return 1;
    }
    std::printf("provider_key_guard_check: OK\n");
    return 0;
}
