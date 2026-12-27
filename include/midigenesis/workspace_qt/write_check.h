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

// The full facts: integrity problems, then the history problems (MG-4050), damaged versions named (nameDamageLines, damage_context.h). Unknown when the integrity check
// itself fails.
WriteCheckFacts writeCheckFacts(SqliteWorkspaceStore& store);

// The guard's recheck with these facts; a refusal for damage names the first problem, the count and the ways out.
Status recheckWithFacts(HealthGuardedStore& guard, const WriteCheckFacts& facts);

// The same refusal for a connected client (MG-4114 amendment 001): the code, the count and the ways out stay; the first
// problem, which holds the damaged object, its version, date and names, does not.
Error withoutDamagedPart(Error refusal, const WriteCheckFacts& facts);

// recheckWithFacts(guard, writeCheckFacts(store)): what every writing midigenesis_ws command and midigenesis_ws_mcp run.
Status recheckBeforeWrite(HealthGuardedStore& guard, SqliteWorkspaceStore& store);

}  // namespace mg::ws
