#pragma once
// MG-1641: salvage restore. Where the strict restore (restore.h) refuses a song with a damaged version, salvage makes a
// new song from every intact version and lists what was lost. Contract:
// specs/1641-mg-1641-song-workspace-musician-persist-part-2-of-2-part-6/data-model.md.
//
// The source is opened read only and never written. Every version is classified (intact when it reads completely);
// the kept versions are stored again as they were, in sequence order, main first, then each other branch forked from the copy
// of its fork point, or of the nearest intact first-parent ancestor, or from the new song's empty first version (a Refork); a
// merge keeps its first parent only. A version that equals the kept version before it gets no second copy and is listed.
// The source's versions are every stored one, also one that no branch leads to any more because a version between them is gone,
// and every one without a row that something still shows: its commit record, a later version, a branch, or a free number
// that no recorded cleanup explains. When the song only shows that a version is missing, it is counted without a name. A damaged row or
// record costs only what it alone would tell (partlyRead); versions that can't be counted with certainty aren't (moreMayBeMissing).
// saved + sameAsBefore + lost == total always; saved counts only what is in the new song. On any error nothing is left at the target. No report field holds a path. Qt-free.
#include <cstdint>
#include <optional>
#include <string>
#include <vector>

#include "midigenesis/core/result.h"
#include "midigenesis/workspace/backup.h"
#include "midigenesis/workspace/utc_time.h"

namespace mg::ws {

inline constexpr const char* kSalvagedEventKind = "workspace.salvaged";
// The code of a lost version whose own row is gone: something else in the song still shows that it was there.
inline constexpr const char* kMissingVersionCode = "ws.store.version_missing";

// With kMissingVersionCode a field that the song no longer tells is empty (id, branch) or 0 (number, time); it is never guessed.
struct LostVersion {
    std::string sourceId;
    std::uint64_t sequence = 0;
    std::string branch;
    UtcTime createdAt;
    std::string code;  // the ws.* code of the failed read, or of the refusal of the new song
    bool operator==(const LostVersion&) const = default;
};
struct SameVersion {
    std::string sourceId;
    std::uint64_t sequence = 0;
    std::string branch;
    std::string equals;  // the source version whose copy it equals: notes, locks, plan and constraints
    bool operator==(const SameVersion&) const = default;
};
struct Refork {
    std::string branch;
    std::string sourceFork;   // the source fork version (lost)
    std::string usedInstead;  // the intact ancestor whose copy the branch starts from; empty: the new song's empty first version
    bool operator==(const Refork&) const = default;
};
struct SalvageReport {
    std::string sourceWorkspace, newWorkspace;
    std::size_t total = 0, saved = 0, lost = 0;
    std::vector<LostVersion> lostVersions;  // by sequence
    std::vector<SameVersion> sameAsBefore;  // by sequence
    std::vector<Refork> reforks;
    std::vector<std::string> droppedMergeParents;  // source merge version ids whose other parents were dropped
    std::vector<std::string> notCarried;           // sessions, proposals, named versions, checkpoints
    bool fingerprintMismatch = false;              // the folder's backup manifest names another file hash
    bool partlyRead = false;                       // a row or record about the versions can't be read, so the list may lack what it told
    bool moreMayBeMissing = false;                 // the song shows that versions may be gone, but not which or how many
    bool operator==(const SalvageReport&) const = default;
};

// The same report, read from the new song (its workspace.salvaged events); none when the song was not salvaged.
// Errors: ws.salvage.record (a part is missing or damaged), ws.store.*.
Result<std::optional<SalvageReport>> storedSalvageReport(StoreReader& reader);

// Errors: ws.salvage.open (source does not open), ws.salvage.nothing (no intact version), ws.restore.exists,
// ws.restore.target, ws.restore.io, ws.store.*.
Result<SalvageReport> salvageAsNewWorkspace(const std::string& sourceDatabase, const std::string& targetDirectory, const std::string& databaseFileName,
                                            const StoreOpener& open, std::optional<UtcTime> now = std::nullopt);

}  // namespace mg::ws
