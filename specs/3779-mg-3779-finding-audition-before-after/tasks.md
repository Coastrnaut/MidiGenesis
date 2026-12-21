# Tasks: Audition a finding before and after its repair (MG-3779)

**Input**: spec.md, plan.md, contracts/finding-audition.md, data-model.md

## Phase 1: Foundational

- [X] T001 Add FindingAudition and planFindingAudition (refusal order finding.no_location, then the requestRepair refusals; startBar = tickToBar(startTick).bar + 1; lastBar = tickToBar(endTick - 1).bar + 1; one sentence) to include/midigenesis/shell/findings_repair.h and src/shell/findings_repair.cpp
- [X] T002 Add Qt-free cases for planFindingAudition (planned bars and diff, end on a bar line, song-wide refused, locked refused, song unchanged) as mode `audition` of tests/core_standalone/findings_repair_check.cpp and register core.finding_audition_plan in tests/findings_repair.cmake

## Phase 2: User Story 1 - hear a finding before and after its repair (P1)

- [X] T003 [US1] Create the panel src/gui/finding_audition_panel.h and src/gui/finding_audition_panel.cpp: findings list (code, location, message), "&Audition before and after repair" (enabled only with a selection), result sentence, embedded AbAuditionPanel; auditionSelected() loads A = song and B = repaired copy with labels "before repair"/"after repair", start bar and loop (lead-in/out 1); a refusal is stated and the controller is untouched
- [X] T004 [US1] Write tests/gui/test_finding_audition.cpp slot beforeAfterAtLocation (offscreen, TransportService without a device): a hanging note in bar 3; audition loads both sides at bar 3, loop over the finding's bars, labels, only the named note differs, a switch keeps the position, the song unchanged; a locked note and a song-wide finding are refused and the earlier audition stays; the empty list disables the button
- [X] T005 [US1] Register gui.critique.finding_audition_before_after (mg_studio_tests test_finding_audition beforeAfterAtLocation, RESOURCE_LOCK qt-offscreen, offscreen environment) in tests/qt/CMakeLists.txt

## Phase 3: Polish

- [X] T006 Check the dropped list, honesty and interface index governance checks. The place in the studio window is Phase 4
- [X] T007 Build mg_core_tests and mg_studio_tests and run the quickstart.md tests

## Phase 4: The place in the studio (FR-009, FR-010, 2026-12-21)

- [ ] T008 [US1] Keep the import report with the song that is open (loadSong takes it; importReport()) in src/gui/document.h, src/gui/document.cpp and src/gui/mainwindow.cpp
- [ ] T009 [US1] Give the panel a source, renewed when it is shown and when the song changes, turn off accept in its embedded A/B panel with the reason, and give its four keys their own action ids and the scope of the Roles dock in src/gui/finding_audition_panel.h, src/gui/finding_audition_panel.cpp and tools/repo_check/data/ux/keyboard.md
- [ ] T010 [US1] Add the song-wide tab "Finding audition" to the Roles dock, also without a workspace, in src/gui/role_views_host.h and src/gui/role_views_host.cpp, and the action View > Roles > Finding audition in src/gui/studio_shell.cpp; level, help and catalogue rows in src/shell/levels.cpp, src/gui/panel_help.cpp and resources/ux/ia-catalogue.json
- [ ] T011 [US1] Test openedFromTheStudioMenu in tests/gui/test_finding_audition.cpp through the real studio window; register gui.critique.finding_audition_in_the_studio in tests/qt/CMakeLists.txt
- [ ] T012 Replace the four "Not yet placed" rows in tools/repo_check/data/ux/capability-map.md; regenerate the window inventory, the panel reference and the catalogue page; run mg_repo_check ux-capability (0 orphans, 0 defects)
- [ ] T013 Show that the test fails when the studio gives the panel no source, restore the code and record it in quickstart.md

## Dependencies

T008 -> T009 -> T010 -> T011 -> T012 -> T013 (after T007). T001 -> T002; T001 -> T003 -> T004 -> T005 -> T006 -> T007. MVP: T001-T005.
