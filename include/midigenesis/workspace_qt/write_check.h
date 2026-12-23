#pragma once
// MG-4384: the check every host runs before it writes to a song folder, in one place both midigenesis_ws and
// midigenesis_ws_mcp can reach (the MCP server links only mg_mcp and mg_workspace_qt). The facts are the database's
// integrity problems plus the full history check of MG-4050 (the version graph, each version's content and commit
// record), each damage line named as MG-4114 names it; the guard's recheck then adds the free-space check. A refusal for
// damage keeps the guard's code (ws.health.corrupt) and names the first problem, the count and the ways to get the music
// out; other refusals (ws.health.integrity_unknown, ws.health.low_space) keep the guard's words.
#include <string>
#include <vector>

#include "midigenesis/core/result.h"
#include "midigenesis/workspace/health.h"
#include "midigenesis/workspace/store.h"
#include "midigenesis/workspace_qt/sqlite_store.h"

namespace mg::ws {

struct WriteCheckFacts {
    IntegrityState integrity = IntegrityState::Unknown;
    std::vector<std::string> problems;
};

// MG-4114: a report line naming a damaged stored object ("ws.blob.corrupt <hash>", ...) gets the newest version using the
// object, its date, names and the part. One index per call, built only when a line names damage.
void nameDamageLines(WorkspaceStore& store, std::vector<std::string>& lines);

// The full facts: integrity problems, then the history problems (MG-4050), lines named. Unknown when the integrity check
// itself fails.
WriteCheckFacts writeCheckFacts(SqliteWorkspaceStore& store);

// The guard's recheck with these facts; a refusal for damage names the first problem, the count and the ways out.
Status recheckWithFacts(HealthGuardedStore& guard, const WriteCheckFacts& facts);

// recheckWithFacts(guard, writeCheckFacts(store)): what every writing midigenesis_ws command and midigenesis_ws_mcp run.
Status recheckBeforeWrite(HealthGuardedStore& guard, SqliteWorkspaceStore& store);

}  // namespace mg::ws
