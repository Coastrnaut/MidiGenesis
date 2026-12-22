#pragma once
// Role commitment record (MG-3055; contract specs/3055-mg-3055-cap-arrangement-structure-role-commitment-record-eng/
// contracts/role-commitments.md). Beside the MG-1259 role-task schedule, each role task commits the tracks it writes,
// its merge position and (optionally) the other tracks it depends on (reads). The check classes every declared
// dependency as met (written by the last role with a smaller merge position, else present in the base song) or unmet
// (self_dependency, later_writer, missing_track, in that order of precedence) and gives one finding per unmet
// dependency. A role without `depends_on` (a record stored before this feature) is "not declared": it is not checked
// and the field is not added when the record is written back. Reports only; never runs or refuses a batch.
// Part of mg_core: no Qt, no network, no provider.
#include <optional>
#include <string>
#include <vector>

#include "midigenesis/core/json.h"
#include "midigenesis/core/result.h"

namespace mg::orch {

inline constexpr const char* kRoleCommitmentsSchema = "mg.role_commitments/1";

struct RoleCommitment {
    std::string role;
    std::vector<std::string> writes;                     // empty = every track
    int mergePosition = 1;                               // >= 1
    std::optional<std::vector<std::string>> dependsOn;   // nullopt = not declared (old route)
};

struct RoleCommitmentRecord {
    std::vector<std::string> baseTracks;  // track names of the base song
    std::vector<RoleCommitment> roles;
};

// Refusals: orch.commitments.malformed, orch.commitments.schema, orch.commitments.position.
Result<RoleCommitmentRecord> parseRoleCommitments(const Json& record);
// The written form; `depends_on` is omitted for a role that did not declare it.
Json roleCommitmentsToJson(const RoleCommitmentRecord& record);
// {schema, kind:"check", ok, roles:[{role, merge_position, declared, dependencies:[{track, met, source, satisfied_by,
// reason}]}], findings:[{role, track, reason, message}]}; roles ordered by merge position, then role name.
Json checkRoleCommitments(const RoleCommitmentRecord& record);

}  // namespace mg::orch
