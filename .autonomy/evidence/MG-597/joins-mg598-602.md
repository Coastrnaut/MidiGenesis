# MG-596/597 joins with MG-598..MG-602 (2026-12-02, after the lead merged them into main)

Requested by the lead: closes MG-600 T021 and MG-602 T010 (Review page) and the MG-598/599 seams.

## Done

- Review page = MG-600 hub: `buildReviewHub(window, reviewPage, {adoptPages: true})` in `StudioShell` (once the docks it
  adopts exist), inside a frameless scroll area (`reviewScroll`, so the window stays 1280x720). adoptPages now adopts the
  Round 3 `analyzePage`/`historyPage` by name (the Review page replaced their workspace stack; the shell builds the hub
  before `window->studioShell()` is set, so the wiring no longer requires it). The interim Review section tab widget and
  `StudioPages::addReviewSection` are gone; `StudioPages` delegates to the hub (`reviewHub()`, `showReviewSection`).
- Ctrl+5 sets the History workspace, which calls `ReviewHub::showHistory()`; Ctrl+4 from History opens Approvals; a section
  chosen in the hub sets its workspace. `LevelPresenter::addReviewHub(hub)` is called when the menus are installed; the
  presenter now re-applies the hub's level only when the level changes (it ran on every view-state change and cleared a
  revealed History section at Simple right after Ctrl+5).
- The hub binds its command buttons again in `restoreState()` (it is built before the menus); `ReviewHub::inbox()` no
  longer creates the inbox (created when its view is shown, as in the AI composer; created early it missed sessions
  stored later); choosing Approvals refreshes the inbox.
- Docks whose content the hub adopted (Compare, Variations, Quality, Evaluation, Roles; composer Approvals, Workbench,
  Proposal, Variants) open in Review from `MainWindow::showPanel`, View > Composer workbench, the palette and the AI
  activity view. The page table no longer shows them; the one timeline comparison is the hub's (dockTimelineCompare
  removed). The Panels tab takes hub views from the hub (the hub shows "Show here") and gives them back.
- Palette: `setPanelRoute` (page, Review hub or Panels-tab anchor), `setSettingsRoute` -> `settingsWindowFor(w)->openEntry`
  (or `openSection`). MG-598 `resolvePanel` treats items the hub serves as available.
- Panel help: the Panels tab reuses the dock's MG-599 `PanelHelpHeader` (moved with the content); an anchor whose content
  has none gets a `PanelHelpHeader` for its catalogue id. The four built panels are placed (region locks on Edit,
  arrangement templates and AI work overlay on Arrange as docks with headers from `installPanelHelp`; timeline comparison
  in Review > History, the hub's panel).
- Keyboard map: panel shortcuts of a panel that left its dock keep their scope (`mgKeyScope`, Compare A/B Ctrl+T).

## Tests updated for the hub (each change commented in the test)

test_review_hub (uses the shell's hub), test_dock_consolidation, test_journey_followups, test_composer_journey,
test_composer_accessibility, test_ai_activity_view, test_ai_song_flow, test_palette_catalogue, test_panel_help,
test_role_views_dock, test_professional_mode, test_shell_parity (documented difference), task harness helpers
(composer opened by View > Panels > Composer session; Review views by Ctrl+4 and Alt+<section>), responsive critical
controls (the Review hub scroll area on Analyze and History).

## Not done / limits

- The hub's per-user section preference (`ui/review/section`) is not stored when the shell builds the hub (the wiring's
  preference factory needs `window->studioShell()`, which is not set yet during construction).
- `docs/round3/ux/usability-baseline.json` was re-recorded by the lead on main; not re-recorded here.
