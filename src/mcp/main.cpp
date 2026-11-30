// midigenesis_mcp (MG-184): MCP server over stdio. Reads newline-delimited JSON-RPC messages from stdin, writes only
// protocol messages to stdout (one per line, flushed), logs to stderr, exits when stdin reaches end-of-file. No sockets,
// no listener, no child processes, no shell. Protocol pin and client recipes: docs/mcp/protocol.md.
#include <cstdio>
#include <cstring>
#include <filesystem>
#include <memory>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

#ifdef _WIN32
#include <fcntl.h>
#include <io.h>
#else
#include <unistd.h>
#endif

#include "midigenesis/mcp/protocol.h"
#include "midigenesis/mcp/server.h"
#include "midigenesis/mcp/tool_registry.h"
#include "midigenesis/mcp/workspace.h"

namespace {

const char* levelName(mg::mcp::LogLevel l) {
    switch (l) {
        case mg::mcp::LogLevel::Error: return "error";
        case mg::mcp::LogLevel::Warning: return "warning";
        case mg::mcp::LogLevel::Info: return "info";
        case mg::mcp::LogLevel::Debug: return "debug";
    }
    return "info";
}

void logLine(mg::mcp::LogLevel level, const std::string& text) {
    std::fprintf(stderr, "midigenesis_mcp %s: %s\n", levelName(level), text.c_str());
    std::fflush(stderr);
}

void usage() {
    std::fprintf(stderr,
                 "usage: midigenesis_mcp [--verbose|--quiet] [--root DIR]... [--grant candidate.write] [--grant export.render]\n"
                 "       midigenesis_mcp --version\n"
                 "MCP stdio server (revisions 2026-07-28 and 2025-11-25). Reads JSON-RPC from stdin, writes responses to\n"
                 "stdout, logs to stderr, exits at end of input.\n");
}

// Writes one protocol message. Returns false when the client closed stdout.
bool writeMessage(const std::string& line) {
    if (std::fwrite(line.data(), 1, line.size(), stdout) != line.size()) return false;
    if (std::fputc('\n', stdout) == EOF) return false;
    return std::fflush(stdout) == 0;
}

}  // namespace

int main(int argc, char** argv) {
    namespace mcp = mg::mcp;
    mcp::ServerOptions options;
    options.log = logLine;
    options.logLevel = mcp::LogLevel::Info;  // executable default: startup/shutdown lines; --verbose adds per-message lines
    mcp::WorkspaceConfig workspaceConfig;
    for (int i = 1; i < argc; ++i) {
        const std::string a = argv[i];
        if (a == "--version") {
            std::printf("midigenesis_mcp %s (MCP %s, %s)\n", mcp::serverVersion().c_str(), mcp::kModernRevision, mcp::kLegacyRevision);
            return 0;
        } else if (a == "--help" || a == "-h") {
            usage();
            return 0;
        } else if (a == "--verbose" || a == "-v") {
            options.logLevel = mcp::LogLevel::Debug;
        } else if (a == "--quiet") {
            options.logLevel = mcp::LogLevel::Error;
        } else if (a == "--root" && i + 1 < argc) {
            workspaceConfig.roots.emplace_back(std::filesystem::path(argv[++i]));
        } else if (a == "--grant" && i + 1 < argc) {
            const std::string cap = argv[++i];
            // MG-196: only launch-grantable capabilities (candidate.write, export.render); project.mutate and anything else
            // (including any shell, file, network or credential name, which the closed set never contains) is a usage error.
            if (!options.permissions.grantFromLaunch(cap).ok()) {
                std::fprintf(stderr, "midigenesis_mcp: --grant accepts candidate.write or export.render (got '%.64s')\n", cap.c_str());
                usage();
                return 2;
            }
        } else {
            std::fprintf(stderr, "midigenesis_mcp: unknown argument '%.64s'\n", a.c_str());
            usage();
            return 2;
        }
    }
#ifdef _WIN32
    (void)_setmode(_fileno(stdin), _O_BINARY);
    (void)_setmode(_fileno(stdout), _O_BINARY);
#endif
    auto workspace = mcp::WorkspaceSessions::create(workspaceConfig);
    if (!workspace.ok()) {
        std::fprintf(stderr, "midigenesis_mcp: invalid --root: %s\n", workspace.error().message.c_str());
        return 2;
    }
    std::unique_ptr<mcp::WorkspaceSessions> sessions = std::move(workspace).take();
    options.workspace = sessions.get();
    auto say = [&](mcp::LogLevel level, const std::string& text) {
        if (static_cast<int>(level) <= static_cast<int>(options.logLevel)) logLine(level, text);
    };
    mcp::McpServer server(mcp::builtinRegistry(), options);
    say(mcp::LogLevel::Info, "ready (stdio; " + std::to_string(server.registry().size()) + " tools, " + std::to_string(sessions->roots().size()) + " workspace roots)");
    std::string granted;
    for (const auto& c : server.permissions().grants()) granted += (granted.empty() ? "" : " ") + c;
    say(mcp::LogLevel::Info, "granted capabilities: " + granted);

    std::string line;
    bool overflow = false;
    char buf[65536];
    for (;;) {
        // Read whatever is available: fread() on a pipe would wait for a full buffer (or EOF), so an interactive
        // client that keeps stdin open would never get a reply.
#ifdef _WIN32
        const int got = _read(_fileno(stdin), buf, static_cast<unsigned>(sizeof buf));
#else
        const auto got = ::read(0, buf, sizeof buf);
#endif
        if (got <= 0) break;
        const std::size_t n = static_cast<std::size_t>(got);
        for (std::size_t i = 0; i < n; ++i) {
            const char c = buf[i];
            if (c != '\n') {
                if (!overflow) {
                    if (line.size() > mcp::kMaxMessageBytes) {
                        overflow = true;
                        line.clear();
                    } else {
                        line.push_back(c);
                    }
                }
                continue;
            }
            std::optional<std::string> reply;
            if (overflow) {
                reply = mcp::errorResponse(mg::Json(), mcp::ProtocolError{mcp::code::ParseError, "Parse error: message exceeds 1 MiB", mg::Json()}).dump();
                say(mcp::LogLevel::Warning, "refused message larger than 1 MiB");
            } else if (!(line.empty() || line == "\r")) {
                reply = server.handleLine(line);
            }
            overflow = false;
            line.clear();
            if (reply && !writeMessage(*reply)) {
                say(mcp::LogLevel::Info, "stdout closed; exiting");
                return 0;
            }
        }
    }
    if (!line.empty() && line != "\r") {  // final message without a trailing newline
        auto reply = server.handleLine(line);
        if (reply) (void)writeMessage(*reply);
    }
    say(mcp::LogLevel::Info, "end of input after " + std::to_string(server.requestsHandled()) + " requests; exiting");
    return 0;
}
