#pragma once
// Role change report (MG-3018; contract specs/3018-mg-3018-cap-provenance-audit-role-change-report-eng/contracts/
// role-change-report.md). For a base song and the role changes made on it (role, author, accept state, note patch in the
// mg.role.result shape), each role lists, per change, the changed bars (1-based, ascending, unique: the start bar of every
// added and removed note and the old and new start bar of every modified note, with the song's meter), the changed tracks,
// the author and the accept state, plus the union of its bars. A missing or empty author and a missing accept state are
// shown as not_recorded (stored records, old route), never refused or guessed. Read only; part of mg_core: no Qt, no
// network, no provider.
#include <optional>
#include <string>
#include <vector>

#include "midigenesis/core/json.h"
#include "midigenesis/core/result.h"
#include "midigenesis/core/score.h"
#include "midigenesis/orchestration/result_ingestion.h"

namespace mg::orch {

inline constexpr const char* kRoleChangeReportSchema = "mg.role_change_report/1";
inline constexpr const char* kNotRecorded = "not_recorded";

struct RoleChange {
    std::string role;
    std::optional<std::string> author;       // nullopt or "" = not_recorded
    std::optional<std::string> acceptState;  // pending | accepted | partial | declined; nullopt = not_recorded
    NotePatch patch;
};

// [{role, author?, accept_state?, patch}] -> changes. Refusals: orch.change_report.malformed, orch.change_report.role,
// orch.change_report.accept_state, orch.change_report.patch.
Result<std::vector<RoleChange>> roleChangesFromJson(const Json& changes);

// The changed bars of one patch on `base` (1-based, ascending, unique). Note ids not in `base` are skipped here.
std::vector<int> changedBars(const Composition& base, const NotePatch& patch);

// {schema, roles:[{role, changed_bars, changes:[{index, changed_bars, changed_tracks, author, accept_state}]}], lines}.
// Refusals: orch.change_report.unknown_note (a modified or removed id not in `base`; names the role and the id),
// orch.change_report.role, orch.change_report.accept_state.
Result<Json> roleChangeReport(const Composition& base, const std::vector<RoleChange>& changes);

}  // namespace mg::orch
