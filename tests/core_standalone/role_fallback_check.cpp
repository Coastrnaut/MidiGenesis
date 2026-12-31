// MG-1141 Qt-free check (core.role_fallback_outcomes): a role answer cut at the output limit (partial text, no text, a
// tool-loop turn, a local server's `length`) is a fallback with code `truncated`; a context-window stop is
// `context_exhausted`, not truncation; refusal, invalid answer, provider failure and budget map to one code each. Every
// provenance of a step is an outcome and every fallback outcome gets exactly one `fallback` log event (also the second
// provenance of a two-provenance step); a truncated role gets exactly one provider request (no resend). A clean answer
// carries no code and its provenance JSON keeps the earlier keys.
// Scripted mock providers only (protocol tests, not real models); no network.
#include "mg_test_main.h"
#include <cstdio>
#include <map>
#include <set>
#include <string>
#include <vector>

#include "midigenesis/ai/budget.h"
#include "midigenesis/ai/provider.h"
#include "midigenesis/mcp/role_tools.h"
#include "midigenesis/mgl/compiler.h"
#include "midigenesis/mgl/parser.h"
#include "midigenesis/orchestration/coordinator.h"
#include "midigenesis/orchestration/role.h"
#include "midigenesis/orchestration/role_tool_session.h"
#include "midigenesis/orchestration/specialist_stage.h"
#include "midigenesis/orchestration/state.h"
#include "midigenesis/orchestration/harmony_specialist.h"
#include "midigenesis/orchestration/theorist.h"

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

const char* kAnswer = R"j({"commentary":"mock commentary (scripted, not a real model)"})j";

// One scripted reply for askProvider.
class OneReply : public ai::ModelProvider {
public:
    explicit OneReply(ai::StructuredResponse r) : r_(std::move(r)) {}
    std::string name() const override { return "role-fallback-mock"; }
    bool isMock() const override { return true; }
    ai::ProviderCapabilities capabilities() const override { return ai::claudeCapabilities(); }
    ai::StructuredResponse send(const ai::StructuredRequest&) override {
        ++sends;
        ai::StructuredResponse r = r_;
        r.providerName = name();
        r.isMock = true;
        return r;
    }
    int sends = 0;

private:
    ai::StructuredResponse r_;
};

ai::StructuredResponse reply(bool ok, std::string text, ai::StopReason stop, std::string raw) {
    ai::StructuredResponse r;
    r.ok = ok;
    r.text = std::move(text);
    r.stopReason = stop;
    r.stopReasonRaw = std::move(raw);
    r.usage = {50, 20, 0, 0, true};
    return r;
}

struct Asked {
    ProviderAnswer ans;
    Provenance prov;
    int sends = 0;
};

Asked ask(ai::StructuredResponse r, int priorCalls = 0) {
    OneReply p(std::move(r));
    Asked a;
    a.prov.role = "music_theorist";
    a.prov.calls = priorCalls;
    ai::StructuredRequest req;
    req.system = "Answer with one JSON object.";
    req.turns.push_back({"user", "review the harmony", {}, {}});
    ProviderBudget b;
    a.ans = askProvider(p, req, b, a.prov);
    a.sends = p.sends;
    return a;
}

// Coordinator mock: single requests answer with commentary; with tools offered the first turn reads song_summary. The
// `cutRole`'s `cutNth` request (1-based) is cut per `mode`: "partial" (max_tokens with half an answer), "empty"
// (max_tokens, no text: the resilience layer's response.truncated), "length" (a local server's finish_reason).
class SessionMock : public ai::ModelProvider {
public:
    std::string name() const override { return "role-fallback-session-mock"; }
    bool isMock() const override { return true; }
    ai::ProviderCapabilities capabilities() const override { return ai::claudeCapabilities(); }
    ai::StructuredResponse send(const ai::StructuredRequest& req) override {
        const int n = ++byRole[req.role];
        ai::StructuredResponse r;
        r.ok = true;
        r.providerName = name();
        r.isMock = true;
        r.usage = {50, 20, 0, 0, true};
        if (!cutRole.empty() && req.role == cutRole && n == cutNth) {
            ++cutSends;
            r.stopReason = ai::StopReason::MaxTokens;
            r.stopReasonRaw = mode == "length" ? "length" : "max_tokens";
            if (mode == "empty") {
                r.ok = false;
                r.failure = ai::makeFailure(ai::FailureKind::MalformedResponse, "response.truncated", "empty answer at the output limit (mock)");
            } else {
                r.text = std::string(kAnswer).substr(0, 20);
            }
            return r;
        }
        if (!req.tools.empty() && req.turns.size() == 1) {
            r.toolCalls = {{"c" + std::to_string(++ids), "song_summary", Json::object()}};
            r.stopReason = ai::StopReason::ToolUse;
            r.stopReasonRaw = "tool_use";
        } else {
            r.text = kAnswer;
            r.stopReason = ai::StopReason::EndTurn;
            r.stopReasonRaw = "end_turn";
        }
        return r;
    }
    std::string cutRole, mode = "partial";
    int cutNth = 1, cutSends = 0, ids = 0;
    std::map<std::string, int> byRole;
};

