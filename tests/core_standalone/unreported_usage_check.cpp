// MG-1372 Qt-free check (backlog.cap_0086.ac01_measure_unreported_token_usage_limit): a sent call whose answer reported no
// usage counts at its sent output limit in a conservative bound, the observed count is stored as unknown (null), and
// the reported sum, the session stop and records of all-reported sessions are unchanged. An independent usage figure is
// compared with the measure, and a record that reports the bound as the actual count is caught.
// Scripted in-process mock providers only (protocol tests, not real models): no socket, client or credential.
#include "mg_test_main.h"
#include <cstdio>
#include <memory>
#include <string>
#include <vector>

#include "midigenesis/ai/provider.h"
#include "midigenesis/mcp/role_tools.h"
#include "midigenesis/mgl/compiler.h"
#include "midigenesis/mgl/parser.h"
#include "midigenesis/orchestration/coordinator.h"
#include "midigenesis/orchestration/role.h"
#include "midigenesis/orchestration/role_tool_session.h"
#include "midigenesis/orchestration/state.h"
#include "midigenesis/orchestration/usage_measure.h"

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

// Answers every request with commentary. Usage is reported only for the requests listed in `reportedOutput` (by send
// order, value = output tokens); every other answer reports no usage. Records each sent maxTokens.
class ScriptedUsage : public ai::ModelProvider {
public:
    std::string name() const override { return "unreported-usage-mock"; }
    bool isMock() const override { return true; }
    ai::ProviderCapabilities capabilities() const override { return ai::claudeCapabilities(); }
    ai::StructuredResponse send(const ai::StructuredRequest& req) override {
        const std::size_t n = limits.size();
        limits.push_back(req.maxTokens);
        ai::StructuredResponse r;
        r.providerName = name();
        r.isMock = true;
        if (refuseUnsent) {
            r.ok = false;
            r.failure = ai::makeFailure(ai::FailureKind::LimitExceeded, "budget.calls", "refused before sending (mock)");
            return r;
        }
        r.ok = true;
        if (toolFirst && !req.tools.empty() && req.turns.size() == 1) {  // the tool loop's first turn reads song_summary
            r.toolCalls = {{"c" + std::to_string(n + 1), "song_summary", Json::object()}};
            r.stopReason = ai::StopReason::ToolUse;
            r.stopReasonRaw = "tool_use";
            if (n < reportedOutput.size() && reportedOutput[n] >= 0) r.usage = {40, reportedOutput[n], 0, 0, true};
            return r;
        }
        r.text = kAnswer;
        r.stopReason = ai::StopReason::EndTurn;
        r.stopReasonRaw = "end_turn";
        if (n < reportedOutput.size() && reportedOutput[n] >= 0) r.usage = {40, reportedOutput[n], 0, 0, true};
        return r;
    }
    std::vector<std::int64_t> reportedOutput;  // -1 = not reported
    std::vector<int> limits;
    bool refuseUnsent = false;
    bool toolFirst = false;  // with tools offered, the first turn is a song_summary call (a tool loop of two turns)
};

std::shared_ptr<RoleToolPolicy> toolPolicy() {
    static const auto registry = mcp::inAppRegistry();
    auto policy = std::make_shared<RoleToolPolicy>();
    policy->registryTool = mcp::registryToolResolver(registry);
    return policy;
}

mgl::Project project() {
    mgl::Project p;
    auto parsed = mgl::parseText(
        "MGL 1\nCOMPOSITION \"Unreported usage check\"\nPPQ 96\nTEMPO 110\nKEY A_MINOR\nMETER 4/4\n"
        "SECTION VERSE 8 BARS\nSECTION CHORUS 8 BARS\nHARMONY main { Am | F | C | G }\n"
        "TRACK LEAD { ENGINE contour_arch; ROLE LEAD }\nTRACK BASS { ENGINE bass_octave; ROLE BASS }\n"
        "TRACK DRUMS { ENGINE drums_rock; ROLE DRUMS }\nTRACK PAD { ENGINE pad_voice_led; ROLE PAD }\n");
    if (!parsed.document) return p;
    p.plan = *parsed.document;
    auto compiled = mgl::compile(p.plan);
    if (compiled.composition) p.score = *compiled.composition;
    return p;
}

