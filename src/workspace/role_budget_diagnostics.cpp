// MG-1338: duplicate role budgets of a session (role_budget_diagnostics.h).
#include "midigenesis/workspace/role_budget_diagnostics.h"

#include <algorithm>
#include <map>

namespace mg::ws {

std::string foldRoleKey(std::string_view role) {
    const auto first = role.find_first_not_of(' ');
    if (first == std::string_view::npos) return {};
    std::string key(role.substr(first, role.find_last_not_of(' ') - first + 1));
    for (char& c : key)
        if (c >= 'A' && c <= 'Z') c = static_cast<char>(c - 'A' + 'a');
    return key;
}

std::vector<DuplicateRoleGroup> duplicateRoleBudgets(std::string_view session, const std::vector<ProviderBudgetRecord>& roleBudgets) {
    std::map<std::string, std::vector<std::string>> byKey;
    for (const auto& b : roleBudgets) byKey[foldRoleKey(b.role)].push_back(b.role);
    std::vector<DuplicateRoleGroup> out;
    for (auto& [key, roles] : byKey) {
        if (roles.size() < 2) continue;
        std::sort(roles.begin(), roles.end());
        out.push_back({std::string(session), key, std::move(roles)});
    }
    return out;
}

std::string duplicateRoleText(std::string_view session, const std::vector<std::string>& roles) {
    std::string names;
    for (const auto& r : roles) names += (names.empty() ? "\"" : ", \"") + r + "\"";
    return "The budgets of " + names + " differ only in upper and lower case or in spaces around the name, so session \"" + std::string(session) + "\" holds " +
           std::to_string(roles.size()) + " limits for one role. Nothing was changed.";
}

}  // namespace mg::ws
