#pragma once
// MG-3832 (extends MG-670): the lineage behind a replayed version. The song's own chain of versions is walked from the
// replayed version to the first; with the history description of an archive (MG-390) every archived version is compared
// with the song's: content, parents, author and the build that wrote it. Equal notes on the same build do not prove this.
// Contract: specs/3832-mg-3832-reproduce-identities-and-trace/contracts/reproduce-report.md. Part of mg_core: no Qt, no
// network, no file I/O; reads only.
#include <cstddef>
#include <cstdint>
#include <optional>
#include <string>
#include <vector>

#include "midigenesis/core/json.h"
#include "midigenesis/export/package.h"
#include "midigenesis/workspace/history_manifest.h"
#include "midigenesis/workspace/service.h"

namespace mg::ws {

inline constexpr std::size_t kMaxListedLineageDifferences = 20;

struct LineageDifference {
    std::string revision;
    std::uint64_t sequence = 0;
    std::string value;          // version, content, plan, constraints, locks, parents, author, sequence, engineVersion, compiler, fpMode, buildType
    std::string archived, now;  // empty where the version is absent
};

struct LineageBuild {
    std::string compiler, fpMode, buildType, engineVersion;
    std::size_t versions = 0;
};

enum class LineageState { Verified, Changed };
enum class ArchiveState { NotChecked, Verified, Changed };

struct LineageReport {
    LineageState state = LineageState::Verified;
    std::size_t chainVersions = 0;  // versions from the replayed one to the first, all parents
    bool chainComplete = true;      // false: a recorded clean-up removed a version of the chain
    std::string chainProblem;       // empty: none
    ArchiveState archive = ArchiveState::NotChecked;
    std::string archiveProblem;     // the whole archive is of another song
    std::size_t archivedVersions = 0, addedSince = 0, removedSince = 0;
    std::size_t differenceCount = 0;
    std::vector<LineageDifference> differences;  // the first kMaxListedLineageDifferences
    std::vector<LineageBuild> builds;            // of the chain, in order of first use
};

// `archived` null: only the song's own chain is checked.
LineageReport checkLineage(const HistoryManifest& song, const std::string& revision, const HistoryManifest* archived = nullptr);
Json lineageReportJson(const LineageReport& report);
// One line for a person, for example "version 3: compiler differs from the archive".
std::string lineageReason(const LineageReport& report);

// MG-2635: the version that saved the plan of `at`: the earliest version of the unbroken first-parent run with the same
// attached plan. complete is false when the run could not be followed to its start. Reads only; bounded.
struct PlanSaver {
    RevisionRecord version;
    bool complete = true;
};
PlanSaver planSavedBy(WorkspaceService& service, const RevisionRecord& at);
// The plan of a version and, apart from it, the model request that wrote it (from the version that saved the plan).
// Absent when the version has no attached plan.
std::optional<exporter::RecordedPlan> recordedPlanOf(WorkspaceService& service, const Snapshot& version);

}  // namespace mg::ws
