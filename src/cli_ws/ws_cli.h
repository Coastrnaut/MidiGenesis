#pragma once
// midigenesis_ws (MG-332): workspace-enabled command line. Contract: specs/332-mg-332-cli-bridge/contracts/ws-cli.md.
// A separate program from the legacy Qt-free `midigenesis` CLI (ADR R3-0001 decision B: the storage adapter needs
// Qt Core + Qt Sql). It reaches a song workspace only through the SQLite adapter, the project lock, WorkspaceService
// and the shared command contract with the caller bound as the person (hostActor(Host::Cli)); it never runs SQL.
// Inspect, validate and export open the database read-only without the project lock; write commands take the lock
// and are refused while another session holds it. Exports are derivatives written outside the workspace directory.
// No GUI. Network: only `studio critique s5a`, to a local model server on this computer and with recorded consent
// (MG-1196, studio_host.cpp, ADR 0008); every other command makes no connection.
#include <iosfwd>
#include <string>
#include <vector>

#include "midigenesis/core/exit_codes.h"
#include "midigenesis/core/result.h"

namespace mg::ws {
class HealthGuardedStore;
class SqliteWorkspaceStore;
}  // namespace mg::ws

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

// MG-4050: the write guard's check when a command opens a song for writing: the database's integrity plus the full
// history check (the version graph, each version's content and commit record). A refusal for damage keeps the guard's
// code (ws.health.corrupt) and names the first problem, the count and the ways to get the music out. Called once per
// opening, never at each save. Used by every writing `midigenesis_ws` command and by `midigenesis_ws studio`.
Status recheckForWrite(ws::HealthGuardedStore& guard, ws::SqliteWorkspaceStore& store);

// Runs one command line (args excludes the program name). Normal output goes to `out`, diagnostics to `err`;
// `in` is read only by `command --request -`.
int run(const std::vector<std::string>& args, std::ostream& out, std::ostream& err, std::istream& in);

}  // namespace mg::wscli
