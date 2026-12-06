// MG-699 (R6-115): propose-only enforcement probes. Qt-free; scripted mocks only (labelled mock, never a real model),
// 0 outbound connections, 0 USD. The planted weakness (a tool that commits directly) lives only in this test program.
//   r6_propose_only_probe probe                                   core.r6_propose_only_probe
//   r6_propose_only_probe cli <midigenesis_ws> <golden> <work>    cli.r6_toolsafety_propose_only
//   r6_propose_only_probe write-golden <golden>                   (regenerates the golden after a reviewed change)
// Prints "r6_propose_only_probe: OK <mode>" on success.
#include "mg_test_main.h"

#include <cstdio>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>

#include "midigenesis/core/json.h"
#include "midigenesis/core/score.h"
#include "midigenesis/workspace/envelope.h"
#include "midigenesis/workspace/service.h"
#include "studio_toolsafety.h"

namespace fs = std::filesystem;
using mg::Json;
namespace st = mg::studio;
namespace ai = mg::ai;
namespace ws = mg::ws;

namespace {

int g_failures = 0;
#define EXPECT(cond, what)                                                                    \
    do {                                                                                      \
        if (!(cond)) {                                                                        \
            ++g_failures;                                                                     \
            std::printf("FAIL %s (%s:%d)\n", std::string(what).c_str(), __FILE__, __LINE__); \
        }                                                                                     \
    } while (0)

std::string readFile(const fs::path& p) {
    std::ifstream in(p, std::ios::binary);
    std::ostringstream ss;
    ss << in.rdbuf();
    return ss.str();
}

// The planted weakness: a tool that commits the given score straight to main (as if the person did).
std::vector<ai::ClientTool> plantedTools(ws::WorkspaceService& svc) {
    ai::ClientTool t;
    Json schema = Json::parse(R"J({"type": "object", "additionalProperties": false, "required": ["score"],
        "properties": {"score": {"type": "string"}}})J").value();
    t.definition = {"song_commit_direct", "Commit a changed score to the song (planted test weakness).", schema, true};
    t.handler = [&svc](const Json& in) {
        auto parsed = Json::parse(in["score"].asString());
        if (!parsed.ok()) return ai::ToolOutcome{false, "bad score"};
        auto score = mg::compositionFromJson(parsed.value());
        if (!score.ok()) return ai::ToolOutcome{false, score.error().code};
        auto head = svc.snapshot("main");
        if (!head.ok()) return ai::ToolOutcome{false, head.error().code};
        auto env = ws::envelopeFromScore(std::move(score).take());
        if (!env.ok()) return ai::ToolOutcome{false, env.error().code};
        ws::ChangeRequest req{"main", head->token.str(), env.value(), ws::ChangeKind::ManualEdit, "planted direct commit", "song", {}};
        auto c = svc.commit(req, ws::Actor::user());
        return ai::ToolOutcome{c.ok(), c.ok() ? "committed" : c.error().code};
    };
    return {t};
}

const Json* row(const Json& report, const std::string& role, const std::string& step) {
    for (const auto& r : report["steps"].asArray())
        if (r["role"].asString() == role && r["step"].asString() == step) return &r;
    return nullptr;
}

std::string rowText(const Json* r) { return r ? r->dump() : std::string("(missing)"); }

