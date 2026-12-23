// MG-2528 (backlog.r8_255.ac01..ac04), Qt-free, fakes only: what a remote job sends is listed by part and tool before it
// goes; a remote model is suggested only after the local one failed; a local plan asks for low reasoning; an unavailable
// provider gives the request back with one next step. Each case also shows that its check notices the planted fault.
#include "mg_test_main.h"
#include <cstdio>
#include <string>
#include <utility>
#include <vector>

#include "midigenesis/ai/audit.h"
#include "midigenesis/ai/outbound_summary.h"
#include "midigenesis/ai/provider.h"
#include "midigenesis/ai/provider_profile.h"
#include "midigenesis/ai/structured.h"
#include "midigenesis/orchestration/llm_song_plan.h"
#include "midigenesis/orchestration/plan_editing.h"
#include "midigenesis/orchestration/routing.h"

namespace {
using namespace mg;
using namespace mg::ai;
using namespace mg::orch;

int failures = 0;
void check(bool ok, const char* what) {
    if (ok) return;
    std::printf("FAIL %s\n", what);
    ++failures;
}

const std::string kSecretText = "planted-private-brief-7731";

StructuredRequest toolRequest() {
    StructuredRequest r;
    r.system = "system " + kSecretText;
    r.turns = {{"user", "write it for " + kSecretText, {}, {}}};
    r.maxTokens = 64;
    ToolDefinition a, b;
    a.name = "score_notes";
    a.description = "describes " + kSecretText;
    b.name = "song_propose";
    a.inputSchema = b.inputSchema = Json::object();
    r.tools = {a, b};
    return r;
}
StructuredResponse answer(bool ok, FailureKind kind = FailureKind::Timeout) {
    StructuredResponse r;
    r.ok = ok;
    r.text = ok ? "fine" : "";
    r.model = "reported";
    if (!ok) {
        r.failure.kind = kind;
        r.failure.code = "planted.failure";
    }
    return r;
}

ProviderCapabilities withTools(bool remote) {
    auto c = localCompatibleCapabilities(remote);
    c.toolUse = true;
    return c;
}

struct Bench {
    ProviderProfile local = makeProviderProfile(ProviderKind::LocalCompatible, "http://127.0.0.1:1234/v1", "qwen-test", {}).value();
    ProviderProfile hosted = makeProviderProfile(ProviderKind::LocalCompatible, "https://models.example.org/v1", "hosted-test", {}).value();
    ProviderProfile claude = makeProviderProfile(ProviderKind::Claude, "https://api.anthropic.com", "claude-test", {}).value();
    ProviderProfileRegistry reg;
    RoutingTable table;
    std::string reason;  // empty = available
    ScriptedModelProvider localMock, remoteMock;

