# Research: MG-2585

## R1 Current state
- Jobs: `{"dock:dockJobs", K::Never, kStatus}` (panel_help.cpp:213) - AC-2 rule exists; no test shows the rendered Jobs panel without an empty state.
- Library: NoLibrarySongs reads the panel's QTableWidget rowCount (348-354) - AC-3 code exists; the all-panels test (test_panel_help.cpp:175 everyCataloguePanelHasOneEmptyRule) checks rules only.
- Help: `showHelp` shows the header text in QWhatsThis (147-153); no home, group or keys; focus return is Qt's default.
- Section inspector: NoNotes (dock:dockSectionEdit) uses songHasNotes - whole song only.
- Session tab: Never with the editor reason.

## R2 Help view form
Decision: Qt::Popup QFrame owned by the header, labels per field, accessible name "Help: <panel name>". Rationale: QWhatsThis cannot hold structured fields or report focus return. Alternatives: a modal QMessageBox (rejected: blocks the window, focus return is less exact).

## R3 Section content
Decision: `sectionHasContent(song, index)`: true when a note starts inside the section's bar span or a chord is inside it (mirrors songHasContent's chord rule); index out of range returns songHasContent(song). Sections come from the song's section list (the same list keyRows uses).

## R4 Session presence
Decision: `hasSession()` of the window's service; refresh on its `updated` signal.
