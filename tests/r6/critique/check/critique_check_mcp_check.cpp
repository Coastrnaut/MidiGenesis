// MG-747 (R6-159) mcp.r6_critique_check: the read-only MCP tool evaluate.critique_support (client name
// evaluate_critique_support) through the real McpServer (tools/call) gives the same outcome, counts, statements,
// matches and marked text as the core guard for the faithful and planted fixtures; it is registered read-only; no
// in-app role tool set holds it; a call without critique text is refused by the schema. Qt-free (mg_mcp, mg_core).
// Usage: r6_critique_check_mcp_check <repo root>
#include "mg_test_main.h"

#include <cstdio>
#include <exception>
#include <string>

#include "midigenesis/core/project.h"
#include "midigenesis/mcp/protocol.h"
#include "midigenesis/mcp/server.h"
#include "midigenesis/mcp/tool_registry.h"
#include "midigenesis/orchestration/critique_check_guard.h"
#include "midigenesis/orchestration/role_tools.h"

using namespace mg;

namespace {

int failures = 0;
#define CHECK(cond)                                                                            \
    do {                                                                                       \
        if (!(cond)) {                                                                         \
            std::printf("r6_critique_check_mcp_check: FAIL %s (line %d)\n", #cond, __LINE__); \
            ++failures;                                                                        \
        }                                                                                      \
    } while (0)

int nextId = 1;
Json call(mcp::McpServer& s, const char* tool, Json arguments) {
    Json meta = Json::object();
    meta[mcp::kMetaProtocolVersion] = Json(mcp::kModernRevision);
    meta[mcp::kMetaClientCapabilities] = Json::object();
    Json params = Json::object();
    params["name"] = Json(tool);
    params["arguments"] = std::move(arguments);
    params["_meta"] = meta;
    Json msg = Json::object();
    msg["jsonrpc"] = Json("2.0");
    msg["id"] = Json(nextId++);
    msg["method"] = Json("tools/call");
    msg["params"] = std::move(params);
    auto r = s.handle(msg);
    return r ? *r : Json();
}

std::string lf(std::string s) {
    std::string o;
    for (char c : s)
        if (c != '\r') o += c;
    return o;
}

}  // namespace

MG_TEST_MAIN_ARGS(r6_critique_check_mcp_check, int argc, char** argv) {
    std::setvbuf(stdout, nullptr, _IONBF, 0);
    if (argc < 2) {
        std::printf("r6_critique_check_mcp_check: usage: r6_critique_check_mcp_check <repo root>\n");
        return 2;
    }
    const std::string dir = std::string(argv[1]) + "/tests/r6/critique/check/";
    mcp::ToolRegistry reg;
    try {
        reg = mcp::builtinRegistry();
    } catch (const std::exception& e) {
        std::printf("r6_critique_check_mcp_check: FAIL the built-in registry refused a tool: %s\n", e.what());
        return 1;
    }
    const mcp::ToolSpec* spec = reg.find("evaluate.critique_support");
    CHECK(spec != nullptr);
    if (spec) CHECK(spec->sideEffect == mcp::SideEffect::ReadOnly);
    // Only the independent critic's role tool set holds the tool (MG-2172, the separate reviewed decision within the
    // 20-tool cap; no benefit claimed until measured); no other role is offered it.
    for (const auto& set : orch::roleToolSets())
        for (const auto& name : orch::roleToolNames(set.role))
            if (set.role != "independent_critic") CHECK(name != "evaluate.critique_support" && name != "evaluate_critique_support");

    auto factsText = readText(dir + "facts.json");
    CHECK(factsText.ok());
    if (!factsText.ok()) return 1;
    auto facts = Json::parse(factsText.value());
    CHECK(facts.ok());
    if (!facts.ok()) return 1;
    const auto factSet = orch::critiqueFactSetFromJson(facts.value());

    mcp::McpServer server(mcp::builtinRegistry());
    for (const char* name : {"faithful.txt", "planted.txt"}) {
        auto t = readText(dir + name);
        CHECK(t.ok());
        if (!t.ok()) continue;
        const std::string text = lf(t.value());
        const Json core = orch::critiqueCheckJson(orch::checkCritique(text, factSet), text);
        Json args = Json::object();
        args["critique"] = Json(text);
        args["facts"] = facts.value();
        const Json r = call(server, "evaluate.critique_support", args);
        const Json& s = r["result"]["structuredContent"];
        CHECK(!r["result"]["isError"].asBool(false));
        for (const char* k : {"outcome", "counts", "statements", "matches", "marked", "schema"})
            CHECK(s[k].dump() == core[k].dump());
        CHECK(s["facts_source"].asString() == "file");
        std::printf("r6_critique_check_mcp_check: %s outcome %s counts %s\n", name, s["outcome"].asString().c_str(), s["counts"].dump().c_str());
    }
    // the planted fixture: one contradicted, one unsupported
    {
        auto t = readText(dir + "planted.txt");
        Json args = Json::object();
        args["critique"] = Json(lf(t.ok() ? t.value() : std::string()));
        args["facts"] = facts.value();
        const Json r = call(server, "evaluate.critique_support", args);  // kept: s refers into it
        const Json& s = r["result"]["structuredContent"];
        CHECK(s["outcome"].asString() == "unsupported_present");
        CHECK(s["counts"]["contradicted"].asInt() == 1 && s["counts"]["unsupported"].asInt() == 1);
    }
    // no critique text: refused by the input schema; nothing changes
    {
        Json args = Json::object();
        args["facts"] = facts.value();
        const Json r = call(server, "evaluate.critique_support", args);
        CHECK(r.contains("error") || r["result"]["isError"].asBool(false));
    }
    if (failures) {
        std::printf("r6_critique_check_mcp_check: %d failure(s)\n", failures);
        return 1;
    }
    std::printf("r6_critique_check_mcp_check: OK\n");
    return 0;
}