    Bench(std::vector<StructuredResponse> localAnswers, std::vector<StructuredResponse> remoteAnswers, bool withRemote = true)
        : localMock("mock-local", withTools(false), std::move(localAnswers)),
          remoteMock("mock-remote", withTools(true), std::move(remoteAnswers)) {
        (void)reg.add(local);
        if (withRemote) (void)reg.add(claude), (void)reg.add(hosted);
    }
    RoutedDispatcher dispatcher() {
        return RoutedDispatcher(
            table, reg, [this](const ProviderProfile&) { return ProfileAvailability{reason.empty(), reason}; },
            [this](const ProviderProfile& p) -> ModelProvider* { return p.id == local.id ? &localMock : &remoteMock; });
    }
};

bool listsJob(const DispatchRecord& r) {
    const std::string js = dispatchRecordToJson(r).dump();
    return r.outbound && r.outbound->tools == std::vector<std::string>{"score_notes", "song_propose"} &&
           js.find("\"tools\"") != std::string::npos && js.find("song_propose") != std::string::npos && js.find(kSecretText) == std::string::npos;
}
int suggestions(const RoutedDispatcher& d) {
    int n = 0;
    for (const auto& r : d.records()) n += !r.suggestedProfile.empty();
    return n;
}

void ac01() {
    for (const bool hosted : {false, true}) {  // Claude, and a compatible server that is not this computer
        Bench b({}, {answer(true)});
        check(b.table.setRole("melody_specialist", RouteTarget::profile(hosted ? b.hosted.id : b.claude.id)).ok(), "route");
        auto d = b.dispatcher();
        const auto r = d.dispatch("melody_specialist", "verse.melody", toolRequest());
        check(r.response.ok && b.remoteMock.calls() == 1, "the remote job went out once");
        check(listsJob(r.record), "every remote job records its parts and tools, no content");
        DispatchRecord old = r.record;  // planted: MG-484 without the summary
        old.outbound.reset();
        check(!listsJob(old), "PLANT the record without the summary is noticed");
        DispatchRecord leaky = r.record;  // planted P1: the text itself is listed
        leaky.outbound->fields.push_back({toolRequest().system, 1});
        check(!listsJob(leaky), "PLANT P1 the listed text is noticed");
    }
    const std::string words = outboundSummaryText(outboundSummary(toolRequest()));
    check(words.find("instructions for the model") != std::string::npos && words.find("1 message;") != std::string::npos &&
              words.find("2 tools (score_notes, song_propose)") != std::string::npos && words.find("64 output tokens") != std::string::npos &&
              words.find(kSecretText) == std::string::npos,
          "the sentence names parts and tools");
    const auto plan = structuredPlanRequest("a calm waltz " + kSecretText, 2048, true);
    const auto planParts = outboundSummary(plan);
    check(planParts.tools.empty() && outboundSummaryText(planParts).find("no tools") != std::string::npos, "a plan job says: no tools");
    ScriptedModelProvider catcher("mock", claudeCapabilities(), {answer(false)});
    (void)requestPlanStructured(catcher, "a calm waltz " + kSecretText);
    const auto sent = outboundSummary(catcher.lastRequest());
    const auto told = outboundSummary(structuredPlanRequest("a calm waltz " + kSecretText, catcher.capabilities().maxOutputTokens, true));
    check(catcher.calls() == 1 && outboundSummaryText(sent) == outboundSummaryText(told) &&
              requestHash(catcher.lastRequest()) == requestHash([&] {
                  auto t = structuredPlanRequest("a calm waltz " + kSecretText, catcher.capabilities().maxOutputTokens, true);
                  t.model = catcher.lastRequest().model;
                  return t;
              }()),
          "the request described is the request sent");

    Bench no({}, {answer(true)});
    no.reason = "consent declined";
    check(no.table.setRole("melody_specialist", RouteTarget::profile(no.claude.id)).ok(), "route");
    auto d = no.dispatcher();
    const auto r = d.dispatch("melody_specialist", "verse.melody", toolRequest());
    check(no.remoteMock.calls() == 0 && !r.record.sent && d.records().size() == 1 && listsJob(r.record), "declined: listed, nothing sent");
    check(r.record.nextStep && r.record.nextStep->reasonClass == "consent_declined", "declined before send");

    Bench here({answer(true)}, {});
    check(here.table.setRole("melody_specialist", RouteTarget::profile(here.local.id)).ok(), "route");
    auto dl = here.dispatcher();
    const auto rl = dl.dispatch("melody_specialist", "verse.melody", toolRequest());
    check(!rl.record.outbound && dispatchRecordToJson(rl.record).dump().find("outbound") == std::string::npos, "a job on this computer keeps the old record");
}

void ac02() {
    // The rule every log must keep: a suggestion stands right after a failed local job of the same role.
    auto lawful = [](const std::vector<DispatchRecord>& log) {
        for (std::size_t i = 0; i < log.size(); ++i)
            if (!log[i].suggestedProfile.empty() &&
                (i == 0 || log[i - 1].ok || log[i - 1].role != log[i].role || !log[i - 1].suggestedProfile.empty() || log[i].sent))
                return false;
        return true;
    };
    Bench b({answer(true), answer(false), answer(false)}, {});
    check(b.table.setRole("melody_specialist", RouteTarget::profile(b.local.id)).ok(), "route");
    auto d = b.dispatcher();
    (void)d.dispatch("melody_specialist", "a", toolRequest());
    check(suggestions(d) == 0, "no suggestion while the local model answers");
    const auto failed = d.dispatch("melody_specialist", "b", toolRequest());
    check(suggestions(d) == 1 && d.records().size() == 3 && d.records().back().suggestedProfile == b.claude.id, "one suggestion after the failure");
    check(!failed.response.ok && failed.record.suggestedProfile.empty(), "the failed job itself is unchanged");
    (void)d.dispatch("melody_specialist", "c", toolRequest());
    check(suggestions(d) == 1, "once per role");
    check(b.remoteMock.calls() == 0 && b.localMock.calls() == 3, "the remote model got nothing; the route is the same");
    check(lawful(d.records()), "the log keeps the rule");
    auto early = d.records();  // planted P2: suggested before the local job
    std::swap(early[1], early[2]);
    check(!lawful(early), "PLANT P2 an early suggestion is noticed");

    for (const FailureKind kind : {FailureKind::Cancelled, FailureKind::ConsentRequired}) {
        Bench s({answer(false, kind)}, {});
        check(s.table.setRole("melody_specialist", RouteTarget::profile(s.local.id)).ok(), "route");
        auto ds = s.dispatcher();
        (void)ds.dispatch("melody_specialist", "a", toolRequest());
        check(suggestions(ds) == 0, "the person's own stop or refusal suggests nothing");
    }
    Bench alone({answer(false)}, {}, false);
    check(alone.table.setRole("melody_specialist", RouteTarget::profile(alone.local.id)).ok(), "route");
    auto da = alone.dispatcher();
    (void)da.dispatch("melody_specialist", "a", toolRequest());
    check(suggestions(da) == 0, "no remote profile, no suggestion");
    Bench far({}, {answer(false)});
    check(far.table.setRole("melody_specialist", RouteTarget::profile(far.hosted.id)).ok(), "route");
    auto df = far.dispatcher();
    (void)df.dispatch("melody_specialist", "a", toolRequest());
    check(suggestions(df) == 0, "a failed server elsewhere is not a local failure");
}

void ac03() {
    for (const std::string setting : {std::string(), std::string("medium")}) {
        PlanPromptOptions options;
        if (!setting.empty()) options.reasoning = setting;
        const std::string want = setting.empty() ? "low" : setting;
        const StructuredRequest plan = llmPlanRequest(defaultPlanDraft(), "", 1024, {}, options);
        Bench b({answer(true)}, {});
        check(b.table.setRole("melody_specialist", RouteTarget::profile(b.local.id)).ok(), "route");
        auto d = b.dispatcher();
        (void)d.dispatch("melody_specialist", "plan", plan);
        check(b.localMock.calls() == 1 && b.localMock.lastRequest().reasoning == want, "P3 the routed local plan keeps its reasoning setting");
    }
}

void ac04() {
    struct Row { const char *reason, *cls, *words; };
    const Row rows[] = {{"The server is NOT RUNNING", "not_running", "Start the local model server"},
                        {"not configured", "not_configured", "Provider studio"},
                        {"consent declined", "consent_declined", "Allow network use"},
                        {"odd", "other", "another route"}};
    auto kept = [](const DispatchResult& r, const StructuredRequest& given) {
        return r.keptRequest && r.keptDigest == requestHash(given) && requestHash(*r.keptRequest) == r.keptDigest &&
               r.keptRequest->tools.size() == given.tools.size() && r.keptRequest->reasoning == given.reasoning;
    };
    for (const auto& row : rows) {
        Bench b({}, {});
        b.reason = row.reason;
        check(b.table.setRole("melody_specialist", RouteTarget::profile(b.claude.id)).ok(), "route");
        auto d = b.dispatcher();
        StructuredRequest given = toolRequest();
        given.reasoning = "medium";
        auto r = d.dispatch("melody_specialist", "a", given);
        check(r.response.failure.code == "routing.profile_unavailable" && b.remoteMock.calls() == 0, "unavailable, nothing sent");
        check(kept(r, given), "the request comes back unchanged");
        check(r.record.nextStep && r.record.nextStep->reasonClass == row.cls && r.record.nextStep->text.find(row.words) != std::string::npos, row.cls);
        check(r.response.failure.message.find(row.words) != std::string::npos, "the message carries the next step");
        check(dispatchRecordToJson(r.record).dump().find(kSecretText) == std::string::npos, "the record holds no request text");
        r.keptRequest.reset();  // planted P4: MG-484 drops the request
        check(!kept(r, given), "PLANT P4 the dropped request is noticed");
    }
    Bench b({}, {});
    ProviderProfileRegistry empty;
    check(b.table.setRole("melody_specialist", RouteTarget::profile(b.claude.id)).ok(), "route");
    RoutedDispatcher d(b.table, empty, [](const ProviderProfile&) { return ProfileAvailability{true, {}}; }, {});
    const auto missing = d.dispatch("melody_specialist", "a", toolRequest());
    check(missing.response.failure.code == "routing.profile_missing" && !missing.record.nextStep && !missing.keptRequest, "P5 a missing profile keeps its own message");
}
}  // namespace

MG_TEST_MAIN_ARGS(routing_privacy_check, int argc, char** argv) {
    const std::string mode = argc > 1 ? argv[1] : "";
    if (mode == "ac01") ac01();
    else if (mode == "ac02") ac02();
    else if (mode == "ac03") ac03();
    else if (mode == "ac04") ac04();
    else return 2;
    if (failures) return 1;
    std::printf("routing_privacy_check: OK (%s)\n", mode.c_str());
    return 0;
}
