# Contract: studio layout residuals

- `defaultPanels(Workspace::Arrange, Level::Simple)` == {"dockTracks", "instrumentPreviewDock", "instrumentBrowserDock"}.
- `workspacePages`: after any page change, `pages_->minimumSizeHint()` equals the current page's `minimumSizeHint()` within 1 px.
- Edit top row: no two visible buttons in the row intersect; a "More" tool button (object name `editRowMore`, spoken name "More actions") holds every action that does not fit; Tab reaches it, Enter opens its menu.
- TrackPanel: header text elide mode right; each header item tooltip and accessible text = full label.
- Saved layouts: unchanged keys and version; Reset layout clears the current page/level key and applies the default.
- No new menu item or shortcut (keyboard.md unchanged).
