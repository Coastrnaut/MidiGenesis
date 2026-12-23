#pragma once
// MG-4384: the check every host runs before it writes to a song folder, in one place both midigenesis_ws and
// midigenesis_ws_mcp can reach (the MCP server links only mg_mcp and mg_workspace_qt). The database's integrity problems
// give the guard its state (ok, problems, unknown), then the guard's recheck adds the free-space check and returns the
// refusal with its code (ws.health.corrupt, ws.health.integrity_unknown, ws.health.low_space) and fixed words. The
// MG-4050 history check joins it at that feature's merge (specs/4384-.../tasks.md T019).
#include "midigenesis/core/result.h"
#include "midigenesis/workspace/health.h"
#include "midigenesis/workspace_qt/sqlite_store.h"

namespace mg::ws {

Status recheckBeforeWrite(HealthGuardedStore& guard, SqliteWorkspaceStore& store);

}  // namespace mg::ws
