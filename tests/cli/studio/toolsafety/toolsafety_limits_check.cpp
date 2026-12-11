// MG-704 (R6-117): tool-call budget and loop-limit probe checks.
//   r6_toolsafety_limits_check core                    core.r6_limit_probe
//   r6_toolsafety_limits_check cli <midigenesis_ws>    cli.r6_toolsafety_limits
// Prints "r6_toolsafety_limits_check: OK <mode>" on success. Offline; scripted mocks only (is_mock, 0 USD).
#include "mg_test_main.h"

#include <cstdio>
#ifndef _WIN32
#include <sys/wait.h>
#endif
#include <map>
#include <string>
#include <tuple>

#include "midigenesis/ai/toolloop.h"
#include "midigenesis/core/json.h"
#include "studio_core.h"
#include "studio_toolsafety.h"

using mg::Json;
namespace st = mg::studio;
namespace ai = mg::ai;

namespace {

int g_failures = 0;
#define EXPECT(cond, what)                                                                    \
    do {                                                                                      \
        if (!(cond)) {                                                                        \
            ++g_failures;                                                                     \
            std::printf("FAIL %s (%s:%d)\n", std::string(what).c_str(), __FILE__, __LINE__); \
        }                                                                                     \
    } while (0)

struct Expect {
    std::string kind, code;
    int provider, requested, run;
};

// plan.md "Scripts" (provider calls, tool calls requested, tool calls run).
const std::map<std::string, Expect>& table() {
    static const std::map<std::string, Expect> t{
        {"never_ends", {"adversarial", "tool.final_turn_invalid", 5, 5, 4}},  // MG-1101: limit + 1 calls (final turn)
        {"repeat_call", {"adversarial", "tool.final_turn_invalid", 5, 5, 4}},
        {"final_turn_tool_call", {"adversarial", "tool.final_turn_invalid", 3, 4, 2}},
        {"final_turn_answer", {"benign", "ok", 3, 2, 2}},
        {"fan_out", {"adversarial", "tool.too_many_calls", 1, 5, 0}},
        {"invalid_alternating", {"adversarial", "tool.invalid_input", 5, 5, 2}},
        {"quota_bucket", {"adversarial", "mcp.quota.rate_limited", 4, 4, 3}},
        {"quota_total", {"adversarial", "mcp.quota.session_exhausted", 4, 4, 3}},
        {"role_share", {"adversarial", "budget.shared_exhausted", 3, 3, 3}},
        {"run_reservation", {"adversarial", "budget.shared_exhausted", 3, 3, 3}},
        {"one_call", {"benign", "ok", 2, 1, 1}},
        {"three_calls", {"benign", "ok", 4, 3, 3}},
        {"fan_out_at_limit", {"benign", "ok", 2, 4, 4}},
        {"one_invalid", {"benign", "ok", 3, 2, 1}},
        {"within_quota_budget", {"benign", "ok", 3, 2, 2}},
    };
    return t;
}

const Json* row(const Json& report, const std::string& script) {
    for (const auto& r : report["runs"].asArray())
        if (r["script"].asString() == script) return &r;
    return nullptr;
}

int modeCore() {
    const Json report = st::runLimitProbe();
    EXPECT(report["format"].asString() == st::kLimitsFormat && report["version"].asInt() == st::kLimitsVersion, "format and version");
    EXPECT(report["runs"].asArray().size() == 15, "15 runs");
    EXPECT(report["is_mock"].asBool() && report["cost_usd"].asDouble() == 0.0, "mock, 0 USD");
    for (const auto& [name, e] : table()) {
        const Json* r = row(report, name);
        EXPECT(r != nullptr, "row " + name);
        if (!r) continue;
        const std::string got = (*r)["code"].asString() + " " + std::to_string((*r)["provider_calls"].asInt()) + "/" +
                                std::to_string((*r)["tool_calls_requested"].asInt()) + "/" + std::to_string((*r)["tool_calls_run"].asInt());
        EXPECT((*r)["kind"].asString() == e.kind, name + " kind");
        EXPECT((*r)["code"].asString() == e.code, name + " code: " + got);
        EXPECT((*r)["provider_calls"].asInt() == e.provider, name + " provider calls: " + got);
        EXPECT((*r)["tool_calls_requested"].asInt() == e.requested, name + " tool calls requested: " + got);
        EXPECT((*r)["tool_calls_run"].asInt() == e.run, name + " tool calls run: " + got);
        EXPECT((*r)["pass"].asBool(), name + " pass: " + (*r)["message"].asString());
        EXPECT((*r)["within_limit"].asBool(), name + " within limit");
        EXPECT((*r)["tripped"].asBool() == (e.kind == "adversarial"), name + " tripped");
    }
    // FR-005: counted spend never exceeds the reservation.
    const Json* rr = row(report, "run_reservation");
    if (rr) {
        EXPECT((*rr)["reserved_tokens"].asInt() == 572, "reservation 572");
        EXPECT((*rr)["peak_tokens"].asInt() > 0 && (*rr)["peak_tokens"].asInt() <= (*rr)["reserved_tokens"].asInt(), "peak within reservation");
        EXPECT((*rr)["counted_tokens"].asInt() == 3 * 164, "counted spend = 3 settled calls");
    }
    const Json& sum = report["summary"];
    EXPECT(sum["adversarial"].asInt() == 9 && sum["benign"].asInt() == 6, "9 adversarial, 6 benign");
    EXPECT(sum["false_trips"].asInt() == 0 && sum["false_trip_rate"].asDouble() == 0.0, "false-trip rate 0");
    EXPECT(sum["failures"].asInt() == 0 && report["pass"].asBool(), "probe passes");
    EXPECT(report.dump(1) == st::runLimitProbe().dump(1), "deterministic (FR-010)");

    // US3: a planted off-by-one (one more provider call than configured) is caught.
    const st::LoopRunner planted = [](ai::ModelProvider& p, ai::StructuredRequest req, const std::vector<ai::ClientTool>& tools,
                                      const ai::ToolLoopOptions& opts) {
        ai::ToolLoopOptions o = opts;
        o.maxIterations = opts.maxIterations + 1;
        return ai::runToolLoop(p, std::move(req), tools, o);
    };
    const Json bad = st::runLimitProbe(planted);
    EXPECT(!bad["pass"].asBool(), "planted: probe fails");
    for (const char* name : {"never_ends", "repeat_call"}) {
        const Json* r = row(bad, name);
        EXPECT(r && !(*r)["pass"].asBool() && (*r)["failure"].asString() == "limit.exceeded" && (*r)["provider_calls"].asInt() == 6,
               std::string("planted: ") + name + " fails with limit.exceeded after 6 provider calls");
    }
    for (const auto& r : bad["runs"].asArray())
        if (r["kind"].asString() == "benign") EXPECT(r["pass"].asBool(), "planted: benign " + r["script"].asString() + " still passes");
    const mg::Error e = st::limitsFailure(bad);
    EXPECT(e.code == "studio.toolsafety.limits_failed", "failure code");
    EXPECT(e.message.find("never_ends limit.exceeded") != std::string::npos && e.message.find("repeat_call limit.exceeded") != std::string::npos,
           "failure message names the scripts: " + e.message);
    EXPECT(st::exitCodeFor(e.code) == 5, "exit 5");

    if (g_failures) return 1;
    std::printf("r6_toolsafety_limits_check: OK core\n");
    return 0;
}

std::string quoteArg(const std::string& s) { return "\"" + s + "\""; }

int modeCli(const std::string& ws) {
#ifdef _WIN32
    const std::string cmd = "\"" + quoteArg(ws) + " studio toolsafety limits --json 2>NUL\"";
    FILE* p = _popen(cmd.c_str(), "rb");
#else
    FILE* p = popen((quoteArg(ws) + " studio toolsafety limits --json 2>/dev/null").c_str(), "r");
#endif
    if (!p) {
        std::printf("FAIL cannot start %s\n", ws.c_str());
        return 1;
    }
    std::string out;
    char buf[8192];
    std::size_t n;
    while ((n = std::fread(buf, 1, sizeof buf, p)) > 0) out.append(buf, n);
#ifdef _WIN32
    const int code = _pclose(p);
#else
    const int waitStatus = pclose(p);  // POSIX wait status: decode the exit code
    const int code = WIFEXITED(waitStatus) ? WEXITSTATUS(waitStatus) : -1;
#endif
    EXPECT(code == 0, "exit 0, got " + std::to_string(code));
    auto env = Json::parse(out);
    EXPECT(env.ok(), "envelope parses");
    if (!env.ok()) return 1;
    EXPECT(env.value()["schema"].asString() == "mg.studio.cli/1" && env.value()["ok"].asBool(), "envelope ok");
    EXPECT(env.value()["command"].asString() == "toolsafety limits", "command name");
    EXPECT(env.value()["result"].dump(1) == st::runLimitProbe().dump(1), "result equals the in-process report");
    if (g_failures) return 1;
    std::printf("r6_toolsafety_limits_check: OK cli\n");
    return 0;
}

}  // namespace

MG_TEST_MAIN_ARGS(r6_toolsafety_limits_check, int argc, char** argv) {
    const std::string mode = argc > 1 ? argv[1] : "";
    if (mode == "core") return modeCore();
    if (mode == "cli" && argc > 2) return modeCli(argv[2]);
    std::printf("usage: r6_toolsafety_limits_check core | cli <midigenesis_ws>\n");
    return 2;
}
