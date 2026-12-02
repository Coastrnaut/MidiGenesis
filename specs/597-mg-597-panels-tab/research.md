# Research: MG-597 Panels tab

No new external sources (design researched in MG-584: S382 views over one set of tracks, S383 layout state by object
name, S723 consistency; owner decisions 2026-12-02).

## D1 Move, not copy
- Decision: reparent the dock's content widget; placeholder in the dock.
- Rationale: owner decision 1; one widget, one state; MG-399 already moves dock contents this way.
- Alternatives: a second live copy (rejected by the owner: doubles widgets and state).

## D2 Unit of movement is the dock content
- Decision: tab anchors move the whole dock content and select their tab.
- Rationale: role views are rebuilt on session change and composer tabs are selected by the AI flow; moving single tab
  pages would break those owners.
- Alternatives: moving single tab pages (rejected: fragile ownership).

## D3 Ctrl+Tab as a window shortcut
- Decision: QAction with Qt::WindowShortcut; Ctrl+Tab stays in the keymap's reserved list (users cannot rebind other
  commands to it), its default binding is allowed (keymap rule `isReservedKey && key != defaultKey`).
- Alternatives: Ctrl+0 (IA draft; rejected by the owner), F12.

## D4 Hide Studio docks while Panels is in front
- Decision: record and hide; restore exactly; suspend automatic fit.
- Rationale: the Panels tab shows one panel full size; docks around it would duplicate the Studio view.