struct SessionRun {
    Json usage;
    std::vector<int> limits;
    SessionUsage counters;
};

// A session with exactly `calls` provider calls; `reported` scripts the usage of each call.
SessionRun session(int calls, std::vector<std::int64_t> reported) {
    ScriptedUsage mock;
    mock.reportedOutput = std::move(reported);
    auto st = CompositionState::create(project());
    SessionConfig cfg;
    cfg.roles = defaultSessionRoles();
    cfg.provider = &mock;
    cfg.budget.maxSteps = 16;
    cfg.budget.providerCallsPerSession = calls;
    cfg.budget.providerCallsPerRole = 1;
    Coordinator coord(*st.state, cfg);
    coord.run();
    SessionRun r;
    r.usage = coord.toJson()["usage"];
    r.limits = mock.limits;
    r.counters = coord.usage();
    return r;
}

std::int64_t sum(const std::vector<int>& v) {
    std::int64_t s = 0;
    for (int x : v) s += x;
    return s;
}

std::string show(const Json& j) { return j.dump(); }
}  // namespace

MG_TEST_MAIN(unreported_usage_check) {
    // ---- Part 1 (US1): one role, two unreported calls at the sent limit 1024 -> bound 2048 (SC-001) ----
    {
        ScriptedUsage mock;
        Provenance prov;
        prov.role = "music_theorist";
        ProviderBudget b;
        b.maxCalls = 2;
        b.maxOutputTokens = 1024;
        for (int i = 0; i < 2; ++i) {
            ai::StructuredRequest req;
            req.system = "Answer with one JSON object.";
            req.turns.push_back({"user", "review the harmony", {}, {}});
            (void)askProvider(mock, req, b, prov);
        }
        check(mock.limits.size() == 2 && mock.limits[0] == 1024 && mock.limits[1] == 1024, "two requests sent at limit 1024");
        check(prov.unreportedCalls == 2 && prov.unreportedOutputBound == 2048,
              "provenance: 2 unreported calls, bound 2048 (" + std::to_string(prov.unreportedCalls) + ", " +
                  std::to_string(prov.unreportedOutputBound) + ")");
        const Json j = provenanceToJson(prov);
        check(j["usage"]["unreported_calls"].asInt() == 2 && j["usage"]["output_tokens_bound"].asInt() == 2048 &&
                  j["usage"]["output_tokens"].asInt() == 0 && !j["usage"]["reported"].asBool(),
              "provenance JSON: unreported_calls 2, output_tokens_bound 2048, output_tokens 0: " + show(j["usage"]));
        check(prov.source == ProvenanceSource::Mock && j["label"].asString().find("mock provider") != std::string::npos,
              "the provenance keeps its mock label");
    }
    // ---- the same in a role's tool loop: each sent turn without usage counts at its sent limit (P4 in the loop guard) ----
    {
        ScriptedUsage mock;
        mock.toolFirst = true;
        auto created = CompositionState::create(project());
        auto session = std::make_shared<RoleToolSession>("harmony_specialist", created.state->current(), toolPolicy());
        Provenance prov;
        prov.role = "harmony_specialist";
        ProviderBudget b;
        b.maxCalls = 4;
        b.maxOutputTokens = 1024;
        b.maxLoopOutputTokens = 65536;
        ai::StructuredRequest req;
        req.system = "You are the harmony specialist. Answer with one JSON object.";
        req.turns.push_back({"user", "Improve the harmony.", {}, {}});
        req.maxTokens = 1024;
        (void)askProvider(mock, req, b, prov, session.get());
        check(mock.limits.size() == 2, "tool loop: two turns sent (" + std::to_string(mock.limits.size()) + ")");
        check(prov.unreportedCalls == static_cast<int>(mock.limits.size()) && prov.unreportedOutputBound == sum(mock.limits) &&
                  sum(mock.limits) > 0,
              "tool loop: every unreported turn counted at its sent limit (" + std::to_string(prov.unreportedCalls) + " calls, bound " +
                  std::to_string(prov.unreportedOutputBound) + ", sent " + std::to_string(sum(mock.limits)) + ")");
        // A loop whose turns all report usage adds nothing.
        ScriptedUsage reported;
        reported.toolFirst = true;
        reported.reportedOutput = {120, 80};
        Provenance p2;
        p2.role = "harmony_specialist";
        (void)askProvider(reported, req, b, p2, session.get());
        check(reported.limits.size() == 2 && p2.unreportedCalls == 0 && p2.unreportedOutputBound == 0 && p2.usage.outputTokens == 200,
              "tool loop, all reported: no unreported call, output 200 (" + std::to_string(p2.usage.outputTokens) + ")");
    }
    // ---- a role refused before sending adds nothing (FR-004, P5) ----
    {
        ScriptedUsage mock;
        mock.refuseUnsent = true;
        Provenance prov;
        prov.role = "music_theorist";
        ProviderBudget b;
        b.maxOutputTokens = 1024;
        ai::StructuredRequest req;
        req.system = "Answer with one JSON object.";
        req.turns.push_back({"user", "review the harmony", {}, {}});
        (void)askProvider(mock, req, b, prov);
        check(prov.unreportedCalls == 0 && prov.unreportedOutputBound == 0, "refused before sending: bound and count unchanged");
        check(!provenanceToJson(prov)["usage"].contains("unreported_calls"), "refused before sending: no added key");
    }
    // ---- session: two unreported calls -> count 2, bound = the two sent limits, observed null ----
    std::vector<Json> sessionRecords;
    {
        const SessionRun r = session(2, {});
        check(r.limits.size() == 2, "unreported session: exactly 2 requests sent (" + std::to_string(r.limits.size()) + ")");
        check(r.usage["unreported_calls"].asInt() == 2, "unreported session: unreported_calls 2: " + show(r.usage));
        check(r.usage["output_tokens_bound"].asInt() == sum(r.limits) && sum(r.limits) > 0,
              "unreported session: bound = sum of sent limits " + std::to_string(sum(r.limits)) + ": " + show(r.usage));
        check(r.usage.contains("output_tokens_observed") && r.usage["output_tokens_observed"].isNull(), "unreported session: observed null");
        check(r.usage["output_tokens"].asInt() == 0 && !r.usage["tokens_reported"].asBool(), "unreported session: reported sum 0 unchanged");
        sessionRecords.push_back(r.usage);
    }
    // ---- mixed: 300 reported + one unreported -> bound 300 + its sent limit ----
    {
        const SessionRun r = session(2, {300, -1});
        check(r.limits.size() == 2, "mixed session: 2 requests sent");
        const std::int64_t want = 300 + (r.limits.size() == 2 ? r.limits[1] : 0);
        check(r.usage["unreported_calls"].asInt() == 1 && r.usage["output_tokens_bound"].asInt() == want &&
                  r.usage["output_tokens"].asInt() == 300 && r.usage["output_tokens_observed"].isNull(),
              "mixed session: 1 unreported, bound " + std::to_string(want) + ", output_tokens 300: " + show(r.usage));
        sessionRecords.push_back(r.usage);
    }
    // ---- all reported (300 + 200): none of the added keys, earlier record unchanged (SC-004) ----
    {
        const SessionRun r = session(2, {300, 200});
        check(!r.usage.contains("unreported_calls") && !r.usage.contains("output_tokens_bound") && !r.usage.contains("output_tokens_observed"),
              "all-reported session: no added key: " + show(r.usage));
        check(r.usage["output_tokens"].asInt() == 500 && r.usage["tokens_reported"].asBool(), "all-reported session: output_tokens 500");
        Json u = r.usage;
        Json trimmed = Json::object();
        for (const char* k : {"tokens_reported", "input_tokens", "output_tokens"}) trimmed[k] = u[k];
        check(trimmed.dump() == R"({"input_tokens":80,"output_tokens":500,"tokens_reported":true})" ||
                  trimmed.dump() == R"({"tokens_reported":true,"input_tokens":80,"output_tokens":500})",
              "all-reported usage keys dump as before: " + trimmed.dump());
        sessionRecords.push_back(r.usage);
    }

    // ---- Part 2 (US2): comparison with an independent figure (SC-002) ----
    {
        UsageMeasure m;
        m.reportedOutputTokens = 300;
        m.outputTokensBound = 1324;
        m.unreportedCalls = 1;
        struct Case {
            std::optional<std::int64_t> figure;
            const char* want;
        };
        const Case cases[] = {{300, "agrees"}, {900, "agrees"}, {1324, "agrees"}, {1500, "above_bound"}, {200, "below_reported"},
                              {std::nullopt, "not_available"}};
        int ok = 0;
        for (const auto& c : cases) {
            const UsageComparison cmp = compareUsage(m, {c.figure, "provider console"});
            if (cmp.verdict == c.want && cmp.source == "provider console") ++ok;
            else std::printf("FAIL figure %lld: %s (want %s)\n", c.figure ? static_cast<long long>(*c.figure) : -1LL, cmp.verdict.c_str(), c.want);
        }
        check(ok == 6, "six comparison cases (" + std::to_string(ok) + " of 6)");
        check(compareUsage(m, {900, std::string(65, 'a')}).verdict == "not_available", "a 65-byte label: not_available");
        check(compareUsage(m, {900, "a/b"}).verdict == "not_available", "a label with '/': not_available");
        check(compareUsage(m, {-1, "console"}).verdict == "not_available", "a negative figure: not_available");
        const Json cj = usageComparisonJson(compareUsage(m, {900, "console"}));
        check(cj["verdict"].asString() == "agrees" && cj["source"].asString() == "console" && cj["output_tokens_bound"].asInt() == 1324,
              "comparison JSON names the verdict and the source: " + cj.dump());
        SessionUsage su;
        su.outputTokens = 300;
        su.unreportedCalls = 1;
        su.outputTokensBound = 1324;
        const UsageMeasure mm = usageMeasureOf(su);
        check(mm.reportedOutputTokens == 300 && mm.outputTokensBound == 1324 && mm.unreportedCalls == 1, "usageMeasureOf reads the session counters");
    }

    // ---- Part 3 (US3): bound reported as actual is caught (SC-003) ----
    {
        auto parse = [](const char* t) { return Json::parse(t).value(); };
        auto one = [](const std::vector<std::string>& v, const char* code) { return v.size() == 1 && v[0] == code; };
        const Json p1 = parse(R"({"tokens_reported":true,"unreported_calls":2,"output_tokens":2048,"output_tokens_bound":2048})");
        const Json p2 = parse(R"({"tokens_reported":false,"unreported_calls":2,"output_tokens":0,"output_tokens_bound":2048,"output_tokens_observed":2048})");
        const Json p3 = parse(R"({"tokens_reported":true,"unreported_calls":1,"output_tokens":500,"output_tokens_bound":300})");
        check(one(usageMeasureProblems(p1), "bound_as_actual"), "P1 bound reported as actual: bound_as_actual");
        check(one(usageMeasureProblems(p2), "bound_as_actual"), "P2 observed shown as a number: bound_as_actual");
        check(one(usageMeasureProblems(p3), "bound_below_reported"), "P3 bound below reported: bound_below_reported");
        int clean = 0;
        for (const auto& u : sessionRecords) clean += usageMeasureProblems(u).empty() ? 1 : 0;
        check(clean == static_cast<int>(sessionRecords.size()) && clean == 3, "N1: the three session records give no problem");
        check(usageMeasureProblems(parse(R"({"tokens_reported":true,"input_tokens":40,"output_tokens":300})")).empty(),
              "N2: a record written before MG-1372 gives no problem");
    }

    if (failures) {
        std::printf("unreported_usage_check: %d failure(s)\n", failures);
        return 1;
    }
    std::printf("unreported_usage_check: OK\n");
    return 0;
}
