// MG-1953 (AC-2) mcp.exit_on_closed_stdout: midigenesis_mcp must exit cleanly, with code 0, when its client closes the
// pipe it reads replies from. The server is started with its stdout read end closed by this check at once (harness
// RunSpec::closeStdout), sent one initialize request, and its input is kept OPEN, so only the failed reply write can end
// it. It must exit 0 within 15 s: a hang or a crash (for example SIGPIPE) fails. The planted case runs the MG-968
// stand-in in mode closed-stdout-hang (MG_MCP_STANDIN_MODE), which keeps running 25 s after the failed write.
// Prints 'mcp_closed_stdout: OK' only on success, 'FAIL: <reason> [MCS-nnn]' otherwise. A local stdio program only:
// no provider, no network; the child is killed on every exit path.
// Usage: mg_core_tests mcp_closed_stdout_check EXE [--program NAME]
#include "mg_test_main.h"
#include "subprocess.h"

#include <algorithm>
#include <cstdio>
#include <string>
#include <vector>

namespace {
constexpr double kExitBoundSeconds = 15.0;

int fail(const char* id, const std::string& message) {
    std::printf("FAIL: %s [%s]\n", message.c_str(), id);
    std::fflush(stdout);
    return 1;
}
}  // namespace

MG_TEST_MAIN_ARGS(mcp_closed_stdout_check, int argc, char** argv) {
    std::vector<std::string> args(argv + 1, argv + argc);
    std::vector<std::string> program;
    if (const auto it = std::find(args.begin(), args.end(), "--program"); it != args.end() && it + 1 != args.end()) {
        program.push_back(*(it + 1));
        args.erase(it, it + 2);
    }
    if (args.size() != 1) {
        std::printf("usage: mcp_closed_stdout_check EXE [--program NAME]\n");
        return 2;
    }
    mgh::RunSpec spec;
    spec.program = args[0];
    spec.args = program;
    spec.closeStdout = true;
    mgh::Session server(spec);
    if (!server.started()) return fail("MCS-001", "the server did not start: " + args[0]);
    // One request, input kept open: the reply cannot be written.
    if (!server.writeLine("{\"jsonrpc\": \"2.0\", \"id\": 1, \"method\": \"initialize\", \"params\": {\"protocolVersion\": "
                          "\"2025-11-25\", \"capabilities\": {}, \"clientInfo\": {\"name\": \"check\", \"version\": \"1\"}}}"))
        return fail("MCS-002", "the request could not be sent");
    const int code = server.wait(kExitBoundSeconds);
    if (server.timedOut()) return fail("MCS-003", "the server was still running 15 s after its stdout was closed (hang)");
    if (code != 0) return fail("MCS-004", "the server exited with code " + std::to_string(code) + " after its stdout was closed, not 0");
    std::printf("mcp_closed_stdout: OK (exit 0 with input still open)\n");
    return 0;
}
