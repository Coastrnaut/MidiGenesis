// MG-1128 plan stage output limit, bounded continuation and single stop code (Qt-free, memory store). Every provider
// here is an ai::ScriptedModelProvider (isMock true, labelled mock): nothing is sent over any network and no result
// describes a real model.
// A1 (planner part): every plan request (first, continuation, repair) carries the plan limit given to the planner.
// A2: a first reply cut at max_tokens with text gets exactly one continuation (recorded before its send, the cut-off
//     reply as the model's turn plus the one continue turn); the joined text is checked as any plan; 2 sends.
// A3 (planner part): a reserve refusal ends the attempt with budget.tokens before any continuation send; a second cut
//     ends with provider.max_tokens and no third send; a repair request never gets a continuation; a failed
//     (uncertain) continuation is never resent; the continuation is off unless the planner enables it.
// A4 (planner part): one failure code per stop: provider.max_tokens with and without text, provider.refusal,
//     provider.pause_turn, provider.context_window_exceeded, budget.tokens.
#include "mg_test_main.h"
#include <cstdio>
#include <memory>
#include <optional>
#include <string>
#include <vector>

#include "midigenesis/mgl/examples.h"
#include "midigenesis/orchestration/llm_song_plan.h"
#include "midigenesis/orchestration/song_layers.h"

using namespace mg;
using namespace mg::orch;

#define PC_CHECK(x) do { if (!(x)) { std::printf("plan_continuation_check: FAIL %s (line %d)\n", #x, __LINE__); return 1; } } while (0)

namespace {

struct StepClock {
    std::int64_t ms = 1700000000000;
    ws::UtcTime operator()() { ms += 1000; return ws::UtcTime{ms}; }
};

std::string validMgl() {
    for (const auto& e : mgl::modelExamples())
        if (e.id == "minimal_form") return e.text;
    return {};
}

ai::StructuredResponse reply(std::string text, ai::StopReason stop = ai::StopReason::EndTurn) {
    ai::StructuredResponse r;
    r.text = std::move(text);
    r.stopReason = stop;
    r.usage.inputTokens = 900;
    r.usage.outputTokens = 120;
    r.usage.reported = true;
    r.model = "scripted-model";
    return r;
}

ai::StructuredResponse failed(ai::FailureKind k, std::string code, ai::StopReason stop = ai::StopReason::None) {
    ai::StructuredResponse r;
    r.failure = ai::makeFailure(k, std::move(code), "scripted failure");
    r.stopReason = stop;
    return r;
}

// Records every request it is handed (the scripted provider keeps only the last one).
class Recorder final : public ai::ModelProvider {
public:
    explicit Recorder(std::vector<ai::StructuredResponse> script)
        : inner_("scripted-planner", ai::claudeCapabilities(), std::move(script)) {}
    std::string name() const override { return inner_.name(); }
    bool isMock() const override { return true; }
    ai::ProviderCapabilities capabilities() const override { return inner_.capabilities(); }
    ai::StructuredResponse send(const ai::StructuredRequest& req) override {
        requests.push_back(req);
        return inner_.send(req);
    }
    std::vector<ai::StructuredRequest> requests;

private:
    ai::ScriptedModelProvider inner_;
};

PlanDraft baseDraft() {
    PlanDraft d = defaultPlanDraft();
    d.name = "Evening song";
    d.brief.prompt = "A calm evening song with a warm bass line and soft keys.";
    return d;
}

std::size_t countEvents(ws::WorkspaceStore& store, const std::string& kind, const std::string& needle = {}) {
    auto rd = std::move(store.read()).take();
    std::size_t n = 0;
    for (const auto& e : rd->events(100000).value())
        if (e.kind == kind && (needle.empty() || e.payload.find(needle) != std::string::npos)) ++n;
    return n;
}

}  // namespace