mgl::Project project() {
    mgl::Project p;
    auto parsed = mgl::parseText(
        "MGL 1\nCOMPOSITION \"Fallback check\"\nPPQ 96\nTEMPO 110\nKEY A_MINOR\nMETER 4/4\n"
        "SECTION VERSE 8 BARS\nSECTION CHORUS 8 BARS\nHARMONY main { Am | F | C | G }\n"
        "TRACK LEAD { ENGINE contour_arch; ROLE LEAD }\nTRACK BASS { ENGINE bass_octave; ROLE BASS }\n"
        "TRACK DRUMS { ENGINE drums_rock; ROLE DRUMS }\nTRACK PAD { ENGINE pad_voice_led; ROLE PAD }\n");
    if (!parsed.document) return p;
    p.plan = *parsed.document;
    auto compiled = mgl::compile(p.plan);
    if (compiled.composition) p.score = *compiled.composition;
    return p;
}

struct Run {
    std::vector<RoleOutcome> outcomes;
    std::vector<RunLogEntry> fallbackEvents;
    int cutSends = 0;
    std::map<std::string, int> byRole;
};

Run session(const std::string& cutRole, const std::string& mode, int nth, bool tools) {
    static const auto registry = mcp::inAppRegistry();
    SessionMock mock;
    mock.cutRole = cutRole;
    mock.mode = mode;
    mock.cutNth = nth;
    auto st = CompositionState::create(project());
    SessionConfig cfg;
    cfg.roles = aiSongSessionRoles();
    cfg.provider = &mock;
    if (tools) {
        auto policy = std::make_shared<RoleToolPolicy>();
        policy->registryTool = mcp::registryToolResolver(registry);
        cfg.tools = policy;
    }
    cfg.budget.maxSteps = 16;
    cfg.budget.providerCallsPerSession = 32;
    cfg.budget.providerCallsPerRole = 4;  // the second provenance of a two-provenance step consults too
    Coordinator coord(*st.state, cfg);
    coord.run();
    Run r;
    r.outcomes = coord.roleOutcomes();
    for (const auto& e : coord.log().entries())
        if (e.event == "fallback") r.fallbackEvents.push_back(e);
    r.cutSends = mock.cutSends;
    r.byRole = mock.byRole;
    return r;
}

int fallbacks(const Run& r) {
    int n = 0;
    for (const auto& o : r.outcomes) n += o.fallback ? 1 : 0;
    return n;
}

int total(const Run& r) {
    int n = 0;
    for (const auto& [k, v] : r.byRole) n += v;
    return n;
}

