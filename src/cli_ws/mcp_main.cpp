// midigenesis_ws_mcp (MG-332): workspace-enabled local stdio MCP host. Binds one song workspace for the MG-331 song
// tools (ServerOptions::songWorkspace); the legacy midigenesis_mcp server is unchanged. Without --grant-propose the
// workspace is opened read-only and no project lock is taken; with it the lock is acquired (exit 7 while another
// session holds it) and candidate.write is granted, so song.propose can store draft-branch candidates. There is no
// tool that approves, merges, changes locks or writes the main branch. Same stdio framing as midigenesis_mcp: one
// JSON-RPC message per line, protocol on stdout, logs on stderr, exit at end of input. No sockets, no child processes.
#include <cstdio>
#include <filesystem>
#include <memory>
#include <optional>
#include <string>
#include <vector>

#ifdef _WIN32
#include <fcntl.h>
#include <io.h>
#else
#include <unistd.h>
#endif

#include <QCoreApplication>

#include "midigenesis/core/build_provenance.h"
#include "midigenesis/core/fs.h"
#include "midigenesis/mcp/protocol.h"
#include "midigenesis/mcp/server.h"
#include "midigenesis/mcp/song_workspace.h"
#include "midigenesis/mcp/tool_registry.h"
#include "midigenesis/workspace/service.h"
#include "midigenesis/workspace_qt/project_lock.h"
#include "midigenesis/workspace_qt/sqlite_store.h"

namespace {

void logLine(mg::mcp::LogLevel level, const std::string& text) {
    const char* name = level == mg::mcp::LogLevel::Error ? "error" : level == mg::mcp::LogLevel::Warning ? "warning" : level == mg::mcp::LogLevel::Info ? "info" : "debug";
    std::fprintf(stderr, "midigenesis_ws_mcp %s: %s\n", name, text.c_str());
    std::fflush(stderr);
}

void usage() {
    std::fprintf(stderr,
                 "usage: midigenesis_ws_mcp --workspace DIR [--grant-propose] [--verbose|--quiet]\n"
                 "       midigenesis_ws_mcp --version [--json]\n"
                 "Local stdio MCP server bound to one song workspace (song.info, song.read, song.history; song.propose only\n"
                 "with --grant-propose). Approval stays in the studio. Exit 2 usage, 3 cannot open, 7 workspace in use.\n");
}

bool writeMessage(const std::string& line) {
    if (std::fwrite(line.data(), 1, line.size(), stdout) != line.size()) return false;
    if (std::fputc('\n', stdout) == EOF) return false;
    return std::fflush(stdout) == 0;
}

}  // namespace

