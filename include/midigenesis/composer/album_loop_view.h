#pragma once
// MG-1596: one view of an autonomous album run, shared by the studio's album loop panel and `studio auto album-status`,
// computed only from the run's stored decision records (so both show the same run the same way, and nothing is drawn
// that the records do not hold). Also the runner the studio uses on its worker thread: the album loop services built on
// one store connection. Part of mg_core: no Qt, no network.
#include <memory>
#include <vector>

#include "midigenesis/composer/autonomous_album.h"
#include "midigenesis/core/json.h"
#include "midigenesis/core/result.h"
#include "midigenesis/orchestration/autonomy_log.h"
#include "midigenesis/orchestration/session_service.h"
#include "midigenesis/workspace/service.h"

namespace mg::composer {

// The album session's records of album run n (draft branch auto-album/run-n), in log order. Errors:
// orch.auto.run_unknown (no such branch or no autonomous session on it), ws.* / orch.auto.log.* of the reads.
Result<std::vector<orch::DecisionRecord>> albumRunRecords(ws::WorkspaceService& song, orch::SessionService& sessions,
                                                          orch::DecisionLog& log, int albumRun);

// {"curve": [{"round", "met", "total", "satisfied"}] one per album_check record; "decisions": [{"seq", "kind", "pass",
//  "reason", "code"}] one per record; "faults": {"counts": {code: n}, "total": n} over the album_locate records;
//  "outcome": the album_stop record's reason, "" while the run has none}. MG-4262: "missing_tracks" and "track_warnings" as
// the album_stop record has them (AlbumRun::toJson); absent when it has none.
Json albumLoopView(const std::vector<orch::DecisionRecord>& records);

// Builds the album loop services on `store` (one connection, used by one thread) and runs the loop. Errors: those of
// ws::WorkspaceService::open and AutonomousAlbum::run. `notes`: of the service the run works for (MG-1835): the versions stored
// here count as versions of that one, also when the run stops with an error.
Result<AlbumRun> runAlbumOnStore(ws::WorkspaceStore& store, const AlbumRunOptions& options,
                                 std::shared_ptr<ws::WorkspaceService::StoredHereNotes> notes = {});

}  // namespace mg::composer