// Cuts `role`'s `nth` request and checks the one truncated outcome, the counts, the events and that nothing was resent
// (the cut run sends no more requests than the clean run). `firstOfStep`: the outcome just before the cut one must be
// this role's in the same stage (the step's first provenance, still recorded).
void sessionCase(const std::string& label, const std::string& role, const std::string& mode, int nth, bool tools, const Run& base,
                 const std::string& firstOfStep = {}) {
    const Run r = session(role, mode, nth, tools);
    check(r.cutSends == 1, label + ": the cut request was sent once (" + std::to_string(r.cutSends) + ")");
    check(total(r) <= total(base), label + ": no resend (" + std::to_string(total(r)) + " requests vs " + std::to_string(total(base)) + " clean)");
    std::size_t at = r.outcomes.size();
    int cut = 0;
    for (std::size_t i = 0; i < r.outcomes.size(); ++i)
        if (r.outcomes[i].role == role && r.outcomes[i].truncatedResponses > 0) {
            at = i;
            ++cut;
        }
    check(cut == 1, label + ": exactly one truncated outcome for the role (" + std::to_string(cut) + ")");
    if (cut != 1) return;
    const auto& o = r.outcomes[at];
    check(o.fallback && o.fallbackReasonCode == kFallbackTruncated, label + ": fallback with code truncated (" + o.fallbackReasonCode + ")");
    check(o.truncatedResponses == 1 && o.source == "offline", label + ": one truncated answer, offline source");
    check(o.stopReasonRaw == (mode == "length" ? "length" : "max_tokens"), label + ": raw stop reason " + o.stopReasonRaw);
    check(o.toolLoop == tools, label + ": tool loop flag");
    if (!firstOfStep.empty())
        check(at > 0 && r.outcomes[at - 1].role == firstOfStep && r.outcomes[at - 1].stage == o.stage && !r.outcomes[at - 1].fallback,
              label + ": the step's first provenance is recorded too");
    check(fallbacks(r) == fallbacks(base) + 1, label + ": exactly one more fallback than the clean run");
    check(static_cast<int>(r.fallbackEvents.size()) == fallbacks(r), label + ": one fallback event per fallback outcome");
    int forRole = 0;
    for (const auto& e : r.fallbackEvents)
        if (e.role == role && e.message.rfind("truncated: ", 0) == 0) ++forRole;
    check(forRole == 1, label + ": one truncated fallback event names the role");
}
}  // namespace

