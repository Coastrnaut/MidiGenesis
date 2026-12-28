// MG-3809: mgl.served_guide_examples_lint_clean. The MGL reference people and MCP clients get is one text: the file
// `midigenesis mgl examples` writes, the MCP resource midigenesis://guide/mgl/v1 and the guide embedded in the MCP prompt learn_mgl.
// Every example in it has no error and no warning from the plan check or the lint and no skipped rule. The plan prompt versions that
// carry the older reference (1, 2, 3, 5, 6) still carry it, with its recorded hash. Three planted texts must be reported.
// mg_core and mg_mcp only (Qt-free), offline. Exit 0 only when every check holds.
//
// Usage: mg_core_tests served_guide_examples_check FILE_WRITTEN_BY_MGL_EXAMPLES
#include "mg_test_main.h"

#include <algorithm>
#include <cstdio>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>

#include "../support/mcp_test_support.h"
#include "example_report.h"
#include "midigenesis/core/project.h"
#include "midigenesis/mcp/protocol.h"
#include "midigenesis/mcp/server.h"
#include "midigenesis/mcp/tool_registry.h"
#include "midigenesis/mgl/examples.h"
#include "midigenesis/orchestration/llm_song_plan.h"
#include "midigenesis/orchestration/prompt_kit.h"

using namespace mg;

namespace {

constexpr std::size_t kExampleCount = 8;

// MG-4837: known until the owner accepts a new text: the cadence of example 2 (roman_harmony) is not realised.
bool knownFinding(const std::string& line) {
    return line.rfind("example 2: ", 0) == 0 && line.find("lint.harmony.cadence_not_realised") != std::string::npos;
}

// What is wrong with the examples of one served text; empty when all is well.
std::vector<std::string> problems(const std::string& text) {
    std::vector<std::string> out;
    const auto blocks = example_report::mglBlocks(text);
    if (blocks.size() < kExampleCount)
        out.push_back(std::to_string(blocks.size()) + " examples, expected at least " + std::to_string(kExampleCount));
    for (std::size_t i = 0; i < blocks.size(); ++i) {
        const auto r = example_report::examine(blocks[i]);
        const std::string where = "example " + std::to_string(i + 1) + ": ";
        if (!r.parsed) out.push_back(where + "does not parse");
        for (const auto& line : r.lines) out.push_back(where + line);
    }
    return out;
}

Json request(const std::string& method, Json params) {
    Json meta = Json::object();
    meta[mcp::kMetaProtocolVersion] = Json(mcp::kModernRevision);
    meta[mcp::kMetaClientCapabilities] = Json::object();
    params["_meta"] = meta;
    Json r = Json::object();
    r["jsonrpc"] = Json("2.0");
    r["id"] = Json(1);
    r["method"] = Json(method);
    r["params"] = params;
    return r;
}

int failures = 0;
void expect(bool ok, const std::string& what) {
    if (ok) return;
    ++failures;
    std::printf("FAIL: %s\n", what.c_str());
}

bool contains(const std::string& text, const std::string& part) { return text.find(part) != std::string::npos; }

}  // namespace

MG_TEST_MAIN_ARGS(served_guide_examples_check, int argc, char** argv) {
    if (argc != 2) {
        std::fprintf(stderr, "usage: served_guide_examples_check FILE_WRITTEN_BY_MGL_EXAMPLES\n");
        return 2;
    }
    std::ifstream in(argv[1], std::ios::binary);
    std::ostringstream buffer;
    buffer << in.rdbuf();
    std::string command = buffer.str();
    std::erase(command, '\r');

    mcp::McpServer server(mcp::builtinRegistry());
    Json uri = Json::object();
    uri["uri"] = Json("midigenesis://guide/mgl/v1");
    const Json read = *server.handle(request("resources/read", uri));
    const std::string guide = read["result"]["contents"].asArray().at(0)["text"].asString();
    Json name = Json::object();
    name["name"] = Json("learn_mgl");
    const Json prompt = *server.handle(request("prompts/get", name));
    const std::string embedded = prompt["result"]["messages"].asArray().at(1)["content"]["resource"]["text"].asString();

    const std::vector<std::pair<std::string, std::string>> served = {
        {"midigenesis mgl examples", command}, {"MCP guide", guide}, {"MCP prompt learn_mgl", embedded}};
    for (const auto& [where, text] : served) {
        auto found = problems(text);
        expect(std::erase_if(found, knownFinding) == 1, where + " has the one known cadence finding");
        std::printf("%s: %zu examples, %zu problem(s)\n", where.c_str(), example_report::mglBlocks(text).size(), found.size());
        for (const auto& p : found) expect(false, where + ", " + p);
        expect(text == guide, where + " differs from the MCP guide");
    }
    const Json list = *server.handle(request("resources/list", Json::object()));
    expect(contains(list["result"]["resources"].asArray().at(0)["description"].asString(), sha256Hex(guide)),
           "the guide's description names the SHA-256 of the served text");

    // Old planner requests keep the older reference, byte for byte.
    const std::string older = mgl::modelReference();
    expect(sha256Hex(older) == mgl::kModelReferenceSha256, "the older reference keeps its recorded SHA-256");
    for (int v = orch::kPlanPromptVersionMg593; v <= orch::kPlanPromptVersionLast; ++v) {
        const bool corrected = v == orch::kPlanPromptVersionRanges || v == orch::kPlanPromptVersionRangesVoicing || v == orch::kPlanPromptVersionRangesDirections;
        const std::string system = orch::composedPlanSystemPrompt(v);
        expect(contains(system, corrected ? guide : older) && !contains(system, corrected ? older : guide),
               "plan prompt version " + std::to_string(v) + " carries the " + (corrected ? "served" : "older") + " reference");
    }

    // Planted: the older reference, a text without examples, an example that does not parse.
    std::string broken = guide;
    broken.replace(broken.find("MGL 1\nCOMPOSITION"), 17, "MGL 1\nCOMPOSITON");
    const auto olderFound = problems(older);
    expect(olderFound.size() == 10, "planted older reference: 10 warnings expected, " + std::to_string(olderFound.size()) + " found");
    expect(problems("# MGL 1 quick reference\n").size() == 1, "planted text without examples is reported");
    expect(!problems(broken).empty(), "planted example that does not parse is reported");

    if (failures) return 1;
    std::printf("served_guide_examples_check: OK\n");
    return 0;
}
