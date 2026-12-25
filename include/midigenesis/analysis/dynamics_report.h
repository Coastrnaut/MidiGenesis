#pragma once
// MG-3042: what carries a part's swell (velocity, controller 7/11, both or none), its accent steps within the part, and
// levels within a role and across roles, shown apart.
// Contract: specs/3042-mg-3042-cap-evaluation-metrics-dynamics-metric-eng/contracts/dynamics-report.md.
// Numbers only; read by no CHART, range, score or gate. Part of mg_core: no Qt, no I/O.
#include <string>
#include <vector>

#include "midigenesis/core/json.h"
#include "midigenesis/core/score.h"

namespace mg::analysis {

struct DynamicsPart {
    std::string part, role;
    int notes = 0;
    double meanVelocity = 0;
    std::string swell;  // velocity, controller, both or none
    int velocityReadings = 0, controllerReadings = 0;
    int accentSteps = 0;
};

struct PartLevel {
    std::string part;
    double meanVelocity = 0;
};

struct WithinRoleLevels {
    std::string role;
    std::vector<PartLevel> parts;
    double spread = 0;
};

struct RoleLevel {
    std::string role;
    double meanVelocity = 0;  // note-weighted over the role's parts
};

struct DynamicsReport {
    std::vector<DynamicsPart> parts;   // parts with notes, score order
    std::vector<std::string> leftOut;  // parts without notes
    std::vector<WithinRoleLevels> withinRole;  // roles with two or more parts with notes
    std::vector<RoleLevel> crossRole;          // score model's role order
    double crossRoleSpread = 0;
    bool empty() const { return parts.empty(); }
};

// Conventions, not measured with listeners.
inline constexpr int kSwellMinReadings = 3;
inline constexpr int kSwellMinChange = 16;
inline constexpr int kAccentStep = 12;

DynamicsReport dynamicsReport(const Composition& song);
Json dynamicsReportToJson(const DynamicsReport& report);

}  // namespace mg::analysis
