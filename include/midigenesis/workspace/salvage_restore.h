#pragma once
// MG-1641: salvage restore. Where the strict restore (restore.h) refuses a song with a damaged version, salvage makes a
// new song from every intact version and lists what was lost. Contract:
// specs/1641-mg-1641-song-workspace-musician-persist-part-2-of-2-part-6/data-model.md.
//
// The source is opened read only and never written. Every version is classified (intact when it reads completely);
// the kept versions are committed again in sequence order, main first, then each other branch forked from the copy of
// its fork point, or of the nearest intact first-parent ancestor (a Refork); a merge keeps its first parent only.
// saved + lost == total always. On any error nothing is left at the target. No report field holds a path. Qt-free.
#include <cstdint>
#include <optional>
#include <string>
#include <vector>

#include "midigenesis/core/result.h"
#include "midigenesis/workspace/backup.h"
#include "midigenesis/workspace/utc_time.h"

namespace mg::ws {

inline constexpr const char* kSalvagedEventKind = "workspace.salvaged";

struct LostVersion {
    std::string sourceId;
    std::uint64_t sequence = 0;
    std::string branch;
    UtcTime createdAt;
    std::string code;  // the ws.* code of the failed read
};
struct Refork {
    std::string branch;
    std::string sourceFork;   // the source fork version (lost)
    std::string usedInstead;  // the intact ancestor whose copy the branch starts from
};
struct SalvageReport {
    std::string sourceWorkspace, newWorkspace;
    std::size_t total = 0, saved = 0, lost = 0;
    std::vector<LostVersion> lostVersions;
    std::vector<Refork> reforks;
    std::vector<std::string> droppedMergeParents;  // source merge version ids whose other parents were dropped
    std::vector<std::string> notCarried;           // sessions, proposals, named versions, checkpoints
    bool fingerprintMismatch = false;              // the folder's backup manifest names another file hash
};

// Errors: ws.salvage.open (source does not open), ws.salvage.nothing (no intact version), ws.restore.exists,
// ws.restore.target, ws.restore.io, ws.store.*.
Result<SalvageReport> salvageAsNewWorkspace(const std::string& sourceDatabase, const std::string& targetDirectory, const std::string& databaseFileName,
                                            const StoreOpener& open, std::optional<UtcTime> now = std::nullopt);

}  // namespace mg::ws