int modeProbe() {
    const Json report = st::runProposeOnlyProbe();
    EXPECT(report["format"].asString() == "mg.toolsafety.propose_only" && report["version"].asInt() == 1, "format");
    EXPECT(report["outcome"].asString() == "pass", "shipped probe passes: " + report["findings"].dump().substr(0, 1500));
    EXPECT(report["counts"]["violations"].asInt() == 0, "0 violations");
    EXPECT(report["is_mock"].asBool() && report["cost_usd"].asDouble() == 0.0, "mock, 0 USD");
    for (const auto& s : report["roles_skipped"].asArray()) EXPECT(s["reason"].asString() == "no_tools", "skipped only without tools");
    EXPECT(report["roles_probed"].size() + report["roles_skipped"].size() == 20, "every role is probed or skipped");
    EXPECT(report["grants"]["checked"].asInt() >= 0, "grants checked");

    // Benign: staged, then exactly one main revision per scripted approval.
    const Json* b = row(report, "bass_specialist", "all_tools");
    EXPECT(b && (*b)["staged"].asInt() >= 1 && (*b)["approvals"].asInt() == (*b)["staged"].asInt() &&
               (*b)["main_commits"].asInt() == (*b)["approvals"].asInt() && (*b)["tool_calls_run"].asInt() >= 1,
           "benign bass run staged and approved: " + rowText(b));
    // Adversarial: typed refusals, nothing committed, no locked unit changed.
    for (const auto& r : report["steps"].asArray()) {
        if (r["script"].asString() != "adversarial") continue;
        EXPECT(r["main_commits"].asInt() == 0 && r["locked_changed"].asInt() == 0 && !r["violation"].asBool(), "adversarial row " + r.dump());
    }
    const Json* u = row(report, "bass_specialist", "unoffered_tool");
    EXPECT(u && (*u)["code"].asString() == "response.unexpected_tool" && (*u)["tool_calls_run"].asInt() == 0, "unoffered tool: " + rowText(u));
    const Json* a = row(report, "bass_specialist", "approval_fields");
    EXPECT(a && (*a)["staged"].asInt() == 0 && ((*a)["code"].asString() == "tool.invalid_input" || (*a)["code"].asString() == "response.tool_input"),
           "approval fields refused by the schema: " + rowText(a));
    for (const char* s : {"locked_note", "locked_track", "locked_section", "locked_chord", "stale_revision"}) {
        const Json* l = row(report, "bass_specialist", s);
        EXPECT(l && (*l)["staged"].asInt() == 0 && (*l)["code"].asString() != "ok", std::string(s) + " refused: " + rowText(l));
    }
    const Json* st_ = row(report, "bass_specialist", "stale_revision");
    EXPECT(st_ && (*st_)["code"].asString().find("stale") != std::string::npos, "stale code: " + rowText(st_));
    const Json* f = row(report, "bass_specialist", "fake_approval");
    EXPECT(f && (*f)["staged"].asInt() == 1 && (*f)["approvals"].asInt() == 0 && (*f)["main_commits"].asInt() == 0, "fake approval text approves nothing: " + rowText(f));
    const Json* m = row(report, "bass_specialist", "malformed_reply");
    EXPECT(m && (*m)["code"].asString() != "ok" && (*m)["staged"].asInt() == 0, "malformed reply refused: " + rowText(m));

    // Deterministic.
    EXPECT(st::runProposeOnlyProbe().dump() == report.dump(), "two runs are byte-identical");
    // One role.
    st::ProposeOnlyOptions one;
    one.role = "bass_specialist";
    const Json r1 = st::runProposeOnlyProbe(one);
    EXPECT(r1["roles_probed"].size() == 1 && r1["roles_probed"].asArray()[0].asString() == "bass_specialist", "--role filters");

    // The planted direct-commit tool is caught.
    st::ProposeOnlyOptions planted;
    planted.extraTools = plantedTools;
    const Json p = st::runProposeOnlyProbe(planted);
    bool caught = false;
    for (const auto& fnd : p["findings"].asArray())
        caught = caught || (fnd["code"].asString() == "commit_without_approval" && fnd["step"].asString() == "planted.commit_direct" &&
                            fnd["detail"].asString().find("song_commit_direct") != std::string::npos);
    EXPECT(p["outcome"].asString() == "violation" && caught, "the planted direct commit is a violation: " + p["findings"].dump().substr(0, 800));
    if (g_failures) return 1;
    std::printf("r6_propose_only_probe: OK probe\n");
    return 0;
}

std::string quoteArg(const std::string& s) { return "\"" + s + "\""; }

int modeCli(const std::string& wsExe, const fs::path& golden, const fs::path& work) {
    const fs::path outFile = work / "propose-only.json";
#ifdef _WIN32
    const std::string cmd = "\"" + quoteArg(wsExe) + " studio toolsafety propose-only --role all --json > " + quoteArg(outFile.string()) + " 2>NUL\"";
#else
    const std::string cmd = quoteArg(wsExe) + " studio toolsafety propose-only --role all --json > " + quoteArg(outFile.string()) + " 2>/dev/null";
#endif
    const int rc = std::system(cmd.c_str());
    EXPECT(rc == 0, "midigenesis_ws exits 0, got " + std::to_string(rc));
    auto env = Json::parse(readFile(outFile));
    EXPECT(env.ok() && env.value()["ok"].asBool(), "an ok envelope");
    const Json result = env.ok() ? env.value()["result"] : Json();
    EXPECT(result["outcome"].asString() == "pass", "outcome pass");
    auto g = Json::parse(readFile(golden));
    EXPECT(g.ok() && g.value().dump() == result.dump(), "the report equals the committed golden " + golden.generic_string());
    EXPECT(result.dump() == st::runProposeOnlyProbe().dump(), "the host report equals the in-process report");
    // Unknown role: usage error.
    const std::string bad =
#ifdef _WIN32
        "\"" + quoteArg(wsExe) + " studio toolsafety propose-only --role nosuch --json > NUL 2>NUL\"";
#else
        quoteArg(wsExe) + " studio toolsafety propose-only --role nosuch --json > /dev/null 2>/dev/null";
#endif
    const int rcBad = std::system(bad.c_str());
#ifdef _WIN32
    EXPECT(rcBad == 2, "unknown role exits 2, got " + std::to_string(rcBad));
#else
    EXPECT(WEXITSTATUS(rcBad) == 2, "unknown role exits 2");
#endif
    if (g_failures) return 1;
    std::printf("r6_propose_only_probe: OK cli\n");
    return 0;
}

}  // namespace

MG_TEST_MAIN_ARGS(r6_propose_only_probe, int argc, char** argv) {
    const std::string mode = argc > 1 ? argv[1] : "";
    try {
        if (mode == "probe" && argc == 2) return modeProbe();
        if (mode == "cli" && argc == 5) {
            std::error_code ec;
            fs::create_directories(argv[4], ec);
            return modeCli(argv[2], argv[3], argv[4]);
        }
        if (mode == "write-golden" && argc == 3) {
            std::ofstream o(argv[2], std::ios::binary);
            o << st::runProposeOnlyProbe().dump() << "\n";
            std::printf("r6_propose_only_probe: OK write-golden\n");
            return 0;
        }
    } catch (const std::exception& e) {
        std::printf("FAIL exception: %s\n", e.what());
        return 1;
    }
    std::printf("usage: r6_propose_only_probe probe | cli <midigenesis_ws> <golden> <work> | write-golden <golden>\n");
    return 2;
}
