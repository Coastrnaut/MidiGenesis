#pragma once
// Per-revision build provenance (MG-645, R6-003; paper reasons C19-R1, C20-R1): every revision the workspace service
// writes records the compiler (id and full version), /fp mode, build type and engine version of the build that wrote it
// (mg::thisBuild(), core/build_provenance.h). Revisions written before schema 10 read "unknown" for the first three and,
// before schema 9, for the engine version. Part of mg_core: no Qt, no network, no filesystem.
#include <cstddef>
#include <string>
#include <string_view>

#include "midigenesis/workspace/store.h"

namespace mg::ws {

inline constexpr std::string_view kUnknownProvenance = "unknown";
inline constexpr std::size_t kMaxProvenanceBytes = 64;

struct RevisionProvenance {
    std::string compiler, fpMode, buildType, engineVersion;  // "unknown" when not recorded
    bool operator==(const RevisionProvenance&) const = default;
};

// Sets compiler, /fp mode, build type and engine version of `r` to this build's values.
void stampBuildProvenance(RevisionRecord& r);
// The four values of `r`; an absent engine version reads "unknown".
RevisionProvenance revisionProvenance(const RevisionRecord& r);
// True when the three build values of `r` are each 1..64 bytes (the engine version has its own check).
bool validRevisionProvenance(const RevisionRecord& r);

}  // namespace mg::ws
