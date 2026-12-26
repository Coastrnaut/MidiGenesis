---
description: "Task list for MG-3030 No studio panel left undocked"
---

# Tasks: MG-3030 No studio panel left undocked

**Input**: specs/3030-mg-3030-cap-gui-studio-studio-screen-eng/ (spec.md, plan.md, research.md, data-model.md, contracts/panels-docked-check.md)
**Tests**: required; written first.

**Feature CTest regex**: `^(governance\.panels_docked(_selftest)?|backlog\.cap_3030\..*|governance\.ia_catalogue(_negative)?|docs\.ia_catalogue_view|docs\.panel_reference(_negative)?|ux\.capability_map(_negative)?|core\.shell_layout|core\.shell_levels|test_studio_pages|gui\.menu_letters_free)$`

Tests:
- `governance.panels_docked`, `governance.panels_docked_selftest` (new, tests/repo_check/batches/mg-3030.cmake)
- `backlog.cap_3030.ac01_two_panels_docked` (mg_studio_tests `test_studio_docks_mg3030`, offscreen)

**Planted faults** (the self-test and the GUI test must reject each):
- PF-1: a header comment "Not docked yet." (self-test case 1).
- PF-2: `class GhostPanel : public QWidget` built nowhere (case 2).
- PF-3: GhostPanel built only under tests/ (case 3, still a finding).
- PF-4 (GUI): the studio built without the Punch joins dock (test hook): the GUI slot fails.

## Phase 1: Setup

- [X] T001 Read src/gui/boundary_cadence_panel.h/.cpp, src/gui/punch_join_panel.h/.cpp, src/gui/studio_shell.cpp:960-1060, src/shell/layout.cpp:1-80, src/shell/levels.cpp:60-90, src/gui/panel_help.cpp:190-240, the dock:dockAlbum and dock:dockHarmonyLane entries of resources/ux/ia-catalogue.json, tools/repo_check/checks/temp_cleanup.cpp (subcommand pattern), tools/repo_check/checks/ia_catalogue.cpp:1-40 and panel_reference.cpp:1-30; no change

## Phase 2: User Story 2 - The check, and no stale notes (P1) - split 3030a

**Independent test**: `governance.panels_docked_selftest`, then `governance.panels_docked`

