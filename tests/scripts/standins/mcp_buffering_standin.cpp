// MG-968 (Round 7 HA): mcp_buffering_standin, a test-only planted MCP stdio server for the mutation cases of the
// converted MCP checks (mcp_interactive_check, mcp_end_to_end). Never registered as a test and never run by a CTest
// command line. MG_MCP_STANDIN_MODE selects the planted behaviour:
//   eof (default)    reads stdin to EOF, then answers every request (a server that buffers until stdin closes)
//   prompt           answers each request as it arrives (a well-behaved fake; baseline of the stand-in itself)
//   init-only        answers initialize at once, buffers every later request until EOF
//   bad-list         answers at once, but the tools/list result has no tools member
//   bad-json         answers at once, but the tools/list reply is not JSON
//   relay            runs the real server (MG_MCP_STANDIN_REAL, same arguments) and passes every line through
//   relay-error=T    as relay, but the reply to tools/call of tool T is a JSON-RPC error
//   relay-empty=T    as relay, but the reply to tools/call of tool T has an empty structuredContent
//   relay-badid=T    as relay, but the reply to tools/call of tool T carries another id
//   relay-nomthd     as relay, but export.midi returns 4 bytes without the MThd header (hash and size consistent)
//   relay-noxml      as relay, but export.musicxml returns an xml text without score-partwise
//   relay-exit=N     as relay, but exits with N after stdin closes
//   relay-hang       as relay, but keeps running 25 s after stdin closes
//   relay-noise      as relay, but prints one JSON-RPC notification on stdout after stdin closes
//   relay-write      as relay, but writes planted.txt into the folder named by --root after stdin closes
//   closed-stdout-hang  answers each request at once, but when a reply cannot be written (the client closed stdout)
//                    keeps running 25 s instead of exiting (MG-1953 planted case of mcp_closed_stdout_check)
// Usage: mg_core_tests mcp_buffering_standin [server arguments...]
#include "files.h"
#include "json_canon.h"
#include "mg_test_main.h"
#include "subprocess.h"

#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <filesystem>
#include <iostream>
#include <optional>
#include <string>
#include <thread>
#include <vector>

#ifdef _WIN32
#include <fcntl.h>
#include <io.h>
#else
#include <csignal>
#endif

