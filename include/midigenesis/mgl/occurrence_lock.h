#pragma once
// MG-3687: the hook and lead occurrence lock (mg.chart.occurrence-lock/1) and its check against a chain of MG-3677
// joins (mg.chart.lock-check/1). Hooks are MG-3677 logical ids (mg.occurrence.id/1); an optional link names MG-3607
// identity-anchors phrases. See specs/3687-mg-3687-hook-lead-occurrence-lock/contracts/lock.md. Qt-free, offline,
// deterministic.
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
}  // namespace mg::chart