- [X] T002 [US2] Write tools/repo_check/checks/panels_docked.cpp per contracts/panels-docked-check.md: plain text matching only (no regex): lowercase comment lines of src/gui/*.h for "not docked yet"; a `class <X>Panel` followed by " :" or " final :" is a definition; search the other src/gui/*.cpp files for "new <X>(", "make_unique<<X>>", "make_shared<<X>>"; `--self-test` with planted cases 1-5 in a private temporary folder removed afterwards; register with MG_REPO_CHECK(panels_docked, "panels-docked", ...) Done 2026-12-22 with six planted cases: a plain-text prediction on the tree found the experiment monitor panel built only as a local object in src/gui/main.cpp, so a local object at the start of a statement counts as built (spec FR-005, Clarifications, contract and research R5 amended); case 6 shows a pointer or return type does not.
- [X] T003 [US2] Create tests/repo_check/batches/mg-3030.cmake: `mg_add_repo_check(NAME governance.panels_docked CHECK panels-docked PASS_REGULAR_EXPRESSION "panels docked: [0-9]+ panels, [0-9]+ headers, 0 findings")` and `mg_add_repo_check(NAME governance.panels_docked_selftest CHECK panels-docked ARGS --self-test PASS_REGULAR_EXPRESSION "panels-docked self-test: OK")`
- [X] T004 [P] [US2] Rewrite the "Not docked yet" sentence in the 34 hosted panel headers listed in research.md R1 (src/gui/agent_filters_panel.h ... src/gui/track_manager_panel.h) to one sentence naming where each is shown (for example "Shown in the composer tabs (Regions)."); comment text only Done for all 36 headers (the 34 hosted panels plus the two docked here); the prediction finds 0 notes and 0 unbuilt panels.

## Phase 3: User Story 1 - Dock the two panels (P1) - split 3030b

**Independent test**: `backlog.cap_3030.ac01_two_panels_docked`

- [X] T005 [US1] Write tests/gui/test_studio_docks_mg3030.cpp (offscreen studio window, professional level): findChild<QDockWidget*>("dockBoundaryCadences") and ("dockPunchJoins") exist, are tabified with dockHarmonyLane / dockSectionEdit, can be shown by the Panels tab entry with the keyboard and are listed in the command palette by their names; with a three-section fixture song, Boundary cadences lists 3 rows and choosing one moves the song position to its bar; Punch joins with a range on one track shows both joins, without a range shows "Select a range on one track to see its joins."; at the simple level both are hidden; a layout saved before the change opens with both hidden; PF-4. Register `add_test(NAME backlog.cap_3030.ac01_two_panels_docked COMMAND mg_studio_tests test_studio_docks_mg3030)` in tests/qt/CMakeLists.txt with the offscreen ENVIRONMENT and TIMEOUT 300 Done; PF-4 removes the Punch joins dock from a built window (no product test hook) and checks that the same reach check names it; the old-layout case writes a layout from a window without the two docks.
- [X] T006 [US1] In src/gui/studio_shell.cpp beside the Harmony lane dock (line 982): `shellDock(w_, new BoundaryCadencePanel(w_->document(), w_), tr("Boundary cadences"), "dockBoundaryCadences", Qt::BottomDockWidgetArea)` tabified with dockHarmonyLane, barRequested -> `w_->goToBar(bar)`; beside the Section inspector (line 980): `shellDock(w_, new PunchJoinPanel(w_->document(), w_), tr("Punch joins"), "dockPunchJoins", Qt::RightDockWidgetArea)` tabified with dockSectionEdit, setScope from the shared selection on every selection change (the signal the Section inspector follows), and the empty text when there is no range (add it in src/gui/punch_join_panel.cpp) Done; View > Panels gets Boundary ca&dences and P&unch joins (D and U were free in that menu, keyboard.md).
- [X] T007 [US1] Add `{"dockBoundaryCadences", "Boundary cadences", PanelArea::Bottom, true}` and `{"dockPunchJoins", "Punch joins", PanelArea::Right, true}` to src/shell/layout.cpp (panel list and the professional list at line 72); add "dock:dockBoundaryCadences" and "dock:dockPunchJoins" to catalogueItems() in src/shell/levels.cpp; add `{"dock:dockBoundaryCadences", K::NoNotes, nullptr}` and `{"dock:dockPunchJoins", K::NoNotes, nullptr}` to src/gui/panel_help.cpp (EmptyKind has Never, NoWorkspace, NoNotes, NoLibrarySongs; the no-range text is the panel's own state inside a song with notes, not a new kind)
- [X] T008 [US1] Add two entries to resources/ux/ia-catalogue.json modelled on dock:dockHarmonyLane (kind dock, shells studio2, task arrange / edit, primary false, current "Shown on the Arrange page (professional level) (MG-3030)" / "Shown on the Edit page (professional level) (MG-3030)", home contextual arrange/lanes / edit/right); regenerate tests/resources/generated/engineering/rounds/round4/ux/ia-catalogue.md with `mg_repo_check ia-catalogue --write-md` and panel-reference.md with `mg_repo_check panel-reference --write`; if ux.capability_map or governance.ia_catalogue reads a GUI inventory fixture, update it with its documented command and name the fixture change in the commit Done; the catalogue and panel reference pages were regenerated with a copy of the existing mg_repo_check (generator code unchanged since 12-12): 259 items, 0 defects; 167 entries, 0 defects. ux-capability (the same copy): 0 orphans, 0 stale; the capability map rows of the two docks, their actions and the five panel controls were updated.

## Phase 4: Polish

- [X] T009 Run gui.menu_letters_free and test_keyboard_action_map; add the two panels to tools/repo_check/data/ux/keyboard.md only if the Panels tab entries are listed there Done by reading: keyboard.md lists the two new View > Panels entries (Alt+V, P, D and Alt+V, P, U); the gui.menu_letters_free and keymap runs wait for the combined build.
- [X] T010 Add rows for new tests dropped by the gate core filter to tests/governance/gate_core_step/core-step-dropped-tests.tsv (sorted), if the filter drops them Checked: the list has no governance.* row (the repo-check governance tests are not dropped by the core filter) and backlog.cap_3030.* is a Qt test of the full build; no row needed.
- [x] T011 Run the feature CTest regex through the test token; record the results in quickstart.md Pending: no build or test run in the slot (lead, 2026-12-22 evening); the branch goes to one combined build (a77082abc298e8674). (reader judge C, 2026-12-24: right; gate 3 20261224T145510Z; results in quickstart.md)

## Dependencies

- T002 before T003; T003 runs green only after T004 and T006 (both panels built); T005 before T006-T008.
- 3030a (T002-T004) and 3030b (T005-T008) touch disjoint files except that governance.panels_docked passes only once 3030b lands: merge 3030b first, or land 3030a with the check registered after 3030b.

## Parallel examples

- T004 (34 comment edits) beside T002 (new check file).

## Implementation strategy

MVP = 3030b (the two docks), then 3030a (the check). About 3.5 h; split as proposed.

## Phase 5: Convergence

- [X] T012 Show "No sections yet: add sections in the Section inspector." in src/gui/boundary_cadence_panel.cpp when the song has notes but no section ends, and check it in tests/gui/test_studio_docks_mg3030.cpp per US1/AC4 (partial) Done 2026-12-22 (the report is empty without sections, src/analysis/section_cadence readAll skips no section); its run waits for the combined build.

## Convergence table (read 2026-12-22, not yet run: the slot may not build or test now)

| Item | Where it is met | Test | Gap |
|------|-----------------|------|-----|
| FR-001 Boundary cadences on Arrange, tabbed with the Harmony lane, professional, keyboard, Panels tab, palette | src/gui/studio_shell.cpp:1029, :1823; src/shell/layout.cpp:35, :75; resources/ux/ia-catalogue.json:1123 | test_studio_docks_mg3030 twoPanelsDocked (:125) | run pending |
| FR-002 Punch joins on Edit beside the Section inspector, following the shared selection | src/gui/studio_shell.cpp:1006-1017; src/gui/punch_join_panel.cpp:41 | twoPanelsDocked (range set, cleared) | run pending |
| FR-003 empty states, help rows, catalogue entries | src/gui/panel_help.cpp:272-273; src/gui/boundary_cadence_panel.cpp:49; src/shell/levels.cpp:77; ia-catalogue.md and panel-reference.md regenerated | twoPanelsDocked (no-sections sentence); governance.ia_catalogue, docs.panel_reference | run pending |
| FR-004 no "Not docked yet" note | 36 src/gui headers rewritten | governance.panels_docked | run pending (prediction: 0 notes) |
| FR-005 the check, no allow-list | tools/repo_check/checks/panels_docked.cpp; tests/repo_check/batches/mg-3030.cmake | governance.panels_docked | run pending (prediction: 72 panels, 0 unbuilt) |
| FR-006 planted inputs fail | panels_docked.cpp self-test cases note, unbuilt, tests-only, not-a-build | governance.panels_docked_selftest | run pending |
| FR-007 read only; old layouts keep them hidden | src/gui/studio_shell.cpp:187, :1592-1594 | twoPanelsDocked (song unchanged), oldLayoutKeepsThemHidden (:212) | run pending |
| FR-008 menu letters, keyboard.md | studio_shell.cpp:1823-1826 (D, U); tools/repo_check/data/ux/keyboard.md | gui.menu_letters_free, test_keyboard_action_map | run pending |
| SC-001 36 -> 0 notes | as FR-004 | governance.panels_docked | run pending |
| SC-002 2 of 2 docks open by keyboard with content | as FR-001/FR-002 | twoPanelsDocked | run pending |
| SC-003 3 of 3 outcomes | as FR-005/FR-006 | both governance tests | run pending |
| SC-004 old layouts unchanged | studio_shell.cpp:1592 hides only the two new docks | oldLayoutKeepsThemHidden; test_studio_pages layoutPerPageAndLevel | run pending |
| AC-1 (US1 1-4, US2 1-3), PF-4 | as above; PF-4 removes the dock from a built window | plantedMissingDock (:244) | run pending |
