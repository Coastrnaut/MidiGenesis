// midigenesis_ws_mcp (MG-332): workspace-enabled local stdio MCP host. Binds one song workspace for the MG-331 song
// tools (ServerOptions::songWorkspace); the legacy midigenesis_mcp server is unchanged. Without --grant-propose the
// workspace is opened read-only and no project lock is taken; with it the lock is acquired (exit 7 while another
// session holds it) and candidate.write is granted, so song.propose can store draft-branch candidates. There is no
// tool that approves or changes locks. MG-654: with --grant-merge BRANCH (the person's explicit launch decision naming
// the target branch) the host opens as the writer, grants project.mutate and registers song.merge / song.promote, which
// merge only into that branch, as the person, with the studio's stale, lock and conflict checks. Same stdio framing as midigenesis_mcp: one
// JSON-RPC message per line, protocol on stdout, logs on stderr, exit at end of input. No sockets, no child processes.
// MG-3953: the server also has sessions in memory (no folder, no file): the song is listed there, can be refined with the
// session tools and is proposed by its candidate id.
#include <algorithm>
#include <csignal>
#include <cstdint>
#include <cstdio>
#include <ctime>
#include <filesystem>
#include <memory>
#include <optional>
#include <string>
#include <system_error>
#include <vector>

#ifdef _WIN32
#include <fcntl.h>
#include <io.h>
#include <windows.h>
#else
#include <poll.h>
#include <unistd.h>
#endif

#include <QCoreApplication>

#include "midigenesis/ai/send_rights.h"
#include "midigenesis/core/build_provenance.h"
#include "midigenesis/core/fs.h"
#include "midigenesis/core/help_request.h"
#include "midigenesis/generators/edit.h"
#include "midigenesis/mcp/line_input.h"
#include "midigenesis/mcp/protocol.h"
#include "midigenesis/mcp/server.h"
#include "midigenesis/mcp/song_workspace.h"
#include "midigenesis/mcp/tool_registry.h"
#include "midigenesis/mcp/workspace.h"
#include "midigenesis/workspace/damage_context.h"
#include "midigenesis/workspace/health.h"
#include "midigenesis/workspace/service.h"
#include "midigenesis/workspace_qt/project_lock.h"
#include "midigenesis/workspace_qt/sqlite_store.h"
#include "midigenesis/workspace_qt/write_check.h"