namespace {

struct Request {
    bool hasId = false;
    std::string id;  // canonical JSON text of the id
    std::string method;
    std::string tool;  // params.name of tools/call
};

Request parseRequest(const std::string& line) {
    Request r;
    try {
        const mgh::JsonValue v = mgh::parseJson(line);
        if (const auto* id = v.find("id")) {
            r.hasId = true;
            r.id = mgh::canonical(*id);
        }
        if (const auto* m = v.find("method"); m && m->kind == mgh::JsonValue::Kind::String) {
            r.method = m->text;
        }
        if (const auto* p = v.find("params")) {
            if (const auto* n = p->find("name"); n && n->kind == mgh::JsonValue::Kind::String) {
                r.tool = n->text;
            }
        }
    } catch (const mgh::JsonError&) {
        r.hasId = false;
    }
    return r;
}

void emit(const std::string& line) {
    std::fwrite(line.data(), 1, line.size(), stdout);
    std::fputc('\n', stdout);
    std::fflush(stdout);
}

std::string fakeReply(const Request& r, bool badList, bool badJson) {
    if (r.method == "initialize") {
        return "{\"jsonrpc\":\"2.0\",\"id\":" + r.id +
               ",\"result\":{\"protocolVersion\":\"2025-11-25\",\"capabilities\":{\"tools\":{}},"
               "\"serverInfo\":{\"name\":\"mcp_buffering_standin\",\"version\":\"1\"}}}";
    }
    if (r.method == "tools/list") {
        if (badJson) {
            return "planted: not a JSON-RPC reply";
        }
        if (badList) {
            return "{\"jsonrpc\":\"2.0\",\"id\":" + r.id + ",\"result\":{}}";
        }
        return "{\"jsonrpc\":\"2.0\",\"id\":" + r.id +
               ",\"result\":{\"tools\":[{\"name\":\"standin.echo\",\"description\":\"planted\","
               "\"inputSchema\":{\"type\":\"object\"}}]}}";
    }
    return "{\"jsonrpc\":\"2.0\",\"id\":" + r.id + ",\"error\":{\"code\":-32601,\"message\":\"planted stand-in\"}}";
}

bool readLine(std::string& line) {
    if (!std::getline(std::cin, line)) {
        return false;
    }
    if (!line.empty() && line.back() == '\r') {
        line.pop_back();
    }
    return true;
}

// MG-1953: the planted server that does not notice a closed stdout (it keeps running after a failed write).
int closedStdoutHang() {
#ifndef _WIN32
    (void)std::signal(SIGPIPE, SIG_IGN);
#endif
    std::string line;
    while (readLine(line)) {
        const Request r = parseRequest(line);
        if (!r.hasId) {
            continue;
        }
        emit(fakeReply(r, false, false));
        if (std::ferror(stdout)) {
            std::this_thread::sleep_for(std::chrono::seconds(25));
            return 0;
        }
    }
    return 0;
}

int fakeServer(const std::string& mode) {
    const bool badList = mode == "bad-list";
    const bool badJson = mode == "bad-json";
    const bool promptAll = mode == "prompt" || badList || badJson;
    std::vector<Request> held;
    std::string line;
    while (readLine(line)) {
        const Request r = parseRequest(line);
        if (!r.hasId) {
            continue;
        }
        if (promptAll || (mode == "init-only" && r.method == "initialize")) {
            emit(fakeReply(r, badList, badJson));
        } else {
            held.push_back(r);
        }
    }
    for (const auto& r : held) {
        emit(fakeReply(r, badList, badJson));
    }
    return 0;
}

int relayServer(const std::vector<std::string>& args, const std::string& mode) {
    const char* real = std::getenv("MG_MCP_STANDIN_REAL");
    if (!real || !*real) {
        std::fprintf(stderr, "mcp_buffering_standin: MG_MCP_STANDIN_REAL is not set\n");
        return 2;
    }
    std::string kind = mode;
    std::string target;
    if (const auto eq = mode.find('='); eq != std::string::npos) {
        kind = mode.substr(0, eq);
        target = mode.substr(eq + 1);
    }
    if (kind == "relay-nomthd") {
        target = "export.midi";
    } else if (kind == "relay-noxml") {
        target = "export.musicxml";
    }
    mgh::RunSpec spec;
    spec.program = real;
    spec.args = args;
    mgh::Session server(spec);
    if (!server.started()) {
        std::fprintf(stderr, "mcp_buffering_standin: the real server did not start\n");
        return 3;
    }
    std::string line;
    while (readLine(line)) {
        const Request r = parseRequest(line);
        server.writeLine(line);
        if (!r.hasId) {
            continue;
        }
        const auto reply = server.readLine(60.0);
        if (!reply) {
            break;
        }
        const bool hit = !target.empty() && r.method == "tools/call" && r.tool == target;
        if (!hit) {
            emit(*reply);
        } else if (kind == "relay-error") {
            emit("{\"jsonrpc\":\"2.0\",\"id\":" + r.id + ",\"error\":{\"code\":-32603,\"message\":\"planted error\"}}");
        } else if (kind == "relay-empty") {
            emit("{\"jsonrpc\":\"2.0\",\"id\":" + r.id +
                 ",\"result\":{\"content\":[],\"structuredContent\":{},\"isError\":false}}");
        } else if (kind == "relay-badid") {
            emit("{\"jsonrpc\":\"2.0\",\"id\":987654,\"result\":{\"content\":[],\"structuredContent\":{},"
                 "\"isError\":false}}");
        } else if (kind == "relay-nomthd") {
            emit("{\"jsonrpc\":\"2.0\",\"id\":" + r.id +
                 ",\"result\":{\"content\":[],\"structuredContent\":{\"base64\":\"Tk9QRQ==\",\"bytes\":4,\"sha256\":\"" +
                 mgh::sha256Hex("NOPE") + "\",\"provenance\":{\"written_to_disk\":false}},\"isError\":false}}");
        } else if (kind == "relay-noxml") {
            emit("{\"jsonrpc\":\"2.0\",\"id\":" + r.id +
                 ",\"result\":{\"content\":[],\"structuredContent\":{\"xml\":\"<planted/>\"},\"isError\":false}}");
        } else {
            emit(*reply);
        }
    }
    server.closeStdin();
    const int code = server.wait(30.0);
    const std::string rest = server.stdoutRest();
    if (!rest.empty()) {
        std::fwrite(rest.data(), 1, rest.size(), stdout);
        std::fflush(stdout);
    }
    if (kind == "relay-noise") {
        emit("{\"jsonrpc\":\"2.0\",\"method\":\"notifications/planted\"}");
    } else if (kind == "relay-write") {
        for (std::size_t i = 0; i + 1 < args.size(); ++i) {
            if (args[i] == "--root") {
                const std::string& root = args[i + 1];
                mgh::writeBytes(std::filesystem::path(std::u8string(root.begin(), root.end())) / "planted.txt",
                                "planted\n");
            }
        }
    } else if (kind == "relay-hang") {
        std::this_thread::sleep_for(std::chrono::seconds(25));
    } else if (kind == "relay-exit") {
        return std::atoi(target.c_str());
    }
    return code;
}

}  // namespace

MG_TEST_MAIN_ARGS(mcp_buffering_standin, int argc, char** argv) {
#ifdef _WIN32
    _setmode(_fileno(stdout), _O_BINARY);
#endif
    const std::vector<std::string> args(argv + 1, argv + argc);
    const char* env = std::getenv("MG_MCP_STANDIN_MODE");
    const std::string mode = env ? env : "eof";
    if (mode.rfind("relay", 0) == 0) {
        return relayServer(args, mode);
    }
    if (mode == "closed-stdout-hang") {
        return closedStdoutHang();
    }
    return fakeServer(mode);
}
