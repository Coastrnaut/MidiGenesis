// midigenesis_mcp (MG-184): MCP server over stdio. Reads newline-delimited JSON-RPC messages from stdin, writes only
// protocol messages to stdout (one per line, flushed), logs to stderr, exits when stdin reaches end-of-file. No sockets,
// no listener, no child processes, no shell. Protocol pin and client recipes: docs/mcp/README.md.
#include <cstdint>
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
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#else
#include <csignal>
#include <unistd.h>
#endif
#if defined(__APPLE__)
#include <mach-o/dyld.h>
#endif

#include "midigenesis/mcp/catalog.h"
#include "midigenesis/mcp/host_config.h"
#include "midigenesis/mcp/protocol.h"
#include "midigenesis/mcp/server.h"
#include "midigenesis/mcp/tool_registry.h"
#include "midigenesis/core/help_request.h"
#include "midigenesis/core/platform.h"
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

void usage(std::FILE* to = stderr) {
    std::fprintf(to,
                 "usage: midigenesis_mcp [--verbose|--quiet] [--root DIR]... [--memory-root DIR] [--grant candidate.write] [--grant export.render]\n"
                 "       midigenesis_mcp --print-config claude-code|mcp-json|claude-desktop|all [--name NAME] [--exe PATH]\n"
                 "                       [--scope local|project|user] [--root DIR]... [--grant CAP]...\n"
                 "       midigenesis_mcp --print-catalog\n"
                 "       midigenesis_mcp --version\n"
                 "MCP stdio server (revisions 2026-07-28 and 2025-11-25). Reads JSON-RPC from stdin, writes responses to\n"
                 "stdout, logs to stderr, exits at end of input.\n");
}

