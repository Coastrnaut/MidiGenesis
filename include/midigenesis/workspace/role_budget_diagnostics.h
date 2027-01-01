#pragma once
// MG-1338 (CAP-0052 AC-3): role budgets of one session that are one role written in two ways. The song store refuses only the exact same
// text, so "Lead_Composer " and "lead_composer" can both hold a limit. Named only; no budget is changed, joined or removed.
// Contract: specs/1338-mg-1338-privacy-provider-spend-ledger-operator-present/contracts/spend-views.md. Pure, no Qt.
#include <string>
#include <string_view>
#include <vector>

#include "midigenesis/workspace/provider_budget.h"

namespace mg::ws {

// The code of the diagnostic in `studio budget show`. No error: the command ends as before.
inline constexpr const char* kDuplicateRoleCode = "studio.budget.duplicate_role";

struct DuplicateRoleGroup {
    std::string session;             // the session label
    std::string key;                 // foldRoleKey of every role of the group
    std::vector<std::string> roles;  // as stored, sorted, at least 2
};

// ASCII lower case, spaces around the name removed.
std::string foldRoleKey(std::string_view role);
// The groups of two or more roles with one key, sorted by key.
std::vector<DuplicateRoleGroup> duplicateRoleBudgets(std::string_view session, const std::vector<ProviderBudgetRecord>& roleBudgets);
// The sentence for a person; `roles` are the names as they may be shown.
std::string duplicateRoleText(std::string_view session, const std::vector<std::string>& roles);

}  // namespace mg::ws
