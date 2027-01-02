#pragma once
// MG-2559: a true value gives a control outside every focus region (the status bar) a Tab stop after the last region,
// while it is shown and enabled (FocusNavigator::tabSequence).

namespace mg::gui {
inline constexpr const char* kTabStopAfterRegions = "mgTabStopAfterRegions";
}  // namespace mg::gui
