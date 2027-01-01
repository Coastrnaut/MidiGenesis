// MG-2724: the words of two kinds of hint, from the real command (`midigenesis mgl validate`) and the real MCP host (mgl.validate).
// engine: an engine name that isn't registered gives the nearest name, or the command that lists them (the exact words).
// header: a plan without a header and one with another version are told the header itself, `MGL 1`.
// Offline. Usage: mg_core_tests mgl_hint_text_check engine|header CLI MCP_EXE WORK_DIR; prints "mgl_hint_text_check: OK <mode>".
#include "mg_test_main.h"

#include <cstdio>
#include <filesystem>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>

#include "midigenesis/core/json.h"
#include "midigenesis/core/platform.h"

namespace {
namespace fs = std::filesystem;
using mg::Json;

struct Case {
    std::string name, plan, code, hint;
    bool whole;  // the hint is exactly `hint`; else it holds it
};

// The hint of the one finding with this code; "" and a message when there isn't exactly one.
std::string cliHint(const std::string& cli, const Case& c, const fs::path& work) {
    const fs::path file = work / (c.name + ".mgl");
    std::ofstream(file, std::ios::binary | std::ios::trunc) << c.plan;
    const auto r = mg::platform::runCommand(cli, {"mgl", "validate", file.string()}, {});
    std::istringstream in(r.err);
    std::string hint;
    int found = 0;
    for (std::string line; std::getline(in, line);) {
        if (line.find("error " + c.code + ":") == std::string::npos) continue;
        ++found;
        const auto from = line.find("(hint: "), to = line.rfind(')');
        if (from != std::string::npos && to != std::string::npos && to > from) hint = line.substr(from + 7, to - from - 7);
    }
    if (found != 1) std::fprintf(stderr, "%s: the command names %s %d times:\n%s\n", c.name.c_str(), c.code.c_str(), found, r.err.c_str());
    return found == 1 ? hint : std::string();
}

std::string mcpHint(const std::string& exe, const Case& c) {
    Json args = Json::object(), params = Json::object(), call = Json::object();
    args["source"] = Json(c.plan);
    params["name"] = Json("mgl.validate");
    params["arguments"] = args;
    call["jsonrpc"] = Json("2.0");
    call["id"] = Json(std::int64_t{2});
    call["method"] = Json("tools/call");
    call["params"] = params;
    mg::platform::CommandOptions opt;
    opt.stdinText =
        "{\"jsonrpc\":\"2.0\",\"id\":1,\"method\":\"initialize\",\"params\":{\"protocolVersion\":\"2025-06-18\",\"capabilities\":{},"
        "\"clientInfo\":{\"name\":\"mgl_hint_text_check\",\"version\":\"1\"}}}\n{\"jsonrpc\":\"2.0\",\"method\":\"notifications/initialized\"}\n" +
        call.dump() + "\n";
    const auto r = mg::platform::runCommand(exe, {}, opt);
    std::istringstream in(r.out);
    std::string hint;
    int found = 0;
    for (std::string line; std::getline(in, line);) {
        const auto j = Json::parse(line);
        if (!j.ok() || !j.value().isObject() || j.value()["id"].asInt() != 2) continue;
        const Json& list = j.value()["result"]["structuredContent"]["diagnostics"];
        if (!list.isArray()) continue;
        for (const auto& d : list.asArray())
            if (d["code"].asString() == c.code) {
                ++found;
                hint = d["hint"].asString();
            }
    }
    if (found != 1) std::fprintf(stderr, "%s: mgl.validate names %s %d times:\n%s\n%s\n", c.name.c_str(), c.code.c_str(), found, r.out.c_str(), r.err.c_str());
    return found == 1 ? hint : std::string();
}

int run(const std::string& mode, const std::string& cli, const std::string& mcp, const fs::path& work) {
    std::vector<Case> cases;
    if (mode == "engine") {
        const auto plan = [](const char* engine) { return std::string("MGL 1\nSECTION A 4 BARS\nTRACK T { ENGINE ") + engine + "; ROLE bass }\n"; };
        cases = {{"near_name", plan("bass_octav"), "mgl.sem.unknown_engine", "did you mean bass_octave?", true},
                 {"no_near_name", plan("zzzz_nothing"), "mgl.sem.unknown_engine", "list registered strategies with `midigenesis catalog`", true}};
    } else if (mode == "header") {
        cases = {{"no_header", "KEY C_MAJOR\nSECTION A 4 BARS\n", "mgl.parse.missing_header", "MGL 1", false},
                 {"other_version", "MGL 2\nKEY C_MAJOR\nSECTION A 4 BARS\n", "mgl.parse.unsupported_version", "MGL 1", false}};
    } else {
        std::fprintf(stderr, "unknown mode %s\n", mode.c_str());
        return 2;
    }
    fs::create_directories(work);
    int failures = 0;
    for (const Case& c : cases) {
        const std::string fromCli = cliHint(cli, c, work), fromMcp = mcpHint(mcp, c);
        std::printf("%s: command '%s', tool '%s'\n", c.name.c_str(), fromCli.c_str(), fromMcp.c_str());
        for (const std::string& hint : {fromCli, fromMcp})
            if (c.whole ? hint != c.hint : hint.find(c.hint) == std::string::npos) ++failures;
    }
    if (failures) {
        std::fprintf(stderr, "mgl_hint_text_check: %d wrong hint(s)\n", failures);
        return 1;
    }
    std::printf("mgl_hint_text_check: OK %s\n", mode.c_str());
    return 0;
}
}  // namespace

MG_TEST_MAIN_ARGS(mgl_hint_text_check, int argc, char** argv) {
    if (argc < 5) {
        std::fprintf(stderr, "usage: mgl_hint_text_check engine|header CLI MCP_EXE WORK_DIR\n");
        return 2;
    }
    return run(argv[1], argv[2], argv[3], argv[4]);
}
