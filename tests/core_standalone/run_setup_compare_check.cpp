// MG-2357 (CTest backlog.r8_084.ac01 and backlog.r8_084.ac01_host): every recorded run carries its full setup, and two
// runs compare only under one task contract (same prompt format, system prompt, brief, tools, output schema, budget).
//   core  scripted providers behind the real RecordingProvider: every setup field is written and no prompt, brief or
//         answer text is; an audit without a setup reads as unknown and is written back unchanged; two providers under
//         one contract compare, labelled mock; a pair that differs in one contract field names exactly that field; a run
//         that changes its own contract never compares. Four planted faults must each be reported.
//   host  the shipped Qt-free studio host: `studio audit compare` on two files that compare, a pair with other caps, an
//         audit without a setup, one file only (exit 2) and a missing file (exit 3).
// Offline: scripted providers only, never a real model, 0 USD.
// Usage: mg_core_tests run_setup_compare_check core | host <midigenesis_studio_core> <work dir>
#include "mg_test_main.h"

#include <algorithm>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <functional>
#include <set>
#include <string>
#include <vector>
#ifndef _WIN32
#include <sys/wait.h>
#endif

#include "midigenesis/ai/audit.h"
#include "midigenesis/core/json.h"

namespace {
using namespace mg;
using namespace mg::ai;
namespace fs = std::filesystem;
using Strings = std::vector<std::string>;

const std::string kSystemMark = "PLANTED-SYSTEM-51c2";
const std::string kBriefMark = "PLANTED-BRIEF-7f3a";
const std::string kAnswerMark = "PLANTED-ANSWER-90de";
const std::string kToolTextMark = "PLANTED-TOOLTEXT-2b77";

int failures = 0;
void check(bool ok, const std::string& what) {
    if (!ok) {
        std::printf("FAIL %s\n", what.c_str());
        ++failures;
    }
}
std::string joined(const Strings& v) {
    std::string s;
    for (const auto& x : v) s += (s.empty() ? "" : ",") + x;
    return s;
}

Json without(const Json& j, const std::string& key) {
    JsonObject o = j.asObject();
    o.erase(key);
    return Json(std::move(o));
}

// One run: what the host declares, what it asks and which provider answers.
struct Run {
    std::string provider = "scripted-a";
    std::string model = "model-a";
    std::string effort = "low";
    PromptFormatDeclaration format{"song.plan", "2"};
    std::optional<BudgetLimits> budget;
    std::optional<double> temperature;
    StructuredRequest request;
    std::vector<StructuredRequest> later;
};

Run baseRun() {
    Run r;
    r.request.model = "model-a";
    r.request.system = "You plan songs. " + kSystemMark;
    r.request.turns = {{"user", "A slow waltz. " + kBriefMark}};
    r.request.maxTokens = 512;
    Json schema = Json::object();
    schema["type"] = Json("object");
    r.request.tools = {{"score_read", "Reads the score. " + kToolTextMark, schema}};
    r.request.outputSchema = schema;
    BudgetLimits l;
    l.maxRequests = 4;
    l.maxOutputTokens = 9000;
    l.maxCost = 0.5;
    r.budget = l;
    return r;
}

SessionAudit record(const Run& run) {
    StructuredResponse answer;
    answer.ok = true;
    answer.text = kAnswerMark;
    answer.model = run.model;
    answer.sentEffort = run.effort;
    answer.usage.inputTokens = 100;
    answer.usage.outputTokens = 20;
    answer.usage.reported = true;
    ScriptedModelProvider inner(run.provider, localCompatibleCapabilities(false), {answer});
    SessionAudit audit;
    audit.sessionId = "run";
    audit.promptFormat = run.format;
    audit.declaredBudget = run.budget;
    audit.declaredTemperature = run.temperature;
    RecordingProvider rec(inner, audit, false, PrivacyPolicy{});
    check(rec.send(run.request).ok, "the scripted provider answers");
    for (const auto& r : run.later) check(rec.send(r).ok, "the scripted provider answers a later request");
    return audit;
}

// ---- US1: what the audit file must hold ----
Strings setupProblems(const Json& audit) {
    Strings out;
    const Json& s = audit["run_setup"];
    if (!s.isObject()) return {"setup missing"};
    for (const char* f : kRunSetupFields)
        if (!s.contains(f)) out.push_back(std::string("field missing: ") + f);
    if (s.asObject().size() != std::size(kRunSetupFields)) out.push_back("a field outside kRunSetupFields");
    const std::string text = audit.dump();
    for (const auto& mark : {kSystemMark, kBriefMark, kAnswerMark, kToolTextMark})
        if (text.find(mark) != std::string::npos) out.push_back("text in the audit: " + mark);
    return out;
}

// ---- US2: one contract field changed at a time ----
struct Case {
    std::string name;
    std::function<void(Run&)> change;
    Strings reasons;  // empty: the pair must compare
};
std::vector<Case> cases() {
    return {
        {"same contract, another provider and other settings",
         [](Run& r) {
             r.provider = "scripted-b";
             r.model = "model-b";
             r.effort = "high";
             r.temperature = 0.7;
             r.request.model = "model-b";
             r.request.maxTokens = 2048;
         },
         {}},
        {"prompt format name", [](Run& r) { r.format.name = "song.other"; }, {"prompt_format"}},
        {"prompt format version", [](Run& r) { r.format.version = "3"; }, {"prompt_format"}},
        {"prompt format not declared", [](Run& r) { r.format = {}; }, {"prompt_format"}},
        {"system prompt", [](Run& r) { r.request.system += " Be brief."; }, {"system_hash"}},
        {"brief", [](Run& r) { r.request.turns[0].text += " In D minor."; }, {"brief_hash"}},
        {"one more tool", [](Run& r) { r.request.tools.push_back({"score_find", "Finds notes.", Json::object()}); }, {"tool_schema_hash"}},
        {"tool wording", [](Run& r) { r.request.tools[0].description = "Other words."; }, {"tool_schema_hash"}},
        {"output schema", [](Run& r) { r.request.outputSchema.reset(); }, {"output_schema_hash"}},
        {"requests cap", [](Run& r) { r.budget->maxRequests = 5; }, {"budget"}},
        {"input-token cap", [](Run& r) { r.budget->maxInputTokens = 1; }, {"budget"}},
        {"output-token cap", [](Run& r) { r.budget->maxOutputTokens = 1; }, {"budget"}},
        {"total-token cap", [](Run& r) { r.budget->maxTotalTokens = 1; }, {"budget"}},
        {"cost cap", [](Run& r) { r.budget->maxCost = 0.6; }, {"budget"}},
        {"time cap", [](Run& r) { r.budget->maxDurationMs = 1000; }, {"budget"}},
        {"budget not declared", [](Run& r) { r.budget.reset(); }, {"budget"}},
        {"follow-up turn of the same conversation",
         [](Run& r) {
             auto next = r.request;
             next.turns.push_back({"assistant", "Which key?"});
             next.turns.push_back({"user", "C major."});
             r.later = {next};
         },
         {}},
        {"a later request with another system prompt",
         [](Run& r) {
             auto next = r.request;
             next.system = "Another task.";
             r.later = {next};
         },
         {"contract_changed"}},
        {"a later request with another brief",
         [](Run& r) {
             auto next = r.request;
             next.turns[0].text = "A march.";
             r.later = {next};
         },
         {"contract_changed"}},
        {"a later request without the tools",
         [](Run& r) {
             auto next = r.request;
             next.tools.clear();
             r.later = {next};
         },
         {"contract_changed"}},
    };
}

using Comparer = std::function<AuditComparison(const SessionAudit&, const SessionAudit&)>;
Strings compareProblems(const Comparer& compare, const std::function<SessionAudit(const Run&)>& recorder) {
    Strings out;
    const SessionAudit base = recorder(baseRun());
    for (const Case& c : cases()) {
        Run other = baseRun();
        c.change(other);
        const SessionAudit b = recorder(other);
        for (const bool swapped : {false, true}) {
            const AuditComparison r = swapped ? compare(b, base) : compare(base, b);
            if (r.reasons != c.reasons || r.comparable != c.reasons.empty())
                out.push_back(c.name + ": expected [" + joined(c.reasons) + "], got [" + joined(r.reasons) + "]");
            if (r.runs.size() != (c.reasons.empty() ? 2u : 0u)) out.push_back(c.name + ": facts listed for a pair that does not compare, or missing");
            if (!r.mock) out.push_back(c.name + ": a scripted run is not labelled mock");
        }
    }
    return out;
}

int core() {
    const SessionAudit a = record(baseRun());
    const Json j = auditToJson(a);
    for (const auto& p : setupProblems(j)) check(false, "setup: " + p);
    const Json& s = j["run_setup"];
    check(s["prompt_format"]["name"].asString() == "song.plan" && s["prompt_format"]["version"].asString() == "2", "prompt format");
    check(s["tools"].size() == 1 && s["tools"].asArray()[0].asString() == "score_read", "tool names");
    check(s["budget"]["max_requests"].asInt() == 4 && s["budget"]["max_output_tokens"].asInt() == 9000 && s["budget"]["max_cost"].asDouble() == 0.5,
          "budget caps");
    check(s["model_requested"].asString() == "model-a" && s["effort"].asString() == "low" && s["max_output_tokens"].asInt() == 512, "settings sent");
    check(s["temperature"].isNull(), "no temperature is recorded as none");
    check(s["mock"].asBool() && s["provider_class"].asString() == "mock", "a scripted provider is recorded as mock");
    for (const char* f : {"system_hash", "brief_hash", "tool_schema_hash", "output_schema_hash", "contract_fingerprint"})
        check(s[f].asString().size() == 64, std::string(f) + " is a SHA-256");

    // round trip; a setup that was edited by hand is refused instead of trusted
    const auto back = auditFromJson(j);
    check(back.ok() && back.value().runSetup && auditToJson(back.value()) == j, "the setup reads back identically");
    Json edited = j;
    edited["run_setup"]["budget"]["max_requests"] = Json(99);
    check(!auditFromJson(edited).ok(), "a setup that does not match its fingerprint is refused");

    // an audit written before the run setup
    const Json old = without(j, "run_setup");
    const auto older = auditFromJson(old);
    check(older.ok() && !older.value().runSetup, "an older audit reads with the setup unknown");
    if (older.ok()) {
        check(auditToJson(older.value()) == old, "an older audit is written back unchanged");
        const auto c = compareAudits(a, older.value());
        check(!c.comparable && c.reasons == Strings{"setup_unknown"} && c.runs.size() == 0, "an older audit never compares");
    }

    // a request refused before the provider saw it is not a run setup
    {
        ScriptedModelProvider inner("scripted-a", localCompatibleCapabilities(false), {});
        SessionAudit pinned;
        pinned.modelSelection.selection = SelectionReason::Pinned;
        pinned.modelSelection.pinnedModel = "another-model";
        RecordingProvider rec(inner, pinned, false, PrivacyPolicy{});
        check(!rec.send(baseRun().request).ok && inner.calls() == 0 && !pinned.runSetup, "a refused request leaves the setup unknown");
    }

    for (const auto& p : compareProblems(compareAudits, record)) check(false, "compare: " + p);
    {
        Run b = baseRun();
        b.provider = "scripted-b";
        b.request.model = b.model = "model-b";
        const Json c = auditComparisonJson(compareAudits(a, record(b)));
        const Json& r = c["runs"].asArray()[1];
        check(r["provider"].asString() == "scripted-b" && r["models_served"].asArray()[0].asString() == "model-b" && r["calls"].asInt() == 1 &&
                  r["usage"]["input"].asInt() == 100 && r["outcome"].asString() == "answered" && r["accepted_score_hash"].isNull(),
              "the second run's facts are listed");
        const std::string text = c.dump();
        for (const auto& mark : {kSystemMark, kBriefMark, kAnswerMark, kToolTextMark, std::string("better"), std::string("winner")})
            check(text.find(mark) == std::string::npos, "no text and no ranking in the comparison: " + mark);
    }

    // ---- planted faults: each must be reported ----
    check(setupProblems(without(j, "run_setup")) == Strings{"setup missing"}, "planted S1 (setup not written) is caught");
    check(!compareProblems(
               [](const SessionAudit& x, const SessionAudit& y) {
                   SessionAudit x2 = x, y2 = y;
                   if (x2.runSetup && y2.runSetup) y2.runSetup->budget = x2.runSetup->budget = BudgetLimits{};
                   return compareAudits(x2, y2);
               },
               record)
               .empty(),
          "planted S2 (budget ignored) is caught");
    check(!compareProblems(compareAudits,
                           [](const Run& r) {
                               SessionAudit x = record(r);
                               x.runSetup->contractChanged = false;
                               return x;
                           })
               .empty(),
          "planted S3 (a changed contract not recorded) is caught");
    Json leaking = j;
    leaking["run_setup"]["brief_hash"] = Json("A slow waltz. " + kBriefMark);
    check(setupProblems(leaking) == Strings{"text in the audit: " + kBriefMark}, "planted S4 (brief text in the setup) is caught");
    return 0;
}

// ---- host ----
struct Exec {
    int exit = -1;
    std::string out;
};
std::string q(const fs::path& p) { return "\"" + p.string() + "\""; }
Exec run(const std::string& exe, const std::string& args, const fs::path& errFile) {
    Exec r;
    const std::string cmd = "\"" + exe + "\" " + args + " 2>" + q(errFile);
#ifdef _WIN32
    FILE* p = _popen(("\"" + cmd + "\"").c_str(), "r");
#else
    FILE* p = popen(cmd.c_str(), "r");
#endif
    if (!p) return r;
    char buf[4096];
    while (std::fgets(buf, sizeof buf, p)) r.out += buf;
#ifdef _WIN32
    r.exit = _pclose(p);
#else
    const int status = pclose(p);
    r.exit = WIFEXITED(status) ? WEXITSTATUS(status) : -1;
#endif
    return r;
}
std::string readFile(const fs::path& p) {
    std::ifstream f(p, std::ios::binary);
    return {std::istreambuf_iterator<char>(f), std::istreambuf_iterator<char>()};
}

int host(const std::string& exe, const fs::path& work) {
    std::error_code ec;
    fs::remove_all(work, ec);
    fs::create_directories(work, ec);
    const fs::path errFile = work / "stderr.txt";
    auto save = [&](const char* name, const Json& j) {
        std::ofstream f(work / name, std::ios::binary | std::ios::trunc);
        f << j.dump();
        return work / name;
    };
    Run other = baseRun();
    other.provider = "scripted-b";
    other.request.model = other.model = "model-b";
    Run capped = other;
    capped.budget->maxCost = 0.1;
    const Json aJson = auditToJson(record(baseRun()));
    const fs::path a = save("a.json", aJson), b = save("b.json", auditToJson(record(other))), c = save("capped.json", auditToJson(record(capped))),
                   old = save("old.json", without(aJson, "run_setup"));
    const std::string before = readFile(a);
    struct Want {
        std::string name;
        std::string args;
        int exit;
        std::string outcome, reasons, code;
    };
    const std::string cmd = "studio audit compare ";
    for (const Want& w : {Want{"one contract", cmd + q(a) + " " + q(b), 0, "comparable", "", ""},
                          Want{"other caps", cmd + q(a) + " " + q(c), 0, "not_comparable", "budget", ""},
                          Want{"no setup", cmd + q(old) + " " + q(b), 0, "not_comparable", "setup_unknown", ""},
                          Want{"one file", cmd + q(a), 2, "", "", "studio.usage.audit"},
                          Want{"missing file", cmd + q(a) + " " + q(work / "none.json"), 3, "", "", "studio.io.audit"}}) {
        const Exec r = run(exe, w.args + " --json", errFile);
        const auto env = Json::parse(r.out);
        check(env.ok() && r.exit == w.exit, "host " + w.name + ": exit " + std::to_string(r.exit) + ", expected " + std::to_string(w.exit));
        if (!env.ok()) continue;
        const Json& res = env.value()["result"];
        Strings reasons;
        if (res["reasons"].isArray())
            for (const auto& x : res["reasons"].asArray()) reasons.push_back(x.asString());
        check(res["outcome"].asString() == w.outcome && joined(reasons) == w.reasons && env.value()["error"]["code"].asString() == w.code,
              "host " + w.name + ": " + r.out.substr(0, 600));
        if (w.outcome == "comparable")
            check(res["runs"].size() == 2 && res["mock"].asBool() && env.value()["warnings"].dump().find("mock") != std::string::npos,
                  "host: both runs listed and labelled mock");
    }
    check(readFile(a) == before, "host: the audit file is only read");
    return 0;
}
}  // namespace

MG_TEST_MAIN_ARGS(run_setup_compare_check, int argc, char** argv) {
    const std::string which = argc > 1 ? argv[1] : "";
    int rc = 2;
    if (which == "core") rc = core();
    else if (which == "host" && argc > 3) rc = host(argv[2], argv[3]);
    else std::printf("usage: run_setup_compare_check core | host <midigenesis_studio_core> <work dir>\n");
    if (rc == 2) return 2;
    if (failures) {
        std::printf("run_setup_compare_check %s: %d FAIL\n", which.c_str(), failures);
        return 1;
    }
    std::printf("run_setup_compare_check %s: OK\n", which.c_str());
    return 0;
}