// Absolute path of the running executable (MG-198 default for --print-config --exe).
std::string selfPath(const char* argv0) {
#ifdef _WIN32
    wchar_t buf[4096];
    const DWORD n = GetModuleFileNameW(nullptr, buf, static_cast<DWORD>(sizeof buf / sizeof buf[0]));
    if (n > 0 && n < sizeof buf / sizeof buf[0]) {
        const auto u8 = std::filesystem::path(std::wstring(buf, n)).u8string();
        return std::string(u8.begin(), u8.end());
    }
#elif defined(__linux__)
    {
        // MG-991: the kernel's record of the running image; argv[0] may be relative or a PATH lookup.
        std::error_code linkEc;
        const auto exe = std::filesystem::read_symlink("/proc/self/exe", linkEc);
        if (!linkEc && exe.is_absolute()) return exe.string();
    }
#elif defined(__APPLE__)
    {
        // MAC-RUN-005: dyld's record of the running image, resolved (it may contain links or "..").
        std::uint32_t size = 0;
        _NSGetExecutablePath(nullptr, &size);
        std::string image(size, '\0');
        if (size > 0 && _NSGetExecutablePath(image.data(), &size) == 0) {
            std::error_code exeEc;
            const auto exe = std::filesystem::canonical(std::filesystem::path(image.c_str()), exeEc);
            if (!exeEc && exe.is_absolute()) return exe.string();
        }
    }
#endif
    std::error_code ec;
    const auto abs = std::filesystem::absolute(std::filesystem::path(argv0 ? argv0 : ""), ec);
    return ec ? std::string() : abs.string();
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
    std::vector<std::string> words(argv + 1, argv + argc);
    if (mg::takeHelp(words, 0)) {  // MG-4144: before a folder, a permission or the input is looked at
        usage(stdout);
        return 0;
    }
    mcp::ServerOptions options;
    options.log = logLine;
    options.logLevel = mcp::LogLevel::Info;  // executable default: startup/shutdown lines; --verbose adds per-message lines
    mcp::WorkspaceConfig workspaceConfig;
    // MG-198: --print-config prints host configuration and exits; it never serves and never writes a file.
    std::optional<std::string> printConfig;
    mcp::HostConfigRequest hostRequest;
    bool hostOnlyOption = false;
    std::string memoryRoot;
    for (int i = 1; i < argc; ++i) {
        const std::string a = argv[i];
        if (a == "--version") {
            std::printf("midigenesis_mcp %s (MCP %s, %s)\n", mcp::serverVersion().c_str(), mcp::kModernRevision, mcp::kLegacyRevision);
            return 0;
        } else if (a == "--print-catalog") {  // MG-200: the generated tool catalog (tests/resources/generated/mcp/tool-catalog.md)
            const std::string md = mcp::toolCatalogMarkdown(mcp::toolCatalog(mcp::builtinRegistry()));
            std::fputs(md.c_str(), stdout);
            return std::fflush(stdout) == 0 ? 0 : 1;
        } else if (a == "--verbose" || a == "-v") {
            options.logLevel = mcp::LogLevel::Debug;
        } else if (a == "--quiet") {
            options.logLevel = mcp::LogLevel::Error;
        } else if (a == "--root" && i + 1 < argc) {
            hostRequest.roots.emplace_back(argv[i + 1]);
            workspaceConfig.roots.emplace_back(std::filesystem::path(argv[++i]));
        } else if (a == "--memory-root" && i + 1 < argc) {  // MG-3609: the title memory memory.check reads (else MG_ROOT)
            memoryRoot = argv[++i];
        } else if (a == "--print-config" && i + 1 < argc) {
            printConfig = argv[++i];
        } else if ((a == "--name" || a == "--exe" || a == "--scope") && i + 1 < argc) {
            hostOnlyOption = true;
            const std::string v = argv[++i];
            if (a == "--name") hostRequest.name = v;
            else if (a == "--exe") hostRequest.exe = v;
            else {
                auto scope = mcp::parseHostScope(v);
                if (!scope.ok()) {
                    std::fprintf(stderr, "midigenesis_mcp: %s: %s\n", scope.error().code.c_str(), scope.error().message.c_str());
                    return 2;
                }
                hostRequest.scope = scope.value();
            }
        } else if (a == "--grant" && i + 1 < argc) {
            const std::string cap = argv[++i];
            // MG-196: only launch-grantable capabilities (candidate.write, export.render); project.mutate and anything else
            // (including any shell, file, network or credential name, which the closed set never contains) is a usage error.
            hostRequest.grants.push_back(cap);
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
    if (hostOnlyOption && !printConfig) {
        std::fprintf(stderr, "midigenesis_mcp: --name, --exe and --scope are only valid with --print-config\n");
        usage();
        return 2;
    }
    if (printConfig) {
        auto host = mcp::parseHostKind(*printConfig);
        if (!host.ok()) {
            std::fprintf(stderr, "midigenesis_mcp: %s: %s\n", host.error().code.c_str(), host.error().message.c_str());
            return 2;
        }
        hostRequest.host = host.value();
        if (hostRequest.exe.empty()) hostRequest.exe = selfPath(argc > 0 ? argv[0] : nullptr);
        auto out = mcp::renderHostConfig(hostRequest, mcp::builtinRegistry());
        if (!out.ok()) {
            std::fprintf(stderr, "midigenesis_mcp: %s: %s\n", out.error().code.c_str(), out.error().message.c_str());
            return 2;
        }
        for (const auto& w : out.value().warnings) std::fprintf(stderr, "midigenesis_mcp warning: %s\n", w.c_str());
        std::fputs(out.value().text.c_str(), stdout);
        return std::fflush(stdout) == 0 ? 0 : 1;
    }
#ifdef _WIN32
    (void)_setmode(_fileno(stdin), _O_BINARY);
    (void)_setmode(_fileno(stdout), _O_BINARY);
#else
    // MG-1953: a client that closed our stdout must end the server cleanly (exit 0 on the failed write below), not kill
    // it with SIGPIPE; Windows reports the closed pipe as a write error already.
    (void)std::signal(SIGPIPE, SIG_IGN);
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
    // MG-3609: memory.check reads the server's own title-memory root from MG_ROOT; --memory-root sets it for this process.
    if (!memoryRoot.empty() && !mg::platform::setEnv("MG_ROOT", memoryRoot)) {
        std::fprintf(stderr, "midigenesis_mcp: cannot set the memory root\n");
        return 2;
    }
    // MG-4036 send-rights: unmarked-plan: it opens only .mgl plans, which carry no import mark today (MG-4320).
    // A plan made from an imported file with `mgl decompile` no longer says it was imported, so this server cannot ask.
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