namespace {

void logLine(mg::mcp::LogLevel level, const std::string& text) {
    const char* name = level == mg::mcp::LogLevel::Error ? "error" : level == mg::mcp::LogLevel::Warning ? "warning" : level == mg::mcp::LogLevel::Info ? "info" : "debug";
    std::fprintf(stderr, "midigenesis_ws_mcp %s: %s\n", name, text.c_str());
    std::fflush(stderr);
}

void usage(std::FILE* to = stderr) {
    std::fprintf(to,
                 "usage: midigenesis_ws_mcp --workspace DIR [--grant-propose] [--grant-merge BRANCH] [--send-rights-confirmed]\n"
                 "                          [--verbose|--quiet]\n"
                 "       midigenesis_ws_mcp --version [--json]\n"
                 "Local stdio MCP server bound to one song workspace. Song tools: song.info, song.read, song.history and song.export (approved\n"
                 "versions only); song.propose and song.compose_draft with --grant-propose; song.merge and song.promote only with\n"
                 "--grant-merge BRANCH: the assistant then changes BRANCH without asking you again, also with proposals that you have\n"
                 "not seen, and the history names you as the author. Do not give it for main. Give it once, with an existing branch\n"
                 "that is not archived. Without --grant-merge, approval stays in the studio. The general music tools are offered too.\n"
                 "A song imported from a file is served only with --send-rights-confirmed (you confirm you may send it to the\n"
                 "connected client).\n"
                 "Exit 2 usage, 3 cannot open, 7 workspace in use.\n");
}

// MG-1710: an empty, "." or ".." segment, or a leading or trailing '/'.
bool pathLikeBranch(const std::string& b) {
    if (b.empty() || b.front() == '/' || b.back() == '/') return true;
    std::size_t start = 0;
    for (;;) {
        const std::size_t slash = b.find('/', start);
        const std::string seg = b.substr(start, slash == std::string::npos ? std::string::npos : slash - start);
        if (seg.empty() || seg == "." || seg == "..") return true;
        if (slash == std::string::npos) return false;
        start = slash + 1;
    }
}

long readInput(char* to, std::size_t room) {
#ifdef _WIN32
    return _read(_fileno(stdin), to, static_cast<unsigned>(room));
#else
    return static_cast<long>(::read(0, to, room));
#endif
}
// Whether readInput would not wait now: something has arrived, or the input has ended.
bool inputReady() {
#ifdef _WIN32
    const HANDLE in = GetStdHandle(STD_INPUT_HANDLE);
    if (GetFileType(in) == FILE_TYPE_DISK) return true;
    if (GetFileType(in) != FILE_TYPE_PIPE) return false;  // typed by hand: read when it is its turn
    DWORD waiting = 0;
    return !PeekNamedPipe(in, nullptr, 0, nullptr, &waiting, nullptr) || waiting > 0;
#else
    pollfd in{0, POLLIN, 0};
    return ::poll(&in, 1, 0) > 0;
#endif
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
    std::vector<std::string> words = argv;
    if (mg::takeHelp(words, 1)) {  // MG-4144: before a song, a permission or the input is looked at
        usage(stdout);
        return 0;
    }
    int qargc = 1;
    char qname[] = "midigenesis_ws_mcp";
    char* qargv[] = {qname, nullptr};
    QCoreApplication app(qargc, qargv);  // the storage driver is a Qt plugin
    mcp::ServerOptions options;
    options.log = logLine;
    options.logLevel = mcp::LogLevel::Info;
    std::string dir;
    bool propose = false;
    std::optional<std::string> mergeTarget;  // MG-654
    bool rightsConfirmed = false;             // MG-4036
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
            std::printf("midigenesis_ws_mcp %s (MCP %s, %s) %s\n", mcp::serverVersion().c_str(), mcp::kModernRevision, mcp::kLegacyRevision,
                        mg::thisBuild().commitText().c_str());  // MG-4111
            return 0;
        } else if ((a == "--workspace" || a == "--grant-merge") &&
                   (i + 1 >= argc || argv[static_cast<std::size_t>(i + 1)].empty() ||
                    argv[static_cast<std::size_t>(i + 1)].rfind("--", 0) == 0)) {
            // MG-1713: an option with no value (last, empty or another option) is named, never taken as a value.
            std::fprintf(stderr, "midigenesis_ws_mcp: %s needs a value\n", a.c_str());
            return 2;
        } else if (a == "--workspace") {
            dir = argv[static_cast<std::size_t>(++i)];
        } else if (a == "--grant-propose") {
            propose = true;
        } else if (a == "--send-rights-confirmed") {  // MG-4036
            rightsConfirmed = true;
        } else if (a == "--grant-merge") {
            // MG-4121: one grant per launch; a second --grant-merge (the same name or another) is refused, never chosen.
            if (mergeTarget) {
                std::fprintf(stderr, "midigenesis_ws_mcp: --grant-merge given more than once\n");
                return 2;
            }
            const std::string& b = argv[static_cast<std::size_t>(++i)];
            const bool valid = !b.empty() && b.size() <= 128 &&
                               b.find_first_not_of("ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789_./-") == std::string::npos;
            if (!valid) {
                std::fprintf(stderr, "midigenesis_ws_mcp: --grant-merge needs a branch name (1..128 of A-Z a-z 0-9 _ . / -)\n");
                return 2;
            }
            if (pathLikeBranch(b)) {  // MG-1710: a grant names a branch, never a path
                std::fprintf(stderr, "midigenesis_ws_mcp: --grant-merge '%s' is path-like (empty, . or .. segment, or a leading or trailing /)\n", b.c_str());
                return 2;
            }
            mergeTarget = b;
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
    ws::SqliteWorkspaceStore* sqlite = nullptr;  // MG-4384: the store the check before a write reads
    const bool writer = propose || mergeTarget.has_value();
    if (writer) {
        auto o = ws::openExistingWorkspaceDirectory(dir, "midigenesis_ws_mcp " MIDIGENESIS_VERSION);
        if (!o.ok()) {
            std::fprintf(stderr, "midigenesis_ws_mcp: %s: %s\n", o.error().code.c_str(), o.error().message.c_str());
            return 3;
        }
        if (o->readOnly) {
            std::fprintf(stderr, "midigenesis_ws_mcp: ws.cli.in_use: %s Close it there before granting proposals or merges.\n", o->diagnosis.message.c_str());
            return 7;
        }
        opened = std::move(o).take();
        store = opened->store;
        if (const auto& copy = opened->store->migrationBackup())  // MG-5235
            std::fprintf(stderr, "midigenesis_ws_mcp: %s\n", ws::songUpgradeLine(copy->manifest, copy->directory).c_str());
        sqlite = opened->store.get();
    } else {
        ws::SqliteOptions ro;
        ro.readOnly = true;
        const std::string db = mg::pathToUtf8(mg::pathFromUtf8(dir) / ws::kDatabaseFileName);
        std::error_code ec;
        if (!std::filesystem::is_regular_file(mg::pathFromUtf8(db), ec)) {
            std::fprintf(stderr, "midigenesis_ws_mcp: ws.cli.not_workspace: the directory holds no song workspace\n");
            return 3;
        }
        auto s = ws::openSongFile(db, ro);  // MG-4859
        if (!s.ok()) {
            std::fprintf(stderr, "midigenesis_ws_mcp: %s: %s\n", s.error().code.c_str(), s.error().message.c_str());
            return 3;
        }
        auto owned = std::shared_ptr<ws::SqliteWorkspaceStore>(std::move(s).take());
        sqlite = owned.get();
        store = owned;
    }
    // MG-4384: the check midigenesis_ws runs before a write (ws::recheckBeforeWrite). The writer's service works over the
    // health guard, which refuses every store write while the check fails; the check runs once here and again before each
    // song-writing tool (ServerOptions::songWriteCheck). A damaged song still opens and reads; song.info names it.
    std::optional<ws::HealthGuardedStore> guard;
    std::optional<mg::Error> saveState;  // the client's words: without the damaged part (MG-4114 amendment 001)
    std::string saveLog;                 // the person's words, for this program's log
    const std::filesystem::path folder = mg::pathFromUtf8(dir);
    if (writer)
        guard.emplace(*opened->store, [folder]() -> std::optional<std::uint64_t> {
            std::error_code ec;
            const auto info = std::filesystem::space(folder, ec);
            if (ec) return std::nullopt;
            return static_cast<std::uint64_t>(info.available);
        });
    auto runCheck = [&]() -> mg::Status {
        mg::Status s = mg::okStatus();
        const ws::WriteCheckFacts facts = ws::writeCheckFacts(*sqlite);
        if (guard) {
            s = ws::recheckWithFacts(*guard, facts);
        } else {  // read-only server: the same words, without writing and without the free-space part
            ws::HealthGuardedStore probe(*sqlite, nullptr);
            s = ws::recheckWithFacts(probe, facts);
        }
        if (s.ok()) {
            saveState.reset();
            return s;
        }
        saveLog = s.error().code + ": " + s.error().message;
        saveState = ws::withoutDamagedPart(s.error(), facts);
        return *saveState;
    };
    (void)runCheck();
    auto service = ws::WorkspaceService::open(guard ? static_cast<ws::WorkspaceStore&>(*guard) : *store);
    if (!service.ok()) {
        std::fprintf(stderr, "midigenesis_ws_mcp: %s: %s\n", service.error().code.c_str(), service.error().message.c_str());
        return 3;
    }
    if (mergeTarget) {  // MG-1710: the granted branch must exist (and not be archived) in this workspace (tested in MG-4121)
        auto branches = service.value().branches();
        bool found = false;
        if (branches.ok())
            for (const auto& br : branches.value()) found = found || (br.name == *mergeTarget && !br.archived);
        if (!found) {
            std::fprintf(stderr, "midigenesis_ws_mcp: --grant-merge: no branch '%s' in this workspace\n", mergeTarget->c_str());
            return 2;
        }
    }
    // MG-4036: the song's notes go to the connected client. The head of every branch (archived ones included) is checked
    // at start: one imported (or unreadable) head means the host serves only with --send-rights-confirmed, and a
    // confirmation line per imported head goes to the log (the song may be open read-only). The heads are checked again
    // before every request, since the studio or another program may commit to the song while the host runs: a version
    // that this host did not write (an import, or a change by another program) is not covered by the confirmation given at
    // start, and that request is answered with an error instead of being served. A version this host writes itself
    // (song.propose, an applied merge or promotion) from a confirmed song is covered by the same confirmation, recorded
    // where the write succeeds (options.songWritten), never by comparing notes.
    struct HeadCheck {
        std::vector<mg::ai::sendrights::Material> imported;
        bool unreadable = false;
        std::vector<mg::Error> damage;  // MG-4114: the stored-object damage behind `unreadable`, each once
    };
    auto checkHeads = [&]() {
        HeadCheck h;
        auto branches = service.value().branches();
        if (!branches.ok()) {
            h.unreadable = true;
            return h;
        }
        for (const auto& br : branches.value()) {
            if (!br.head) continue;
            auto snap = service.value().snapshot(br.id.str());
            if (!snap.ok()) {
                h.unreadable = true;
                const mg::Error& e = snap.error();
                const bool known = std::any_of(h.damage.begin(), h.damage.end(), [&](const mg::Error& d) { return d.message == e.message; });
                if (ws::isDamageCode(e.code) && !known) h.damage.push_back(e);
                continue;
            }
            const auto& score = snap.value().envelope.score;
            auto m = mg::ai::sendrights::materialOf(&score, mg::edit::canonicalEventHash(score), service.value().info().id.str());
            if (m.imported()) h.imported.push_back(std::move(m));
        }
        return h;
    };
    // MG-4114: a refusal because of damage names the damaged version in the words of the song tools and `validate`.
    auto damageText = [&](const HeadCheck& h) {
        std::string text;
        for (const mg::Error& e : h.damage) text += "; " + e.code + ": " + ws::withDamageContext(*store, e.code, e.message);
        return text;
    };
    bool unreadableAtStart = false;
    {
        const HeadCheck h = checkHeads();
        unreadableAtStart = h.unreadable;
        if (!h.imported.empty() || h.unreadable) {
            if (!rightsConfirmed) {
                std::fprintf(stderr,
                             "midigenesis_ws_mcp: %s: this song was imported from a file (or a branch cannot be read); start with "
                             "--send-rights-confirmed to confirm you may send it to the connected client; nothing was served%s\n",
                             mg::ai::sendrights::kUnconfirmedCode, damageText(h).c_str());
                return 2;
            }
            // MG-4114 with MG-4303: private marks that cannot be read count as private, so the client is told nothing about a
            // damaged version. The person reads it here, in the program's own log.
            if (!h.damage.empty()) std::fprintf(stderr, "midigenesis_ws_mcp: a branch of the song cannot be read%s\n", damageText(h).c_str());
            std::vector<mg::ai::sendrights::Material> lines = h.imported;
            if (h.unreadable) lines.push_back(mg::ai::sendrights::Material{"unreadable", {}, "song:" + service.value().info().id.str()});
            const auto at = static_cast<std::int64_t>(std::time(nullptr));
            for (const auto& m : lines) {
                const auto line = mg::ai::sendrights::songRecordLine(m, "mcp", at);
                if (std::fprintf(stderr, "midigenesis_ws_mcp send-rights: %s\n", line.dump().c_str()) < 0 || std::fflush(stderr) != 0) {
                    std::fprintf(stderr, "midigenesis_ws_mcp: %s\n", mg::ai::sendrights::kRecordFailedCode);
                    return 2;
                }
            }
            for (const auto& m : h.imported) mg::ai::sendrights::rightsBook().grant(m, "mcp", at);
        }
    }
    // Before each request: an imported head that the start's confirmation does not cover, or a head that cannot be read
    // when no unreadable head was confirmed at start, refuses the request (nothing of the song is served).
    // `log` gets the damaged version (MG-4114) for the person's log; the client isn't told it (MG-4303, as at start).
    bool unreadableNow = false;  // the last refusal was for a branch that can't be read
    auto refusalNow = [&](std::string& log) -> std::optional<std::string> {
        unreadableNow = false;
        const HeadCheck h = checkHeads();
        if (h.unreadable && !(rightsConfirmed && unreadableAtStart)) {
            log = damageText(h);
            unreadableNow = true;
            return "a branch of the song can no longer be read, so its material cannot be checked";
        }
        for (const auto& m : h.imported)
            if (!mg::ai::sendrights::rightsBook().covers(m))
                return std::string("a version of the song that this host did not write (an import, or a change by another program) holds "
                                   "imported material (") +
                       m.origin + ") that the confirmation given at start does not cover";
        return std::nullopt;
    };
    // This host's own writes from the confirmed song are covered by the same confirmation.
    options.songWritten = [&](const std::string& revision) {
        if (!rightsConfirmed) return;  // nothing was confirmed: an imported version the client writes stays unconfirmed
        auto snap = service.value().snapshotAt(revision);
        if (!snap.ok()) return;  // unreadable: the next request's check refuses
        const auto& score = snap.value().envelope.score;
        const auto m = mg::ai::sendrights::materialOf(&score, mg::edit::canonicalEventHash(score), service.value().info().id.str());
        if (m.imported()) mg::ai::sendrights::rightsBook().grant(m, "mcp-own-write", static_cast<std::int64_t>(std::time(nullptr)));
    };
    if (propose && !options.permissions.grantFromLaunch("candidate.write").ok()) return 2;
    if (mergeTarget) {
        if (!options.permissions.grant("project.mutate").ok()) return 2;  // embedding-host grant (MG-196) from the person's flag
        options.songMergeTarget = mergeTarget;
    }
    options.songWorkspace = &service.value();
    // MG-3953: sessions in memory without folders, so the song can be opened, refined and proposed by its candidate id.
    mcp::WorkspaceConfig sessionConfig;
    sessionConfig.offersSong = true;
    auto sessions = mcp::WorkspaceSessions::create(sessionConfig);
    if (!sessions.ok()) {
        std::fprintf(stderr, "midigenesis_ws_mcp: %s: %s\n", sessions.error().code.c_str(), sessions.error().message.c_str());
        return 3;
    }
    options.workspace = sessions.value().get();
    if (writer)  // MG-4384: before each song-writing tool
        options.songWriteCheck = [&]() -> mg::Status {
            mg::Status s = runCheck();
            if (!s.ok()) logLine(mcp::LogLevel::Warning, "saving stopped: " + saveLog);
            return s;
        };
    options.songSaveState = [&saveState]() { return saveState; };
    options.unlistedTools = mcp::songHostUnlistedTools(propose);  // MG-1711
    options.permissionHint = mcp::songHostPermissionHint();       // MG-1713

    mcp::ToolRegistry registry = mcp::builtinRegistry();
    mcp::registerSongWorkspaceTools(registry, mcp::ProposeInput::ScoreOrCandidate);
    if (mergeTarget) mcp::registerSongMergeTools(registry);
#ifdef _WIN32
    (void)_setmode(_fileno(stdin), _O_BINARY);
    (void)_setmode(_fileno(stdout), _O_BINARY);
#else
    // As midigenesis_mcp (MG-1953): a client that closed our output ends the server through the failed write, so that the song is
    // closed as always, and not by SIGPIPE.
    (void)std::signal(SIGPIPE, SIG_IGN);
#endif
    auto say = [&](mcp::LogLevel level, const std::string& text) {
        if (static_cast<int>(level) <= static_cast<int>(options.logLevel)) logLine(level, text);
    };
    mcp::LineInput input(readInput, inputReady);  // MG-3028: a cancel is read while a song is composed
    options.cancelAsked = [&input](const mg::Json& request) { return input.cancelAsked(request); };
    // MG-4036 send-rights: material: an imported song is refused unless --send-rights-confirmed is given.
    // The host checks every head of the song before each request (checkHeads).
    mcp::McpServer server(std::move(registry), options);
    if (saveState)  // MG-4384: the grants are not used while the check fails
        say(mcp::LogLevel::Warning, "ready (stdio; song workspace read-only (saving stopped: " + saveLog + "))");
    else
        say(mcp::LogLevel::Info, std::string("ready (stdio; song workspace ") + (writer ? (propose ? "writer, proposals granted" : "writer") : "read-only") +
                                       (mergeTarget ? ", merges into " + *mergeTarget + " granted" : std::string()) + ")");

    // MG-4036: a request is served only while every imported head is covered (see refusalNow).
    auto handle = [&](const std::string& text) -> std::optional<std::string> {
        std::string damage;
        const auto why = refusalNow(damage);
        if (!why) return server.handleLine(text);
        std::fprintf(stderr, "midigenesis_ws_mcp: %s: %s; nothing was served%s\n", mg::ai::sendrights::kUnconfirmedCode, why->c_str(), damage.c_str());
        const auto msg = mg::Json::parse(text);
        if (!msg.ok() || !msg.value().isObject() || !msg.value().contains("id") || msg.value()["id"].isNull()) return std::nullopt;
        return mcp::errorResponse(msg.value()["id"],
                                  mcp::ProtocolError{mcp::code::InvalidRequest,
                                                     std::string(mg::ai::sendrights::kUnconfirmedCode) + ": " + *why +
                                                         (unreadableNow ? ". " + ws::damagedSongAdvice()
                                                                        : std::string("; restart the host with --send-rights-confirmed to confirm you may send it")),
                                                     mg::Json()})
            .dump();
    };
    while (const auto line = input.next()) {
        std::optional<std::string> reply;
        if (line->tooLong) reply = mcp::errorResponse(mg::Json(), mcp::ProtocolError{mcp::code::ParseError, "Parse error: message exceeds 1 MiB", mg::Json()}).dump();
        else if (!(line->text.empty() || line->text == "\r")) reply = handle(line->text);
        if (reply && !writeMessage(*reply)) return 0;
    }
    say(mcp::LogLevel::Info, "end of input after " + std::to_string(server.requestsHandled()) + " requests; exiting");
    return 0;
}
