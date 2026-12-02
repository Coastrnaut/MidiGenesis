# MG-596 evidence notes (agent worktree, 2026-12-02)

Logs in this folder are raw outputs of the commands named in each file. Offscreen Qt platform; no provider contacted;
no timing benchmark run; host shared with other worktree builds (load not controlled).

## Red phase

`red-phase-link.txt`: Release build of the worktree with the new tests and API headers but without
`src/shell/pages.cpp`, `src/shell/ia_catalogue.cpp` and the new page table: `shell_layout_check` and
`shell_consolidation_check` fail to link (`mg::shell::panelsTabOnlyDock` unresolved). The first targeted run after
implementation had `test_studio_pages` 12/13 (composeWithAiFromCreate expected the step tab; the MG-592 flow selects the
Brief tab as its first step, so the test accepts either).

## Changes outside the page work, and why

- `src/gui/arrangement_template_panel.cpp` (MG-442 panel): the preview now reads `StudioDocument::displayToken()` (no
  flush) and storing an alternative takes `revisionToken()` (flush) at the moment the person asks. Before, hosting the
  panel in the studio (it was unreachable until MG-596) made every song change store pending edits; with a failing store
  the save failure re-entered the preview until the stack overflowed (test_notifications saveFailureBannerResolves and
  test_project_header failureIsStickyWithRetry crashed with 0xc00000fd; test_project_header
  pendingEditIsNotSavedAndNotStoredByHeader saw no pending edit). Both suites pass after the change, as do
  test_arrangement_template_panel and test_arrangement_integration.
- `scripts/ux_gui_inventory.py`: the three generated MG-588 provider parameter names (`paramsEdit_/paramsRow_/
  paramsSource_<key>`) are known dynamic sites; main failed governance.ia_catalogue and ux.capability_map on them.
- `scripts/ia_catalogue_check.py`: window-scoped shortcuts (owner `window`, the MG-594 AI actions) are accepted like the
  central widget's; new rule `reachable` for features listed in the catalogue's `built_features`; the summary line adds
  the reachable count. Negative self-test extended (32 seeded defects).
- Catalogue: `tab:dockComposer/ai_song` (MG-592) and `action:actionStartScreen` (MG-586) catalogued (orphans on main);
  `page:start` marked reachable (MG-586 built it); keys "Ctrl+0" replaced by the owner's Ctrl+Tab.
- Capability map: rows for the MG-587 Connect Claude dialog and MG-588 parameter panel controls (orphans hidden on main by
  the scanner error), plus the MG-596 controls; keyboard.md: the MG-586 File > Start screen row.

## Known main-side failure not fixed here

- `test_session_view_restore` fileProjectsKeepTheirOwnView: the per-user settings now contain the .mgproj paths because
  the MG-586 start screen records recent songs by location (`kStartRecentKey`); the MG-404 test asserts settings never
  hold a path. Not caused by MG-596 (no change to recent songs or view sessions); left for the lead to decide.
- `test_text_scale` legibleAtLargeText: the CLASSIC window (the test starts no shell option) at 200 % text: the status bar gives `transportStatus` and `saveBadge` 414 px (need 600 and 432) since the MG-590/591/595 status-bar buttons were added on main. MG-596 does not change the classic window; left for the lead.
