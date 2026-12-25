// MG-1374 Qt-free check (backlog.cap_0088.ac01_partial_tool_call_never_applied, backlog.cap_0088.ac02_configured_role_limit_sent).
// ac01: a role's tool-loop reply cut at max_tokens that carries a tool call (parsing or not) runs no tool, stages no
//       proposal, keeps the raw stop reason, counts one cut-off answer and leaves exactly one dispatched ledger attempt.
// ac02: a role with a person-configured output limit sends that limit on every request (commentary, theorist review,
//       melody hooks, tool-loop turns) and the ledger reserves it; the provider's declared maximum lowers it with source
//       provider_max; an unconfigured role sends the step default; the provenance names each sent limit.
// Scripted in-process mock providers only (protocol tests, not real models); no socket, client or credential.
#include "mg_test_main.h"
#include <cstdio>
#include <memory>
#include <string>
#include <vector>

#include "midigenesis/ai/provider.h"
#include "midigenesis/mcp/role_tools.h"
#include "midigenesis/mgl/compiler.h"
#include "midigenesis/mgl/parser.h"
#include "midigenesis/orchestration/role.h"
#include "midigenesis/orchestration/role_configuration.h"
#include "midigenesis/orchestration/role_tool_session.h"
#include "midigenesis/orchestration/specialist_stage.h"
#include "midigenesis/orchestration/state.h"
#include "midigenesis/orchestration/theorist.h"
#include "midigenesis/workspace/provider_budget.h"
#include "midigenesis/workspace/service.h"

using namespace mg;
using namespace mg::orch;

