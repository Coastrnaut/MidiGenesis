#pragma once
// MG-3687: the hook and lead occurrence lock (mg.chart.occurrence-lock/1) and its check against a chain of MG-3677
// joins (mg.chart.lock-check/1). Hooks are MG-3677 logical ids (mg.occurrence.id/1); an optional link names MG-3607
// identity-anchors phrases. See specs/3687-mg-3687-hook-lead-occurrence-lock/contracts/lock.md. Qt-free, offline,
// deterministic.
#include <map>
#include <optional>
#include <string>
#include <vector>
#include "midigenesis/core/json.h"
#include "midigenesis/core/result.h"
namespace mg::chart {
inline constexpr const char* kOccurrenceLockSchema = "mg.chart.occurrence-lock/1";
inline constexpr const char* kLockCheckSchema = "mg.chart.lock-check/1";
struct LockAnchors {
    Json anchors;                      // an mg.chart.identity-anchors/1 object
    std::string text;                  // its bytes (for the link hash)
    std::vector<std::string> phrases;  // phrase ids with role hook, answer or quote
};
// A lock over one sidecar. Refusal: chart.lock.invalid.
Result<Json> makeLock(const Json& sidecar, const std::string& sidecarText, const std::string& lead,
                      const std::vector<std::string>& hooks, const std::optional<LockAnchors>& anchors = std::nullopt);
// The check of a lock against joins in step order. A malformed lock or join is refused (chart.lock.invalid); a pass or
// a refusal by chain (chart.lock.stale) or change (chart.lock.occurrence_changed) is a record with status and code.
Result<Json> checkLock(const Json& lock, const std::string& lockText, const std::vector<Json>& joins);
// MG-3748: lane codes and hook selectors over a sidecar. A lane is a code of the sidecar's dialect or an exact track
// name in it (exact first, then a unique case-insensitive match); the result is the track name. Refusal:
// chart.lock.lane (lists the sidecar's lane codes).
Result<std::string> resolveSidecarLane(const Json& sidecar, const std::string& lane);
// The `NAME[K]` selector of each sidecar row ("" for an untraced row): K counts the passes (placement and repeat of the
// written root event, in song order) of that pattern in that row's lane.
std::vector<std::string> rowSelectors(const Json& sidecar);
// The logical ids of the lead lane's notes that the items select: a logical id, NAME, NAME[K], NAME[last] or A..B
// (1-based bars, inclusive; `barOf` maps midi_id to the 1-based onset bar and is required for a range). Sorted, unique.
// Refusal: chart.lock.selector naming the item.
Result<std::vector<std::string>> selectHooks(const Json& sidecar, const std::string& leadTrack,
                                             const std::vector<std::string>& items,
                                             const std::map<std::string, int>* barOf = nullptr);
}  // namespace mg::chart
