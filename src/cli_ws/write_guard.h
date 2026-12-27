#pragma once
// MG-4050: the write guard's check when a command opens a song for writing: the database's integrity plus the full
// history check (the version graph, each version's content and commit record). A refusal for damage keeps the guard's
// code (ws.health.corrupt) and names the first problem, the count and the ways to get the music out. Called once per
// opening, never at each save. Used by every writing `midigenesis_ws` command (ws_cli.cpp). A separate header so that ws_cli.h, which many tests include, declares no ws namespace.
#include "midigenesis/core/result.h"
#include "midigenesis/workspace/health.h"
#include "midigenesis/workspace_qt/sqlite_store.h"

namespace mg::wscli {

Status recheckForWrite(ws::HealthGuardedStore& guard, ws::SqliteWorkspaceStore& store);
// The same refusal for `midigenesis_ws studio` (studio_host.cpp), which opens the song for each save: the current version of
// each branch and its commit record only, so a save does not get slower with the history (MG-4113).
Status recheckForStudioWrite(ws::HealthGuardedStore& guard, ws::SqliteWorkspaceStore& store);

}  // namespace mg::wscli
