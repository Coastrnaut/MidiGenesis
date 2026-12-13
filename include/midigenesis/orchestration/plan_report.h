#pragma once
// MG-1982: two reports kept with an accepted plan. The translation lists each part of the brief with what the plan made of
// it. The repair report lists, after a refused answer was repaired, the checks that had failed and every statement of the
// first answer that was changed, dropped or added. Both only describe; nothing is refused because of them.
// Qt-free, offline, deterministic. Contract: specs/1982-mg-1982-mgl-plan-and-diagnostics-system-present/contracts/flags.md.
#include <string>
#include <string_view>
#include <vector>

#include "midigenesis/core/json.h"
#include "midigenesis/mgl/ast.h"
#include "midigenesis/orchestration/plan_editing.h"

namespace mg::orch {

inline constexpr const char* kPartKept = "kept";
inline constexpr const char* kPartChanged = "changed";
inline constexpr const char* kPartDropped = "dropped";
inline constexpr const char* kPartBriefUsed = "brief_used";    // the plan is silent; the brief's value is used
inline constexpr const char* kPartNotChecked = "not_checked";  // free text: no program can check it
inline constexpr const char* kPartDefault = "default";         // nobody chose the brief's value (PlanDraft::defaults)

struct PlanPart {
    std::string part;   // key, tempo, metre, length, "instrument bass", "section Verse", genre, mood, "wish 1"
    std::string brief;  // free text wishes are not repeated here
    std::string plan;
    std::string result;
    bool operator==(const PlanPart&) const = default;
};

// The length counts as kept within 10 percent. An instrument counts as kept when a track's name, role or instrument names it.
std::vector<PlanPart> planTranslation(const PlanDraft& brief, const mgl::Document& plan);
std::string planTranslationText(const std::vector<PlanPart>& parts);  // the changed and dropped parts only; "" when none
Json planTranslationJson(const std::vector<PlanPart>& parts);
std::vector<PlanPart> planTranslationFromJson(const Json& list);

struct FailedPlanCheck {
    std::string code, where, message;
    bool operator==(const FailedPlanCheck&) const = default;
};
struct StatementChange {
    std::string statement;  // SECTION, TRACK, THEME, ...
    std::string name;       // may be empty (TEMPO, KEY, the main HARMONY)
    std::string change;     // repaired | dropped | added
    bool operator==(const StatementChange&) const = default;
};
struct PlanRepairReport {
    std::vector<FailedPlanCheck> failedChecks;
    std::vector<StatementChange> changes;  // in the order of the first answer, then the added ones
    bool empty() const { return failedChecks.empty() && changes.empty(); }
    bool operator==(const PlanRepairReport&) const = default;
};

// Compares two plan texts statement by statement. Neither has to be valid MGL. Spaces and comments do not count.
std::vector<StatementChange> compareStatements(std::string_view before, std::string_view after);
std::string planRepairText(const PlanRepairReport& report);  // the dropped statements; "" when none
Json planRepairJson(const PlanRepairReport& report);
PlanRepairReport planRepairFromJson(const Json& j);

}  // namespace mg::orch
