# Contract: Panels tab API (MG-597) for MG-598..MG-602

Owner: `StudioShell::panelsTab()` (null in the classic shell). Header `src/gui/panels_tab.h`.

| Call | Behaviour |
|---|---|
| `StudioShell::showTopTab(TopTab, source)` | Studio or Panels in front; view only |
| `StudioShell::toggleTopTab(source)` | same as Ctrl+Tab (`actionSwitchStudioPanels`) |
| `anchors()` / `findAnchor(id)` | built from the catalogue; later additions through `anchor()` |
| `anchor(id, group, dock, tab)` | adds or re-points; group must be a catalogue group; false otherwise |
| `open(id)` | moves the dock content here, selects the tab; false (with `lastMessage()`) for unknown id or missing dock |
| `returnToPage(dock)` | moves it back; false when not held |
| `returnAll()` | Reset layout, window close |
| `currentPanel()`, `heldDock()`, `holds(dock)` | state |
| signals `panelOpened(id)`, `panelReturned(dock)`, `showOnPageRequested(dock)` | |

Rules: never changes song, revision, selection, locks or transport; sends nothing; one held panel at a time.
