# Outside converge: MG-3030

date 2026-12-24
commit fc642405e1
batch batch-00
outcome converged (0 gaps)

SS = src/gui/studio_shell.cpp; T = tests/gui/test_studio_docks_mg3030.cpp (backlog.cap_3030.ac01_two_panels_docked);
PD = tools/repo_check/checks/panels_docked.cpp (tests/repo_check/batches/mg-3030.cmake). Studio entry points: studio window
start builds the docks (SS:1003-1019 Punch joins, SS:1033-1039 Boundary cadences); View > Panels actions
actionShowBoundaryCadences / actionShowPunchJoins (SS:1878-1881) -> MainWindow::showPanel; Panels tab and command palette.

| Item | (a) caller from entry point (file:line chain) | (b) gate test (name; labels; result) | (c) promise texts; checked? | Gap |
|---|---|---|---|---|
| FR-001 Boundary cadences on Arrange, pro level, keyboard/Panels tab/palette | SS:1033-1039 dock tabified with dockHarmonyLane; barRequested -> goToBar (SS:1038); View > Panels SS:1878-1879; src/shell/layout.cpp:35; src/shell/levels.cpp:77 | backlog.cap_3030.ac01_two_panels_docked; tier_gate; Passed (T:129-191) | "Boundary cadences" label, "Bar 5" status (T:150); palette label (T:191); checked | no |
| FR-002 Punch joins on Edit, follows shared selection, no-range reason | SS:1003-1019 tabified with dockSectionEdit; selection_.subscribe(follow) (SS:1017) -> setScope | backlog.cap_3030.ac01_two_panels_docked; tier_gate; Passed | "Select a range on one track to see its joins." (T:159, :169); "In join:"/"Out join:" (T:167); checked | no |
| FR-003 empty state, help entry, catalogue | src/gui/panel_help.cpp:272-273 (K::NoNotes); resources/ux/ia-catalogue.json:1123, :1155 | governance.ia_catalogue; tier_fast,tier_gate; Passed; docs.ia_catalogue_view, docs.panel_reference; Passed; ux.capability_map; tier_gate; Passed | "No sections yet: add sections in the Section inspector." (T:212); checked | no |
| FR-004 no "Not docked yet" | n/a (comment text); 0 files in src/gui contain it (plain grep in the copy) | governance.panels_docked; tier_fast,tier_gate; Passed | header sentences e.g. src/gui/punch_join_panel.h:5 | no |
| FR-005 repo check, names each finding, no allow-list | n/a (repository check); PD:8-9, :120, :142 | governance.panels_docked; tier_fast,tier_gate; Passed | "panels-docked: unbuilt <file> <class>" (PD:142); checked by self-test (PD:184) | no |
| FR-006 two planted inputs fail | n/a (check self-test) PD:184-203 | governance.panels_docked_selftest; tier_fast,tier_gate; Passed | "panels-docked self-test: OK" | no |
| FR-007 read-only; old layouts keep them hidden | panels read only (song JSON unchanged T:203); old layout T:216-244 | backlog.cap_3030.ac01_two_panels_docked; tier_gate; Passed; core.shell_layout; Passed | none | no |
| FR-008 no mnemonic changes beyond new entries; keyboard.md lists them | View > Panels "Boundary ca&dences", "P&unch joins" (SS:1878-1881); tools/repo_check/data/ux/keyboard.md:341-342 | gui.menu_letters_free; tier_gate; Passed; test_keyboard_action_map; tier_gate; Passed | menu texts; checked by menu-letter checks | no |
| SC-001 0 headers say "Not docked yet" | as FR-004 | governance.panels_docked; Passed | none | no |
| SC-002 both panels open by keyboard, show fixture content | as FR-001/FR-002 (T:148 3 rows, T:171-182 Panels tab Return) | backlog.cap_3030.ac01_two_panels_docked; Passed | as above | no |
| SC-003 check passes on tree, fails on planted (3 of 3) | as FR-005/FR-006 | governance.panels_docked, governance.panels_docked_selftest; Passed | none | no |
| SC-004 saved layouts open unchanged | existing layout tests | core.shell_layout, test_responsive_layout, test_dock_reach, test_dock_consolidation; tier_gate; Passed | none | no |

## Gaps

None. Record note: tasks.md T011 (record the run in quickstart.md) is still open; the tests it names pass in the gate.
tasks.md was left unchanged.
