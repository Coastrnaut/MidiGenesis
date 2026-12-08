// MCP mcp.stdio_interactive, converted to C++ by MG-968 (Round 7 HA; was mcp_interactive_check.py).
// MCP stdio interactivity: the server must answer each request while stdin stays open (as real MCP clients do). Sends
// initialize, then notifications/initialized and tools/list, and requires each reply within 15 s without closing stdin.
// Prints 'mcp_interactive: OK (<n> tools)' only then; 'FAIL: ...' and exit 1 otherwise. The server is driven as a
// process over stdio only (no product header or library, T1); the child is killed on every exit path.
// Usage: mg_core_tests mcp_interactive_check EXE [ROOT] [--program NAME]
//   --program NAME (test-only, mutation cases): NAME is passed as the child's first argument, so a runner program
//   (the planted mcp_buffering_standin) can stand in for the server.
// Assertion map: specs/968-mg-968-convert-pianoroll-journey-mcp/evidence/mcp_interactive_check.assertion-map.md
#include "json_canon.h"
#include "mg_test_main.h"
#include "subprocess.h"

#include <algorithm>
#include <cstdio>
#include <optional>
#include <string>
#include <vector>

namespace {

constexpr double kTimeoutSeconds = 15.0;

int fail(const char* id, const std::string& message) {
    std::printf("FAIL: %s [%s]\n", message.c_str(), id);
    std::fflush(stdout);
    return 1;
}

}  // namespace

MG_TEST_MAIN_ARGS(mcp_interactive_check, int argc, char** argv) {
    std::vector<std::string> args(argv + 1, argv + argc);
    std::vector<std::string> program;
    if (const auto it = std::find(args.begin(), args.end(), "--program"); it != args.end()) {
        if (it + 1 != args.end()) {
            program.push_back(*(it + 1));
            args.erase(it, it + 2);
        } else {
            args.erase(it);
        }
    }
    if (args.empty()) {
        std::printf("usage: mcp_interactive_check EXE [ROOT] [--program NAME]\n");
        return 2;
    }
    mgh::RunSpec spec;
    spec.program = args[0];
    spec.args = program;
    if (args.size() > 1) {
        spec.args.push_back("--root");
        spec.args.push_back(args[1]);
    }
    mgh::Session server(spec);
    if (!server.started()) {
        return fail("MIC-001", "the server did not start: " + args[0]);
    }
    server.writeLine("{\"jsonrpc\": \"2.0\", \"id\": 1, \"method\": \"initialize\", \"params\": {\"protocolVersion\": "
                     "\"2025-11-25\", \"capabilities\": {}, \"clientInfo\": {\"name\": \"check\", \"version\": \"1\"}}}");
    if (!server.readLine(kTimeoutSeconds)) {
        return fail("MIC-002", "no reply to initialize while stdin is open");
    }
    server.writeLine("{\"jsonrpc\": \"2.0\", \"method\": \"notifications/initialized\"}");
    server.writeLine("{\"jsonrpc\": \"2.0\", \"id\": 2, \"method\": \"tools/list\"}");
    const std::optional<std::string> listReply = server.readLine(kTimeoutSeconds);
    if (!listReply) {
        return fail("MIC-003", "no reply to tools/list while stdin is open");
    }
    mgh::JsonValue reply;
    try {
        reply = mgh::parseJson(*listReply);
    } catch (const mgh::JsonError& e) {
        return fail("MIC-004", std::string("tools/list reply is not JSON: ") + e.what());
    }
    const mgh::JsonValue* result = reply.find("result");
    const mgh::JsonValue* tools = result ? result->find("tools") : nullptr;
    const bool countable =
        tools && (tools->kind == mgh::JsonValue::Kind::Array || tools->kind == mgh::JsonValue::Kind::Object);
    if (!countable) {
        return fail("MIC-005", "tools/list reply has no result.tools: " + listReply->substr(0, 200));
    }
    const std::size_t n = tools->kind == mgh::JsonValue::Kind::Array ? tools->items.size() : tools->members.size();
    std::printf("mcp_interactive: OK (%zu tools)\n", n);
    std::fflush(stdout);
    return 0;
}
