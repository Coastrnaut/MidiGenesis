#pragma once
// MG-3618 (F11): the patch-profile check, moved from the review package's chart_review.py into the Qt-free core so the
// command line (`midigenesis chart-patch-profile`) and the Python review share one implementation. Reads bytes only: no
// file, network or provider. Contract: specs/3618-mg-3618-mgchart-consolidate-core-and-python/contracts/.
#include <cstddef>
#include <string>
#include <string_view>

#include "midigenesis/core/result.h"

namespace mg::chart {

inline constexpr std::size_t kMaxPatchProfileBytes = 16384;

// The lowercase SHA-256 of `bytes` when they hold a valid patch profile for `dialect` and `lane`; otherwise an error
// with code "patch_profile.refused" whose message is the refusal reason (the review package's exact wording).
Result<std::string> checkPatchProfile(std::string_view bytes, std::string_view dialect, std::string_view lane);

}  // namespace mg::chart
