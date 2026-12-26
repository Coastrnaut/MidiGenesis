#pragma once
// midigenesis_ws (MG-332): workspace-enabled command line. Contract: specs/332-mg-332-cli-bridge/contracts/ws-cli.md.
// A separate program from the legacy Qt-free `midigenesis` CLI (ADR R3-0001 decision B: the storage adapter needs
// Qt Core + Qt Sql). It reaches a song workspace only through the SQLite adapter, the project lock, WorkspaceService
// and the shared command contract with the caller bound as the person (hostActor(Host::Cli)); it never runs SQL.
// Inspect, validate and export open the database read-only without the project lock; write commands take the lock
// and are refused while another session holds it. Exports are derivatives written outside the workspace directory.
// No GUI. Network: only `studio critique s5a`, to a local model server on this computer and with recorded consent
// (MG-1196, studio_host.cpp, ADR 0008); every other command makes no connection.
#include <functional>
#include <iosfwd>
#include <string>
#include <vector>

#include "midigenesis/core/exit_codes.h"

namespace mg::ws {
struct SqliteOptions;
}

namespace mg::wscli {

inline constexpr int kExitOk = 0;
inline constexpr int kExitUsage = 2;
inline constexpr int kExitIo = 3;
inline constexpr int kExitParse = 4;
inline constexpr int kExitValidation = 5;
inline constexpr int kExitExport = 6;
inline constexpr int kExitRefused = 7;
// MG-1023: each constant agrees with the canonical table (number and meaning).
static_assert(mg::exitcode::agrees(kExitOk, "ok") && mg::exitcode::agrees(kExitUsage, "usage") &&
              mg::exitcode::agrees(kExitIo, "io") && mg::exitcode::agrees(kExitParse, "parse") &&
              mg::exitcode::agrees(kExitValidation, "validation") && mg::exitcode::agrees(kExitExport, "export") &&
              mg::exitcode::agrees(kExitRefused, "refused"));
inline constexpr std::size_t kMaxRequestBytes = 1024u * 1024u;

// Exit code for a workspace error code (ws.service.stale -> 7, ws.store.open -> 3, ...).
int exitCodeFor(const std::string& errorCode);

// Runs one command line (args excludes the program name). Normal output goes to `out`, diagnostics to `err`;
// `in` is read only by `command --request -`.
int run(const std::vector<std::string>& args, std::ostream& out, std::ostream& err, std::istream& in);

// MG-4909 test only: called with the options of every read-only open before it runs, so that a test can upgrade the song
// between two opens or give an open a fault. Empty in the program.
std::function<void(ws::SqliteOptions&)>& readOnlyOpenHookForTest();

}  // namespace mg::wscli
