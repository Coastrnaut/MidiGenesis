#pragma once
// Recovery listing (MG-1643 AC-1). Contract:
// specs/1643-mg-1643-song-workspace-musician-present-part-2-of-2/contracts/recovery-and-history.md (research R1).
// After a crash and a restore the person sees: the original's last verified version (the newest main version whose
// content reads and has no revision-graph finding), and each restored copy beside the original - a song folder in the
// same parent folder holding the same song id - as a separate entry with its MG-1642 label (backup id), whether it opens
// (with the error code when not) and the original's versions it lacks (the later work missing from it). A sibling song
// folder that does not open is listed as not opening (its song id cannot be read); one with another song id is not
// listed. At most kRecoveryListLimit sibling folders are checked. Every store is opened read-only; nothing is written,
// moved or replaced; entries carry folder names only, never full paths. Part of mg_core: no Qt, no network.
#include <cstdint>
#include <string>
#include <vector>

#include "midigenesis/core/result.h"
#include "midigenesis/workspace/backup.h"
#include "midigenesis/workspace/song_origin.h"
#include "midigenesis/workspace/startup_recovery.h"

namespace mg::ws {

struct CopyEntry {
    std::string folderName;           // folder name only, never a full path
    SongLabel label;                  // MG-1642 label (empty when the copy does not open)
    bool openable = false;
    std::string errorCode;            // when not openable
    std::vector<RevisionId> missing;  // versions of the original the copy lacks, ascending sequence
};

struct RecoveryListing {
    RevisionId lastVerified;
    std::uint64_t lastVerifiedSequence = 0;  // 0: no version of the original verifies
    std::vector<CopyEntry> copies;           // by folder name
};

// `originalFolder` holds `databaseFileName`; `open(path, true)` opens a store read-only.
// Errors: ws.recovery.open (the original does not open), ws.store.*.
Result<RecoveryListing> recoveryListing(const std::string& originalFolder, const std::string& databaseFileName, const StoreOpener& open);

}  // namespace mg::ws
