#pragma once
// MG-1660: brings a dock back into reach. A floating dock whose frame lies outside every screen's usable area (for
// example a layout saved with a second monitor that is gone) is docked again in the main window, so the command that
// shows a panel always leaves it reachable. A dock that is docked, or floating at least partly on a screen, is left
// where the musician put it.
class QDockWidget;
class QMainWindow;

namespace mg::gui {

// True when the dock floats and its frame intersects no screen's available geometry.
bool dockOutOfReach(const QDockWidget* dock);
// Docks an out-of-reach floating dock (its last dock area, else the right side) and returns true; otherwise changes
// nothing and returns false.
bool bringDockIntoReach(QMainWindow* window, QDockWidget* dock);

}  // namespace mg::gui
