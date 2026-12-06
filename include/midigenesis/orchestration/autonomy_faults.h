#pragma once
// Fault locator and failure taxonomy (MG-763, R6-094). Contract:
// specs/763-mg-763-fault-locator-and-failure-taxonomy/contracts/failure-taxonomy.md; the published table is
// docs/lab/engineering/rounds/round6/contracts/autonomy-failure-taxonomy.md.
// A frozen taxonomy (version mg-763/1, 24 codes in the families music, album, process and unclassified) and a locator
// that maps every failed check of a loop evaluation, and the bar-level faults the song scan finds, to a code, a
// location and a repair target, in the fixed repair order (hard constraints first, then earliest first bar, then
// track, then code). Failure steps of a loop run are classified to one process code; anything not mapped is
// `unclassified` with its raw code kept and is counted, never dropped. Seam faults are reported and counted, never
// repaired (seam metrics are E29 held-out guards). Offline, deterministic, part of mg_core: no Qt, no network.
#include <map>
#include <optional>
#include <string>
#include <vector>

#include "midigenesis/core/json.h"
#include "midigenesis/core/result.h"
#include "midigenesis/core/score.h"
#include "midigenesis/orchestration/autonomy_loop.h"

namespace mg::orch {

inline constexpr const char* kTaxonomyVersion = "mg-763/1";
inline constexpr const char* kUnclassifiedCode = "unclassified";

struct FailureCode {
    std::string code, family, meaning, locationKind, repairTarget;
};
// The 24 codes in table order (music, album, process, unclassified).
const std::vector<FailureCode>& failureCodes();
const FailureCode* failureCode(std::string_view code);
// The canonical table JSON ({"version", "codes": [{code, family, meaning, location_kind, repair_target}]}) and its
// sha256 (hex).
Json taxonomyJson();
std::string taxonomyHash();

struct FaultLocation {
    std::string kind;  // track_bars | section | song | album_track | album_seam | run
    std::string track, section;
    int fromBar = 0, toBar = 0;  // 1-based; 0 when the kind has no bars
    std::string seamA, seamB;    // album_seam: the adjacent pair
    Json toJson() const;
};

struct TaxonomyFault {
    std::string code;
    FaultLocation where;
    std::string repairTarget;
    std::string source;   // check id, `scan`, `step:<index>`, `album:<check>` or `error`
    std::string rawCode;  // the refusal or check code it was classified from
    bool hard = true;     // hard constraint (repaired before guards)
    Json toJson() const;
};

// FR-004 order: hard first, then earliest first bar, then track, then code.
void sortFaults(std::vector<TaxonomyFault>& faults);

class TaxonomyLocator : public FaultLocator {
public:
    explicit TaxonomyLocator(const Composition* song = nullptr) : song_(song) {}
    std::string name() const override { return "taxonomy"; }
    // Every failed check of `e` and every bar-level fault the scan of `song` finds, in FR-004 order. `criteria` (the
    // run's brief) lets a short section be located to its missing bars; without it a gap between sections is used.
    std::vector<TaxonomyFault> locateAll(const LoopEvaluation& e, const Composition& song, const LoopCriteria* criteria = nullptr) const;
    // The first located fault that comes from a failed repairable check, with the check's repair window (MG-758).
    std::optional<LocatedFault> locate(const LoopEvaluation& e) override;
    std::optional<LocatedFault> locateIn(const LoopEvaluation& e, const mgl::Project& project, const LoopCriteria* criteria) override;

private:
    const Composition* song_;
};

// The process code of a failure step (plan/realise/repair/recheck/stop with a refusal code or a budget stop), or
// nullopt for a step that is not a failure. Unknown failure codes give `unclassified` with the raw code kept.
std::optional<TaxonomyFault> classifyStep(const LoopStep& step);
// A run-level error of AutonomyLoop::run (for example a stale draft write): stale -> stale_revision, lock -> lock_refusal,
// anything else unclassified.
TaxonomyFault classifyError(const Error& error);
// Album faults from the album checks (keys palette, duplicates, motif_map, relations; MG-695/746/703/759 report JSON).
std::vector<TaxonomyFault> classifyAlbum(const Json& albumChecks);
// Counts per code: the located faults plus every classified failure step of the run (plus the run error when given).
std::map<std::string, int> countFaults(const LoopRun& run, const std::vector<TaxonomyFault>& located, const Error* runError = nullptr);
Json faultCountsJson(const std::map<std::string, int>& counts);  // {"counts": {...}, "total": n, "version"}

}  // namespace mg::orch
