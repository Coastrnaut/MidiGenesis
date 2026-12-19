#pragma once
// MG-1484 analysis shelf: re-analysing a saved song under a newer analyser version keeps the old and the new results side
// by side, each with its analyser version, and never regenerates a note or commits a revision. One file per saved
// revision and analyser version (`<root>/<revision>/<sha256 of the version>.json`, schema mg.analysis_record/1),
// append-only: a stored result is never changed or removed here. Contract:
// specs/1484-mg-1484-evaluation-metric-catalog-and-calibration-musician-create/contracts/analysis-shelf.md. A record
// holds only the revision id, score hash, analyser version and result: no credentials, paths, prompts or transcripts.
// Part of mg_core: no Qt, no network.
#include <filesystem>
#include <functional>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

#include "midigenesis/core/json.h"
#include "midigenesis/core/result.h"
#include "midigenesis/core/score.h"

namespace mg::ws {

class WorkspaceService;

inline constexpr const char* kAnalysisRecordSchema = "mg.analysis_record/1";

struct Analyser {
    std::string version;  // 1..64 bytes: letters, digits, '.', '-', '_', '+', space
    std::function<Result<Json>(const Composition&)> run;
};

// The core metrics of this build (analysis::computeMetrics), version kEngineVersion.
Analyser defaultAnalyser();

// ws.analysis.bad_version unless the text is 1..64 bytes of letters, digits, '.', '-', '_', '+' and spaces.
Status checkAnalyserVersion(std::string_view version);

struct AnalysisRecord {
    std::string revision;
    std::string scoreHash;
    std::string analyserVersion;
    Json result;
};
Json analysisRecordJson(const AnalysisRecord& record);

struct ShelfEntry {
    std::optional<AnalysisRecord> record;  // absent when damaged
    std::string status;                    // "current", "stale" or "damaged"
    std::string code;                      // "", "ws.analysis.stale" or "ws.analysis.damaged"
    std::string file;                      // the file name in the revision's folder
};

enum class StoreOutcome { Stored, AlreadyPresent };
const char* storeOutcomeName(StoreOutcome outcome);  // "stored" | "already_present"

class AnalysisShelf {
public:
    explicit AnalysisShelf(std::filesystem::path root) : root_(std::move(root)) {}
    // Writes the record atomically. The same result and score hash again: AlreadyPresent (nothing written). Anything else
    // under an existing version: ws.analysis.conflict (the stored file untouched). Also ws.analysis.bad_version,
    // ws.analysis.bad_revision (a revision id must be 1..64 letters, digits, '_' or '-') and the io.* write codes.
    Result<StoreOutcome> store(const AnalysisRecord& record) const;
    // Every record of a revision, by analyser version (byte order); damaged files last, by file name. A record whose
    // score hash differs from `currentScoreHash` is stale. Nothing is changed or removed.
    Result<std::vector<ShelfEntry>> list(std::string_view revision, std::string_view currentScoreHash) const;
    const std::filesystem::path& root() const { return root_; }

private:
    std::filesystem::path root_;
};

struct ReanalyseResult {
    AnalysisRecord record;
    StoreOutcome outcome = StoreOutcome::Stored;
};

// Reads the saved revision (WorkspaceService::snapshotAt; its errors are returned unchanged), runs the analyser on its
// score and stores the result. Never commits, never changes a branch head, never generates notes. Analyser errors are
// returned and nothing is written.
Result<ReanalyseResult> reanalyse(WorkspaceService& service, std::string_view revision, const Analyser& analyser, const AnalysisShelf& shelf);

}  // namespace mg::ws
