# Contract: panel into reach

`bool mg::gui::bringDockIntoReach(QMainWindow* window, QDockWidget* dock)`: when `dock` floats and its frame
intersects no screen's available geometry, docks it (last dock area, else Qt::RightDockWidgetArea) and returns true;
otherwise changes nothing and returns false. `MainWindow::showPanel(name)` calls it before showing, raising and
focusing the dock; when it returns true the status line says "<panel title> was outside every screen; it is docked in
the window again."

`StudioShell::resetLayout()`: removes the layout and fold keys of the current page and level, and the edit-splitter
key only on the Edit page; no other key changes.
