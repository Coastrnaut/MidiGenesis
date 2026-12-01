#pragma once
// Studio 2.0 workspace switcher state (MG-393). Qt-free. The current workspace lives in the shared presentation model
// (MG-392); this file defines its persisted form (a per-user setting, never part of the song) and the one-interaction
// switch rules: one key (Ctrl+1..Ctrl+5), one tab click or one menu command selects a workspace. Switching never
// changes the song, its revision, the selection or the transport.
#include <optional>
#include <string>
#include <string_view>

#include "midigenesis/shell/presentation.h"

namespace mg::shell {

inline constexpr std::string_view kWorkspaceSettingKey = "shell/workspace";
inline constexpr std::string_view kLevelSettingKey = "shell/level";
inline constexpr Workspace kDefaultWorkspace = Workspace::Compose;
inline constexpr Level kDefaultLevel = Level::Simple;

// Restoring a saved selection: unknown or empty values fall back to the default and report it (invalid == true), so a
// damaged or future setting never blocks startup.
struct RestoredWorkspace {
    Workspace workspace = kDefaultWorkspace;
    bool invalid = false;
};
RestoredWorkspace restoreWorkspace(std::string_view saved);
struct RestoredLevel {
    Level level = kDefaultLevel;
    bool invalid = false;
};
RestoredLevel restoreLevel(std::string_view saved);

// 1-based shortcut digit of a workspace (Compose 1 .. History 5) and its reverse.
int workspaceDigit(Workspace w);
std::optional<Workspace> workspaceForDigit(int digit);
// Action object name of the workspace command, e.g. "actionWorkspaceCompose".
std::string workspaceActionId(Workspace w);

}  // namespace mg::shell