MG_TEST_MAIN(role_fallback_check) {
    // ---- askProvider: one code per failure class (FR-001, FR-002) ----
    {
        auto a = ask(reply(true, std::string(kAnswer).substr(0, 20), ai::StopReason::MaxTokens, "max_tokens"));
        check(!a.ans.ok && a.prov.fallbackCode == kFallbackTruncated && a.prov.truncatedResponses == 1 && a.prov.stopReasonRaw == "max_tokens",
              "partial text cut: truncated");
        check(a.sends == 1, "partial text cut: one request, no resend");
        auto e = reply(false, "", ai::StopReason::MaxTokens, "max_tokens");
        e.failure = ai::makeFailure(ai::FailureKind::MalformedResponse, "response.truncated", "empty answer (mock)");
        a = ask(e);
        check(!a.ans.ok && a.prov.fallbackCode == kFallbackTruncated && a.prov.truncatedResponses == 1, "empty cut: truncated");
        a = ask(reply(true, std::string(kAnswer).substr(0, 20), ai::StopReason::MaxTokens, "length"));
        check(a.prov.fallbackCode == kFallbackTruncated && a.prov.stopReasonRaw == "length", "local length: truncated, raw kept");
        auto c = reply(false, "", ai::StopReason::ContextWindowExceeded, "model_context_window_exceeded");
        c.failure = ai::makeFailure(ai::FailureKind::LimitExceeded, "context.exhausted", "context window (mock)");
        a = ask(c);
        check(a.prov.fallbackCode == kFallbackContextExhausted && a.prov.truncatedResponses == 0, "context window: context_exhausted, not truncated");
        a = ask(reply(true, kAnswer, ai::StopReason::Refusal, "refusal"));
        check(a.prov.fallbackCode == kFallbackRefusal, "refusal: refusal");
        a = ask(reply(true, "not json", ai::StopReason::EndTurn, "end_turn"));
        check(a.prov.fallbackCode == kFallbackInvalidAnswer, "non-JSON: invalid_answer");
        auto m = reply(false, "", ai::StopReason::EndTurn, "end_turn");
        m.failure = ai::makeFailure(ai::FailureKind::MalformedResponse, "response.malformed_json", "not JSON (mock)");
        a = ask(m);
        check(a.prov.fallbackCode == kFallbackInvalidAnswer, "non-JSON refused by the reply check: invalid_answer");
        auto s = reply(false, "", ai::StopReason::None, "");
        s.failure = ai::makeFailure(ai::FailureKind::ServerError, "http.500", "server error (mock)", 500);
        a = ask(s);
        check(a.prov.fallbackCode == kFallbackProviderFailure && a.prov.stopReasonRaw.empty(), "server error: provider_failure");
        s.failure = ai::makeFailure(ai::FailureKind::LimitExceeded, ai::kRateLimitWaitCode, "the provider asked to wait (mock)");
        a = ask(s);
        check(a.prov.fallbackCode == kFallbackProviderFailure, "MG-4822: a pause that the provider asked for is not the person's spent budget");
        a = ask(reply(true, kAnswer, ai::StopReason::EndTurn, "end_turn"), 1);
        check(a.prov.fallbackCode == kFallbackBudget && a.sends == 0, "call budget spent: budget, nothing sent");
        a = ask(reply(true, kAnswer, ai::StopReason::EndTurn, "end_turn"));
        check(a.ans.ok && a.prov.fallbackCode.empty() && a.prov.truncatedResponses == 0, "clean answer: no code");
        const Json j = provenanceToJson(a.prov);
        check(!j.contains("truncated_responses") && !j.contains("fallback_code") && !j.contains("stop_reason_raw"),
              "clean provenance JSON keeps the earlier keys only");
        a = ask(reply(true, std::string(kAnswer).substr(0, 20), ai::StopReason::MaxTokens, "max_tokens"));
        a.prov.source = ProvenanceSource::Offline;
        a.prov.fallbackReason = a.ans.failure;
        const RoleOutcome o = roleOutcomeOf(a.prov, "review");
        check(o.fallback && o.fallbackReasonCode == kFallbackTruncated, "outcome of a truncated provenance");
        const Json oj = roleOutcomeToJson(o);
        check(oj["truncated"].asBool() && oj["fallback_reason_code"].asString() == "truncated" && oj["stage"].asString() == "review",
              "outcome JSON fields");
        Provenance offline;
        offline.role = "orchestrator";
        check(!roleOutcomeOf(offline, "proposal").fallback, "an offline role that never consulted a provider is not a fallback");
        Provenance rejected;
        rejected.role = "lead_composer";
        rejected.calls = 1;
        rejected.fallbackReason = "invalid suggestion: x";
        check(roleOutcomeOf(rejected, "plan").fallbackReasonCode == kFallbackInvalidAnswer, "a rejected accepted answer: invalid_answer");
    }

    // ---- Coordinator: every outcome, one event per fallback, no resend (US1, US2) ----
    {
        const Run base = session("", "partial", 1, false);
        check(static_cast<int>(base.fallbackEvents.size()) == fallbacks(base), "clean run: one event per fallback outcome");
        check(!base.outcomes.empty(), "clean run records outcomes");
        bool noCodeWithoutFallback = true;
        for (const auto& o : base.outcomes) noCodeWithoutFallback = noCodeWithoutFallback && (o.fallback || o.fallbackReasonCode.empty());
        check(noCodeWithoutFallback, "no code on outcomes that did not fall back");
        if (base.byRole.count(kMusicTheoristRole)) {
            sessionCase("single partial", kMusicTheoristRole, "partial", 1, false, base);
            sessionCase("single empty", kMusicTheoristRole, "empty", 1, false, base);
            sessionCase("single length", kMusicTheoristRole, "length", 1, false, base);
        } else {
            check(false, "the theorist consults the provider in the clean run");
        }
        // US2 scenario 2: the harmonic analyst's step has two provenances (the theorist's harmony review, then the
        // harmony specialist's plan review); only the second falls back.
        if (base.byRole.count(kHarmonySpecialistRole))
            sessionCase("second provenance", kHarmonySpecialistRole, "partial", 1, false, base, kMusicTheoristRole);
        else {
            std::string seen;
            for (const auto& [k, v] : base.byRole) seen += " " + k + "=" + std::to_string(v);
            check(false, "the harmony specialist consults the provider in the clean run (requests by role:" + seen + ")");
        }
        const Run tbase = session("", "partial", 1, true);
        if (tbase.byRole.count(kMusicTheoristRole)) sessionCase("tool loop", kMusicTheoristRole, "partial", 1, true, tbase);
        else check(false, "the theorist consults the provider in the clean tool run");
    }

    if (failures) {
        std::printf("role_fallback_check: %d failure(s)\n", failures);
        return 1;
    }
    std::printf("role_fallback_check: OK\n");
    return 0;
}