namespace {
int failures = 0;
void check(bool ok, const std::string& what) {
    if (!ok) {
        std::printf("FAIL %s\n", what.c_str());
        ++failures;
    }
}

constexpr const char* kLabel = "studio 2026-12-24 00:00:00Z";
const char* kAnswer = R"j({"commentary":"mock commentary (scripted, not a real model)"})j";

mgl::Project project() {
    mgl::Project p;
    auto parsed = mgl::parseText(
        "MGL 1\nCOMPOSITION \"Role limits check\"\nPPQ 96\nTEMPO 110\nKEY A_MINOR\nMETER 4/4\n"
        "SECTION VERSE 8 BARS\nSECTION CHORUS 8 BARS\nHARMONY main { Am | F | C | G }\n"
        "TRACK LEAD { ENGINE contour_arch; ROLE LEAD }\nTRACK BASS { ENGINE bass_octave; ROLE BASS }\n"
        "TRACK DRUMS { ENGINE drums_rock; ROLE DRUMS }\nTRACK PAD { ENGINE pad_voice_led; ROLE PAD }\n");
    if (!parsed.document) return p;
    p.plan = *parsed.document;
    auto compiled = mgl::compile(p.plan);
    if (compiled.composition) p.score = *compiled.composition;
    return p;
}

[[maybe_unused]] Json parse(const std::string& s) { return Json::parse(s).value(); }

// Records every request. With `cutTool` set, every reply stops at max_tokens carrying that tool call; with tools offered
// and no cut, the first turn reads song_summary; otherwise it answers with commentary.
class Recorder : public ai::ModelProvider {
public:
    explicit Recorder(int declaredMax = 0) : declaredMax_(declaredMax) {}
    std::string name() const override { return "role-limits-mock"; }
    bool isMock() const override { return true; }
    ai::ProviderCapabilities capabilities() const override {
        auto c = ai::claudeCapabilities();
        if (declaredMax_ > 0) c.maxOutputTokens = declaredMax_;
        return c;
    }
    ai::StructuredResponse send(const ai::StructuredRequest& req) override {
        seen.push_back(req);
        ai::StructuredResponse r;
        r.ok = true;
        r.providerName = name();
        r.isMock = true;
        r.usage = {50, 20, 0, 0, true};
        if (cutTool) {
            r.toolCalls = {*cutTool};
            r.stopReason = ai::StopReason::MaxTokens;
            r.stopReasonRaw = "max_tokens";
            return r;
        }
        if (!req.tools.empty() && req.turns.size() == 1) {
            r.toolCalls = {{"c" + std::to_string(seen.size()), "song_summary", Json::object()}};
            r.stopReason = ai::StopReason::ToolUse;
            r.stopReasonRaw = "tool_use";
            return r;
        }
        r.text = kAnswer;
        r.stopReason = ai::StopReason::EndTurn;
        r.stopReasonRaw = "end_turn";
        return r;
    }
    std::optional<ai::ToolCall> cutTool;
    std::vector<ai::StructuredRequest> seen;

private:
    int declaredMax_;
};

ai::StructuredRequest request(int maxTokens) {
    ai::StructuredRequest r;
    r.system = "You are the harmony specialist. Answer with one JSON object.";
    r.turns = {{"user", "Improve the harmony.", {}, {}}};
    r.maxTokens = maxTokens;
    return r;
}

std::shared_ptr<RoleToolPolicy> toolPolicy() {
    static const auto registry = mcp::inAppRegistry();
    auto policy = std::make_shared<RoleToolPolicy>();
    policy->registryTool = mcp::registryToolResolver(registry);
    return policy;
}

struct Ledger {
    std::shared_ptr<ws::MemoryWorkspaceStore> mem = std::make_shared<ws::MemoryWorkspaceStore>();
    std::unique_ptr<ws::OpenOnUseBudgetPort> port;
    Ledger() {
        check(ws::WorkspaceService::create(*mem, "role limits").ok(), "song created");
        auto m = mem;
        port = std::make_unique<ws::OpenOnUseBudgetPort>(
            [m]() -> Result<std::shared_ptr<ws::WorkspaceStore>> { return std::shared_ptr<ws::WorkspaceStore>(m); }, kLabel);
    }
    std::vector<ws::ProviderAttemptRecord> attempts() {
        auto a = ws::ProviderBudgetLedger(*mem).attempts(kLabel);
        return a.ok() ? a.value() : std::vector<ws::ProviderAttemptRecord>{};
    }
};

// ---- ac01: a cut-off tool call never changes the song ----
void ac01() {
    const std::string patch = R"({"ops":[{"op":"adjust_track","track":"BASS","program":40}]})";
    Json full = Json::object();
    full["kind"] = Json("transaction");
    full["change"] = Json(patch);
    full["reason"] = Json("warmer bass program");
    // (a) a partial input that does not parse (the raw text is kept as a string); (b) one that parses.
    const ai::ToolCall cuts[] = {{"c1", "song_propose_change", Json(std::string("{\"kind\":\"transaction\",\"chan"))},
                                 {"c1", "song_propose_change", full}};
    const char* names[] = {"non-parsing partial call", "parsing partial call"};
    for (int i = 0; i < 2; ++i) {
        const std::string n = names[i];
        auto created = CompositionState::create(project());
        auto& state = *created.state;
        const auto snap = state.current();
        auto session = std::make_shared<RoleToolSession>("harmony_specialist", snap, toolPolicy());
        Ledger ledger;
        Recorder mock;
        mock.cutTool = cuts[i];
        ws::PersistentBudgetProvider recorded(mock, *ledger.port, ws::BudgetBinding{kLabel, "composer_session", "mock", "mock-model"});
        ProviderBudget b;
        b.maxCalls = 4;
        b.maxOutputTokens = 400;
        Provenance prov;
        prov.role = "harmony_specialist";
        const ProviderAnswer ans = askProvider(recorded, request(400), b, prov, session.get());
        check(!ans.ok, n + ": the role fails");
        check(prov.stopReasonRaw == "max_tokens", n + ": raw stop reason kept (" + prov.stopReasonRaw + ")");
        check(prov.truncatedResponses == 1, n + ": one cut-off answer (" + std::to_string(prov.truncatedResponses) + ")");
        check(prov.fallbackCode == kFallbackTruncated, n + ": fallback code truncated (" + prov.fallbackCode + ")");
        check(ans.failure.find("tool.arguments_truncated") != std::string::npos, n + ": tool.arguments_truncated named (" + ans.failure + ")");
        check(prov.toolCalls == 0 && session->toolCalls() == 0, n + ": no tool ran");
        check(session->takeProposals().empty(), n + ": no proposal staged");
        check(state.current() == snap && state.pending().empty(), n + ": the song is unchanged");
        check(mock.seen.size() == 1, n + ": one request, nothing resent (" + std::to_string(mock.seen.size()) + ")");
        int dispatched = 0;
        const auto atts = ledger.attempts();
        for (const auto& a : atts) dispatched += a.dispatched ? 1 : 0;
        check(atts.size() == 1 && dispatched == 1, n + ": exactly one dispatched ledger attempt (" + std::to_string(atts.size()) + ")");
    }
}

// ---- ac02: the configured per-role limit is the one sent ----
ProviderBudget configured(int limit) {
    RoleConfiguration c;
    c.budget.maxRequests = 4;
    c.budget.maxOutputTokens = limit;
    return roleProviderBudget(c);
}

bool allSent(const std::vector<ai::StructuredRequest>& seen, int limit) {
    if (seen.empty()) return false;
    for (const auto& r : seen)
        if (r.maxTokens != limit) return false;
    return true;
}

bool allLimits(const Provenance& p, int limit, const char* source) {
    if (p.outputLimits.empty()) return false;
    for (const auto& l : p.outputLimits)
        if (l.tokens != limit || l.source != source) return false;
    return true;
}

void ac02() {
    auto created = CompositionState::create(project());
    const auto snap = created.state->current();
    check(configured(1024).outputLimitConfigured && !ProviderBudget{}.outputLimitConfigured, "roleProviderBudget marks a configured limit");
    // Commentary step (bass specialist, default 400) at 1024, recorded through the ledger.
    {
        Ledger ledger;
        Recorder mock;
        ws::PersistentBudgetProvider recorded(mock, *ledger.port, ws::BudgetBinding{kLabel, "composer_session", "mock", "mock-model"});
        RoleContext ctx;
        ctx.snapshot = snap;
        ctx.provider = &recorded;
        ctx.budget = configured(1024);
        const auto out = runSpecialist("bass_specialist", *snap, ctx, 7);
        check(allSent(mock.seen, 1024), "commentary step: every request sends the configured 1024");
        check(allLimits(out.provenance, 1024, "configured"), "commentary step: provenance names 1024 configured");
        bool reserved = !ledger.attempts().empty();
        for (const auto& a : ledger.attempts()) reserved = reserved && a.reservedOutputTokens == 1024;
        check(reserved, "commentary step: every ledger attempt reserves 1024");
        const Json j = provenanceToJson(out.provenance);
        check(j["output_limits"].isArray() && j["output_limits"].asArray().size() == out.provenance.outputLimits.size() &&
                  j["output_limits"].asArray()[0]["source"].asString() == "configured",
              "commentary step: output_limits in the record: " + j.dump());
    }
    // Theorist review (default 400) at 4096.
    {
        Recorder mock;
        RoleContext ctx;
        ctx.snapshot = snap;
        ctx.provider = &mock;
        ctx.budget = configured(4096);
        const auto rv = reviewHarmony(*snap, TheoryOptions{}, ctx);
        check(allSent(mock.seen, 4096), "theorist step: every request sends the configured 4096");
        check(allLimits(rv.provenance, 4096, "configured"), "theorist step: provenance names 4096 configured");
    }
    // Melody hooks (default 600) at 8192.
    {
        Recorder mock;
        RoleContext ctx;
        ctx.snapshot = snap;
        ctx.provider = &mock;
        ctx.budget = configured(8192);
        const auto out = runSpecialist("melody_specialist", *snap, ctx, 7);
        check(allSent(mock.seen, 8192), "melody step: every request sends the configured 8192 (" + std::to_string(mock.seen.size()) + " requests)");
    }
    // Tool-loop turns at 4096: every turn sends the configured limit while the loop budget allows it.
    {
        auto session = std::make_shared<RoleToolSession>("harmony_specialist", snap, toolPolicy());
        Recorder mock;
        ProviderBudget b = configured(4096);
        b.maxLoopOutputTokens = 65536;
        Provenance prov;
        prov.role = "harmony_specialist";
        (void)askProvider(mock, request(stepOutputLimit(b, 400)), b, prov, session.get());
        check(mock.seen.size() >= 2 && allSent(mock.seen, 4096), "tool loop: every turn sends the configured 4096");
        check(prov.outputLimits.size() == mock.seen.size() && allLimits(prov, 4096, "configured"), "tool loop: one configured limit per turn");
    }
    // The provider's declared maximum lowers it.
    {
        Recorder mock(2048);
        RoleContext ctx;
        ctx.snapshot = snap;
        ctx.provider = &mock;
        ctx.budget = configured(4096);
        const auto out = runSpecialist("bass_specialist", *snap, ctx, 7);
        check(allSent(mock.seen, 2048) && allLimits(out.provenance, 2048, "provider_max"), "declared maximum 2048: sent 2048, source provider_max");
    }
    // Unconfigured: the step default.
    {
        Recorder mock;
        RoleContext ctx;
        ctx.snapshot = snap;
        ctx.provider = &mock;
        ctx.budget.maxCalls = 4;
        ctx.budget.maxOutputTokens = 1024;
        const auto out = runSpecialist("bass_specialist", *snap, ctx, 7);
        check(allSent(mock.seen, 400) && allLimits(out.provenance, 400, "step_default"), "unconfigured: the step default 400, source step_default");
    }
    // A provenance with no sent request serialises without the key (old route).
    {
        Provenance p;
        p.role = "orchestrator";
        check(!provenanceToJson(p).contains("output_limits"), "no sent request: no output_limits key");
    }
}
}  // namespace

MG_TEST_MAIN_ARGS(role_limits_check, int argc, char** argv) {
    std::string which = argc > 1 ? argv[argc - 1] : "all";
    if (which == "ac01" || which == "all") ac01();
    if (which == "ac02" || which == "all") ac02();
    if (failures) {
        std::printf("role_limits_check: %d failure(s)\n", failures);
        return 1;
    }
    std::printf("role_limits_check: OK\n");
    return 0;
}
