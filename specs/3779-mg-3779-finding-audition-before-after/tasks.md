# Tasks: Audition a finding before and after its repair (MG-3779)

**Input**: spec.md, plan.md, contracts/finding-audition.md, data-model.md

## Phase 1: Foundational

- [ ] T001 Add FindingAudition and planFindingAudition (refusal order finding.no_location, then the requestRepair refusals; startBar = tickToBar(startTick).bar + 1; lastBar = tickToBar(endTick - 1).bar + 1; one sentence) to include/midigenesis/shell/findings_repair.h and src/shell/findings_repair.cpp
- [ ] T002 Add Qt-free cases for planFindingAudition (planned bars and diff, end on a bar line, song-wide refused, locked refused, song unchanged) as mode `audition` of tests/core_standalone/findings_repair_check.cpp and register core.finding_audition_plan in tests/findings_repair.cmake

## Phase 2: User Story 1 - hear a finding before and after its repair (P1)

- [ ] T003 [US1] Create the panel src/gui/finding_audition_panel.h and src/gui/finding_audition_panel.cpp: findings list (code, location, message), "&Audition before and after repair" (enabled only with a selection), result sentence, embedded AbAuditionPanel; auditionSelected() loads A = song and B = repaired copy with labels "before repair"/"after repair", start bar and loop (lead-in/out 1); a refusal is stated and the controller is untouched
- [ ] T004 [US1] Write tests/gui/test_finding_audition.cpp slot beforeAfterAtLocation (offscreen, TransportService without a device): a hanging note in bar 3; audition loads both sides at bar 3, loop over the finding's bars, labels, only the named note differs, a switch keeps the position, the song unchanged; a locked note and a song-wide finding are refused and the earlier audition stays; the empty list disables the button
- [ ] T005 [US1] Register gui.critique.finding_audition_before_after (mg_studio_tests test_finding_audition beforeAfterAtLocation, RESOURCE_LOCK qt-offscreen, offscreen environment) in tests/qt/CMakeLists.txt

## Phase 3: Polish

- [ ] T006 Check the dropped list, honesty and interface index governance checks. The panel is not yet docked in a studio window (the host supplies the song and findings, Clarifications), so the user guide is unchanged; docking it in the Review page's Compare tabs (the published song and its inspector findings, refreshed on each new revision) is a follow-up for the lead (analyze finding G1)
- [ ] T007 Build mg_core_tests and mg_studio_tests and run the quickstart.md tests

## Dependencies

T001 -> T002; T001 -> T003 -> T004 -> T005 -> T006 -> T007. MVP: T001-T005.
