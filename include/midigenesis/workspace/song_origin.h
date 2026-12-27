#pragma once
// Song origin label and history comparison (MG-1642 AC-2). Contract:
// specs/1642-mg-1642-song-workspace-musician-present-part-1-of-2/contracts/history-and-merge.md (research R3).
// A song restored from a backup carries the MG-349 `workspace.restored` event (payload: backup id, backup time); its
// label is "Restored copy of backup <id>, made <time>" (", from a restored copy" when an older restored event shows the
// backup was itself taken from a restored copy); any other song is "Original". compareHistories matches the versions of
// two songs by version id (a restore copies the stored history, so shared versions keep their ids) and refuses songs
// with different song ids. Both only read; nothing is written; no paths, no network. Part of mg_core: no Qt.
#include <string>
#include <vector>

#include "midigenesis/core/result.h"
#include "midigenesis/workspace/store.h"

namespace mg::ws {

enum class SongOrigin { Original, Restored };

struct SongLabel {
    SongOrigin origin = SongOrigin::Original;
    std::string backupId;
    UtcTime backupCreatedAt;
    bool fromRestoredCopy = false;
    std::string text;  // "Original" or "Restored copy of backup <id>, made <time>[, from a restored copy]"
};

// Reads every event (newest first). Errors: ws.store.*.
Result<SongLabel> songLabel(StoreReader& reader);

struct HistoryComparison {
    std::vector<RevisionId> shared, onlyFirst, onlySecond;  // each in ascending sequence
};

// Errors: ws.compare.unrelated (different song ids, or a store without a song), ws.store.*.
Result<HistoryComparison> compareHistories(WorkspaceStore& first, WorkspaceStore& second);

}  // namespace mg::ws