#ifdef _WIN32
int wmain(int argc, wchar_t** wargv) {
    std::vector<std::string> argv;
    for (int i = 0; i < argc; ++i) argv.push_back(mg::pathToUtf8(std::filesystem::path(wargv[i])));
#else
int main(int argc, char** cargv) {
    std::vector<std::string> argv(cargv, cargv + argc);
#endif
    namespace mcp = mg::mcp;
    namespace ws = mg::ws;
    int qargc = 1;
    char qname[] = "midigenesis_ws_mcp";
    char* qargv[] = {qname, nullptr};
    QCoreApplication app(qargc, qargv);  // the storage driver is a Qt plugin
    mcp::ServerOptions options;
    options.log = logLine;
    options.logLevel = mcp::LogLevel::Info;
    std::string dir;
    bool propose = false;
    for (int i = 1; i < argc; ++i) {
        const std::string& a = argv[static_cast<std::size_t>(i)];
        if (a == "--version") {  // MG-645: --version --json prints the shared build provenance object
            if (i + 1 < argc) {
                if (argv[static_cast<std::size_t>(i + 1)] == "--json" && i + 2 == argc) {
                    std::printf("%s\n", mg::thisBuild().versionJsonLine().c_str());
                    return 0;
                }
                std::fprintf(stderr, "midigenesis_ws_mcp: --version takes only --json\n");
                usage();
                return 2;
            }
            std::printf("midigenesis_ws_mcp %s (MCP %s, %s)\n", mcp::serverVersion().c_str(), mcp::kModernRevision, mcp::kLegacyRevision);
            return 0;
        } else if (a == "--help" || a == "-h") {
            usage();
            return 0;
        } else if (a == "--workspace" && i + 1 < argc) {
            dir = argv[static_cast<std::size_t>(++i)];
        } else if (a == "--grant-propose") {
            propose = true;
        } else if (a == "--verbose" || a == "-v") {
            options.logLevel = mcp::LogLevel::Debug;
        } else if (a == "--quiet") {
            options.logLevel = mcp::LogLevel::Error;
        } else {
            std::fprintf(stderr, "midigenesis_ws_mcp: unknown argument '%.64s'\n", a.c_str());
            usage();
            return 2;
        }
    }
    if (dir.empty()) {
        usage();
        return 2;
    }

    // Opening: read-only without the lock, or (propose grant) as the writer.
    std::optional<ws::OpenedWorkspace> opened;  // declared before the store users so the lock outlives them
    std::shared_ptr<ws::WorkspaceStore> store;
    if (propose) {
        auto o = ws::openWorkspaceDirectory(dir, "midigenesis_ws_mcp " MIDIGENESIS_VERSION);
        if (!o.ok()) {
            std::fprintf(stderr, "midigenesis_ws_mcp: %s: %s\n", o.error().code.c_str(), o.error().message.c_str());
            return 3;
        }
        if (o->readOnly) {
            std::fprintf(stderr, "midigenesis_ws_mcp: ws.cli.in_use: %s Close it there before granting proposals.\n", o->diagnosis.message.c_str());
            return 7;
        }
        opened = std::move(o).take();
        store = opened->store;
    } else {
        ws::SqliteOptions ro;
        ro.readOnly = true;
        const std::string db = mg::pathToUtf8(mg::pathFromUtf8(dir) / ws::kDatabaseFileName);
        std::error_code ec;
        if (!std::filesystem::is_regular_file(mg::pathFromUtf8(db), ec)) {
            std::fprintf(stderr, "midigenesis_ws_mcp: ws.cli.not_workspace: the directory holds no song workspace\n");
            return 3;
        }
        auto s = ws::SqliteWorkspaceStore::open(db, ro);
        if (!s.ok()) {
            std::fprintf(stderr, "midigenesis_ws_mcp: %s: %s\n", s.error().code.c_str(), s.error().message.c_str());
            return 3;
        }
        store = std::shared_ptr<ws::WorkspaceStore>(std::move(s).take());
    }
    auto service = ws::WorkspaceService::open(*store);
    if (!service.ok()) {
        std::fprintf(stderr, "midigenesis_ws_mcp: %s: %s\n", service.error().code.c_str(), service.error().message.c_str());
        return 3;
    }
    if (propose && !options.permissions.grantFromLaunch("candidate.write").ok()) return 2;
    options.songWorkspace = &service.value();

    mcp::ToolRegistry registry = mcp::builtinRegistry();
    mcp::registerSongWorkspaceTools(registry);
#ifdef _WIN32
    (void)_setmode(_fileno(stdin), _O_BINARY);
    (void)_setmode(_fileno(stdout), _O_BINARY);
#endif
    auto say = [&](mcp::LogLevel level, const std::string& text) {
        if (static_cast<int>(level) <= static_cast<int>(options.logLevel)) logLine(level, text);
    };
    mcp::McpServer server(std::move(registry), options);
    say(mcp::LogLevel::Info, std::string("ready (stdio; song workspace ") + (propose ? "writer, proposals granted" : "read-only") + ")");

    std::string line;
    bool overflow = false;
    char buf[65536];
    for (;;) {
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
            } else if (!(line.empty() || line == "\r")) {
                reply = server.handleLine(line);
            }
            overflow = false;
            line.clear();
            if (reply && !writeMessage(*reply)) return 0;
        }
    }
    if (!line.empty() && line != "\r") {
        auto reply = server.handleLine(line);
        if (reply) (void)writeMessage(*reply);
    }
    say(mcp::LogLevel::Info, "end of input after " + std::to_string(server.requestsHandled()) + " requests; exiting");
    return 0;
}
