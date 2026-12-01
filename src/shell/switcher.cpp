#include "midigenesis/shell/switcher.h"

namespace mg::shell {

RestoredWorkspace restoreWorkspace(std::string_view saved) {
    if (auto w = parseWorkspace(saved)) return {*w, false};
    return {kDefaultWorkspace, !saved.empty()};
}

RestoredLevel restoreLevel(std::string_view saved) {
    if (auto l = parseLevel(saved)) return {*l, false};
    return {kDefaultLevel, !saved.empty()};
}

int workspaceDigit(Workspace w) { return static_cast<int>(w) + 1; }

std::optional<Workspace> workspaceForDigit(int digit) {
    if (digit < 1 || digit > static_cast<int>(kWorkspaces.size())) return std::nullopt;
    return kWorkspaces[static_cast<std::size_t>(digit - 1)];
}

std::string workspaceActionId(Workspace w) { return "actionWorkspace" + std::string(workspaceLabel(w)); }

}  // namespace mg::shell