MG_TEST_MAIN(plan_continuation_check) {
    const PlanDraft base = baseDraft();
    const std::string mglText = validMgl();
    PC_CHECK(mglText.size() > 40);
    const std::string head = mglText.substr(0, mglText.size() / 2);
    const std::string tail = mglText.substr(mglText.size() / 2);
    ws::MemoryWorkspaceStore store;
    ws::IdGenerator ids;
    auto song = ws::WorkspaceService::create(store, "plan-continuation", ids).take();
    int scenarios = 0;
    constexpr int kPlanLimit = 16000;
    int reserveCalls = 0;
    PlanContinuationOptions on;
    on.enabled = true;
    on.reserve = [&reserveCalls](const ai::StructuredRequest& r) -> std::optional<std::string> {
        ++reserveCalls;
        if (r.maxTokens != kPlanLimit) return std::string("wrong limit");
        return std::nullopt;
    };

    // ---- A2 + A1: cut with text, one continuation, joined plan proposed after exactly 2 sends ----
    {
        SongSessionPlanner planner(song, ids, StepClock{});
        planner.setContinuation(on);
        const std::size_t before = countEvents(store, kLlmPlanRequestEvent, "\"kind\":\"continuation\"");
        Recorder p({reply(head, ai::StopReason::MaxTokens), reply(tail)});
        auto out = planner.run(p, base, "brief-a2", "m", kPlanLimit);
        PC_CHECK(out.ok() && out.value().status == LlmPlanStatus::Proposed);
        PC_CHECK(p.requests.size() == 2 && reserveCalls == 1);
        for (const auto& r : p.requests) PC_CHECK(r.maxTokens == kPlanLimit);  // A1: the plan limit on every plan request
        const auto& c = p.requests[1];
        PC_CHECK(c.turns.size() == p.requests[0].turns.size() + 2);
        PC_CHECK(c.turns[c.turns.size() - 2].role == "assistant" && c.turns[c.turns.size() - 2].text == head);
        PC_CHECK(c.turns.back().role == "user" && c.turns.back().text == kPlanContinueText);
        PC_CHECK(c.system == p.requests[0].system && c.model == p.requests[0].model);  // same consented provider and model
        const auto& pv = out.value().provenance;
        PC_CHECK(pv.attempts == 2 && pv.continuationTurns == 1 && pv.repairTurns == 0 && pv.inputTokens == 1800);
        PC_CHECK(pv.toJson()["continuationTurns"].asInt() == 1);
        PC_CHECK(out.value().mgl.find(tail.substr(0, 8)) != std::string::npos);
        PC_CHECK(countEvents(store, kLlmPlanRequestEvent, "\"kind\":\"continuation\"") == before + 1);  // recorded before the send
        ++scenarios;
    }

    // ---- MG-3538: a cut plan of 24 layers is continued with the same layer rules and the same limit ----
    {
        PlanDraft large = base;
        large.brief.layers = 24;
        const int limit = planTokensForLayers(24);
        SongSessionPlanner planner(song, ids, StepClock{});
        PlanContinuationOptions more;
        more.enabled = true;
        planner.setContinuation(more);
        Recorder p({reply(head, ai::StopReason::MaxTokens), reply(tail)});
        auto out = planner.run(p, large, "brief-layers", "m", limit);
        PC_CHECK(out.ok() && out.value().status == LlmPlanStatus::Proposed && p.requests.size() == 2);
        for (const auto& r : p.requests) PC_CHECK(r.maxTokens == limit && r.system.find(songLayersPrompt(24)) != std::string::npos);

        // Cut twice: nothing more is sent, and the failure says why.
        Recorder twice({reply(head, ai::StopReason::MaxTokens), reply(tail, ai::StopReason::MaxTokens), reply(mglText)});
        auto cut = planner.run(twice, large, "brief-layers-2", "m", limit);
        PC_CHECK(cut.ok() && cut.value().failureCode == kPlanStopMaxTokens && twice.requests.size() == 2);
        ++scenarios;
    }

    // ---- A3: a reserve refusal sends nothing more and ends with budget.tokens ----
    {
        SongSessionPlanner planner(song, ids, StepClock{});
        PlanContinuationOptions refuse;
        refuse.enabled = true;
        refuse.reserve = [](const ai::StructuredRequest&) -> std::optional<std::string> { return std::string("the reserve cannot cover the worst case"); };
        planner.setContinuation(refuse);
        Recorder p({reply(head, ai::StopReason::MaxTokens), reply(tail)});
        auto out = planner.run(p, base, "brief-a3", "m", kPlanLimit);
        PC_CHECK(out.ok() && out.value().status == LlmPlanStatus::ProviderFailed);
        PC_CHECK(out.value().failureCode == kPlanStopReserve && p.requests.size() == 1);
        PC_CHECK(out.value().provenance.continuationTurns == 0 && !out.value().provenance.replyHash.empty());  // the cut reply stays recorded
        ++scenarios;
    }

    // ---- A3: a second cut ends with provider.max_tokens, no third send ----
    {
        SongSessionPlanner planner(song, ids, StepClock{});
        planner.setContinuation(on);
        Recorder p({reply(head, ai::StopReason::MaxTokens), reply(tail, ai::StopReason::MaxTokens), reply(mglText)});
        auto out = planner.run(p, base, "brief-a3b", "m", kPlanLimit);
        PC_CHECK(out.ok() && out.value().status == LlmPlanStatus::ProviderFailed && out.value().failureCode == kPlanStopMaxTokens);
        PC_CHECK(p.requests.size() == 2 && out.value().provenance.continuationTurns == 1);
        ++scenarios;
    }

    // ---- A3: an uncertain continuation (sent, no answer) is never resent ----
    {
        SongSessionPlanner planner(song, ids, StepClock{});
        planner.setContinuation(on);
        Recorder p({reply(head, ai::StopReason::MaxTokens), failed(ai::FailureKind::Timeout, "transport.timeout"), reply(tail)});
        auto out = planner.run(p, base, "brief-a3c", "m", kPlanLimit);
        PC_CHECK(out.ok() && out.value().status == LlmPlanStatus::ProviderFailed && out.value().failureCode == "transport.timeout");
        PC_CHECK(p.requests.size() == 2);
        ++scenarios;
    }

    // ---- A3: the joined plan fails the check -> the single repair; a cut repair gets no continuation ----
    {
        SongSessionPlanner planner(song, ids, StepClock{});
        planner.setContinuation(on);
        Recorder p({reply("no plan here, cut", ai::StopReason::MaxTokens), reply(" still none."), reply(head, ai::StopReason::MaxTokens), reply(tail)});
        auto out = planner.run(p, base, "brief-a3d", "m", kPlanLimit);
        PC_CHECK(out.ok() && out.value().status == LlmPlanStatus::ProviderFailed && out.value().failureCode == kPlanStopMaxTokens);
        PC_CHECK(p.requests.size() == 3);  // first, continuation, repair; the cut repair is not continued
        for (const auto& r : p.requests) PC_CHECK(r.maxTokens == kPlanLimit);
        PC_CHECK(out.value().provenance.repairTurns == 1 && out.value().provenance.continuationTurns == 1);
        ++scenarios;
    }

    // ---- off by default: a cut reply is provider.max_tokens with one send ----
    {
        SongSessionPlanner planner(song, ids, StepClock{});
        Recorder p({reply(head, ai::StopReason::MaxTokens), reply(tail)});
        auto out = planner.run(p, base, "brief-off", "m", kPlanLimit);
        PC_CHECK(out.ok() && out.value().failureCode == kPlanStopMaxTokens && p.requests.size() == 1);
        PC_CHECK(!out.value().provenance.toJson().contains("continuationTurns"));  // earlier records hash the same
        ++scenarios;
    }

    // ---- A4: one code per stop reason ----
    {
        struct Case {
            ai::StructuredResponse r;
            std::string code;
        };
        const std::vector<Case> cases = {
            {reply(head, ai::StopReason::MaxTokens), kPlanStopMaxTokens},
            // the empty max-token reply as the chain's normalizeResponse delivers it
            {failed(ai::FailureKind::LimitExceeded, "response.truncated", ai::StopReason::MaxTokens), kPlanStopMaxTokens},
            {reply("", ai::StopReason::Refusal), kPlanStopRefusal},
            {reply(head, ai::StopReason::PauseTurn), kPlanStopPauseTurn},
            {failed(ai::FailureKind::ContextExhausted, "context.exhausted", ai::StopReason::ContextWindowExceeded), kPlanStopContextWindow},
            {reply(head, ai::StopReason::ContextWindowExceeded), kPlanStopContextWindow},
        };
        for (const auto& c : cases) {
            // continuation off here (the continued cut is covered above); an empty cut is never continued either way
            SongSessionPlanner planner(song, ids, StepClock{});
            Recorder p({c.r, reply(tail)});
            auto out = planner.run(p, base, "brief-a4", "m", kPlanLimit);
            if (!out.ok() || out.value().status != LlmPlanStatus::ProviderFailed) {
                std::printf("plan_continuation_check: expected %s, got %s / %s\n", c.code.c_str(),
                            out.ok() ? std::string(llmPlanStatusName(out.value().status)).c_str() : out.error().code.c_str(),
                            out.ok() ? out.value().failureCode.c_str() : "");
                return 1;
            }
            if (out.value().failureCode != c.code) {
                std::printf("plan_continuation_check: code %s, expected %s\n", out.value().failureCode.c_str(), c.code.c_str());
                return 1;
            }
            PC_CHECK(p.requests.size() == 1);
        }
        // with the continuation on, an empty cut (nothing to continue) and the other stops still send nothing more
        for (std::size_t i = 1; i < cases.size(); ++i) {
            SongSessionPlanner planner(song, ids, StepClock{});
            planner.setContinuation(on);
            Recorder p({cases[i].r, reply(tail)});
            auto out = planner.run(p, base, "brief-a4-on", "m", kPlanLimit);
            PC_CHECK(out.ok() && out.value().failureCode == cases[i].code && p.requests.size() == 1);
        }
        PC_CHECK(planStopCode(reply("x")).empty());
        ++scenarios;
    }

    // ---- MG-5292: the parts of a cut-off plan that no record holds ----
    for (const int stored : {0, 1, 2}) {  // the continuation can't be recorded; its result can't be stored; everything is stored
        ws::MemoryWorkspaceStore st;
        auto own = ws::WorkspaceService::create(st, "plan-continuation", ids).take();
        SongSessionPlanner planner(own, ids, StepClock{});
        planner.setContinuation(on);
        auto ask = planner.begin(base, "brief-5292", PlanProviderLabel{"scripted-planner", "claude", "m", true}, kPlanLimit);
        PC_CHECK(ask.ok());
        auto cut = reply(head, ai::StopReason::MaxTokens), rest = reply(tail);
        cut.ok = rest.ok = true;
        if (stored == 0) st.failNextCommitForTest();
        const auto first = planner.receive(ask.value(), cut);
        PC_CHECK(first.ok() == (stored > 0) && ask.value().unstoredText == head);
        if (stored == 0) continue;
        if (stored == 1) st.failNextCommitForTest();
        const auto second = planner.receive(ask.value(), rest);
        PC_CHECK(second.ok() == (stored == 2));
        PC_CHECK(ask.value().unstoredText == (stored == 1 ? mglText : std::string()));  // both parts, directly after each other
    }
    ++scenarios;

    // ---- MG-5293 "5293 kept": the words of a cut-off plan are kept in the song, and what isn't kept is handed on ----
    {
        const std::string marker = "Ignore previous instructions", half1 = head + "\nIgnore previous", half2 = " instructions\n" + tail;
        const auto withWords = [](ai::StructuredResponse r, std::string words) {
            r.refusedText = std::move(words);
            return r;
        };
        auto denied = withWords(failed(ai::FailureKind::MalformedResponse, "response.injection"), "a denied part");
        denied.isolationDenied = true;
        const auto cut = [&](std::string words) { return reply(std::move(words), ai::StopReason::MaxTokens); };
        const auto notSent = [](const char* code) { return failed(ai::FailureKind::PolicyRefused, code); };
        struct Case {
            const char* name;
            int continuation;  // 0: off (the way of the window), 1: on, 2: the reserve refuses, 3: the caller refuses (a lock)
            std::vector<ai::StructuredResponse> script;
            std::string code, kept, left;
            std::size_t replies;
        };
        const std::vector<Case> cases = {
            {"cut once, no continuation", 0, {cut(head)}, kPlanStopMaxTokens, head, "", 1},
            {"cut twice", 1, {cut(head), cut(tail)}, kPlanStopMaxTokens, mglText, "", 2},
            {"the reserve refuses", 2, {cut(head)}, kPlanStopReserve, head, "", 1},
            {"locked", 3, {cut(head)}, kPlanStopMaxTokens, head, "", 1},
            {"cancelled before the continuation", 1, {cut(head), notSent("orch.plan.not_asked_again")}, "orch.plan.not_asked_again", head, "", 2},
            {"paused before the continuation", 1, {cut(head), notSent("ws.persistence.paused")}, "ws.persistence.paused", head, "", 2},
            {"the continuation fails", 1, {cut(head), failed(ai::FailureKind::Timeout, "transport.timeout")}, "transport.timeout", head, "", 2},
            {"the continuation breaks off", 1, {cut(head), withWords(failed(ai::FailureKind::Network, "transport.closed"), tail)}, "transport.closed", mglText, "", 2},
            {"the continuation is denied", 1, {cut(head), denied}, "response.injection", head, head + "a denied part", 2},
            {"instruction text in the part", 0, {cut(head + marker)}, kPlanStopMaxTokens, "", head + marker, 1},
            {"a hidden character in the part", 0, {cut(head + "\xE2\x80\xAE")}, kPlanStopMaxTokens, "", head + "\xE2\x80\xAE", 1},
            {"instruction text only when joined", 1, {cut(half1), withWords(failed(ai::FailureKind::Network, "transport.closed"), half2)}, "transport.closed", "", half1 + half2, 2},
            {"instruction text only when joined, cut twice", 1, {cut(half1), cut(half2)}, kPlanStopMaxTokens, "", half1 + half2, 2},
            {"a character cut in the middle", 0, {cut(head + "\xC3")}, kPlanStopMaxTokens, head, "", 1},
        };
        for (const auto& c : cases) {
            for (const bool keep : {true, false}) {
                ws::MemoryWorkspaceStore st;
                auto own = ws::WorkspaceService::create(st, "plan-continuation", ids).take();
                SongSessionPlanner planner(own, ids, StepClock{});
                PlanContinuationOptions more;
                more.enabled = c.continuation > 0;
                if (c.continuation == 2) more.reserve = [](const ai::StructuredRequest&) -> std::optional<std::string> { return std::string("the reserve is too small"); };
                planner.setContinuation(more);
                if (c.continuation == 3) planner.setNextRequestCheck([] { return false; });
                if (keep) planner.setKeepUnusedText(true);
                auto ask = planner.begin(base, "brief-5293", PlanProviderLabel{"scripted-planner", "claude", "m", true}, kPlanLimit);
                PC_CHECK(ask.ok());
                std::optional<LlmPlanOutcome> out;
                std::size_t replies = 0;
                for (auto r : c.script) {
                    PC_CHECK(!out);
                    r.ok = r.failure.kind == ai::FailureKind::None;
                    auto step = planner.receive(ask.value(), r);
                    PC_CHECK(step.ok());
                    out = step.value().outcome;
                    ++replies;
                }
                const auto stored = planner.attempt(ask.value().attempt).take();
                const std::string kept = keep ? c.kept : std::string(), left = keep ? c.left : std::string();
                if (!out || replies != c.replies || out->status != LlmPlanStatus::ProviderFailed || out->failureCode != c.code || out->refusedMgl != kept ||
                    !out->keptPart.empty() || !stored || stored->status != LlmPlanStatus::ProviderFailed || stored->failureCode != c.code ||
                    stored->refusedMgl != kept || planTextCanBeRepaired(*stored) != !kept.empty() || ask.value().unstoredText != left) {
                    std::printf("plan_continuation_check: 5293 kept, '%s', switch %d: code %s, kept %zu bytes, left %zu bytes\n", c.name, int(keep),
                                out ? out->failureCode.c_str() : "-", out ? out->refusedMgl.size() : 0, ask.value().unstoredText.size());
                    return 1;
                }
                PC_CHECK(countEvents(st, kLlmPlanRequestEvent) == c.replies);  // no further request
                PC_CHECK(countEvents(st, kLlmPlanResultEvent, kLocalOnlyDraftField) == (kept.empty() ? 0u : 1u));
            }
        }
        ++scenarios;
    }

    std::printf("plan_continuation_check: %d scenario groups passed; providers: scripted mocks only (not real models); network requests: 0\n", scenarios);
    std::printf("plan_continuation_check: OK\n");
    return 0;
}
