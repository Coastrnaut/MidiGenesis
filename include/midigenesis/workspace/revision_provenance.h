#pragma once
// Per-revision build provenance (MG-645, R6-003; paper reasons C19-R1, C20-R1): every revision the workspace service
// writes records the compiler (id and full version), /fp mode, build type and engine version of the build that wrote it
// (mg::thisBuild(), core/build_provenance.h). Revisions written before schema 10 read "unknown" for the first three and,
// before schema 9, for the engine version. Part of mg_core: no Qt, no network, no filesystem.
#include <cstddef>
#include <optional>
#include <string>
#include <string_view>

#include "midigenesis/core/build_provenance.h"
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

// MG-2609: the whole toolchain of the build that saved a version or wrote an audit row, kept in the event written with it:
// {"tools": the nine values, "check": 16 hex}. No hash covers events, so `check` (of the values and of `subject`, the
// version id or audit row number) makes a changed byte noticeable; it does not protect against a deliberate change.
Json recordedBuildJson(const Toolchain& t, std::string_view subject);
// nullopt for damaged data.
std::optional<Toolchain> recordedBuildFromJson(const Json& j, std::string_view subject);
// What is known of a version saved before MG-2609: the four values of its record.
Toolchain toolchainOf(const RevisionRecord& r);

}  // namespace mg::ws
