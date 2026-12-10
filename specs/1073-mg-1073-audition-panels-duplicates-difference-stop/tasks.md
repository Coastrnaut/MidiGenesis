# Tasks: Audition panels: duplicates, difference, stop and refusal journey (MG-1073)

**Input**: Design documents from `specs/1073-mg-1073-audition-panels-duplicates-difference-stop/`
**Prerequisites**: plan.md, spec.md, research.md, data-model.md, contracts/panels.md, quickstart.md

**Tests**: requested (constitution V; spec FR-014/SC-001..005). Qt tests offscreen with a timeout.

**Gate on predecessors**: implementation starts only after MG-1072 is implemented on this branch (its core interfaces
`distinctKey`, `distinctGroups`, `difference`, `rejectAll`, `planAlignedAudition/Switch/Stop` exist and their tests
pass), which in turn waits for MG-1068 to converge.

## Phase 1: Setup

- [X] T001 Confirm MG-1072's core interfaces build on this branch (Release build through the build token) and that `test_ab_audition`, `test_variant_generation_panel` and `test_candidate_decisions_panel` pass before changes (baseline log under the build tree)

## Phase 2: Foundational

- [X] T002 Declare the contract additions in src/gui/ab_audition_controller.h (`setStartBar`, `startBar`, `cancel`, `lastReleaseCount`, `stateWord`), src/gui/variant_generation_panel.h (`ProviderState`, `setProviderState`, `generationAllowed`, `useOfflineEngine`, `summaryText`; rowText columns 4 duplicate and 5 difference) and src/gui/compare_dock.h (`setSideA`) exactly as contracts/panels.md

## Phase 3: User Story 1 - Duplicates and difference (P1) MVP

**Goal**: duplicate marks, summary, difference in words (FR-001..004). **Independent test**: `test_variant_generation_panel`, `test_candidate_decisions_panel`.

- [X] T003 [P] [US1] Write tests first in tests/gui/test_variant_generation_panel.cpp: a dev job of 3 variants with a test generator making variant 2 equal to variant 0 in notes: row 2 column 4 "duplicate of variant 1" (numbered from 1 as in the Variant column), rows 0/1 "distinct", summary "2 distinct of 3 stored"; column 5 matches "+A -R ~M notes, bars F-T" with the values of `VariantJobService::difference`; header texts "Duplicate"/"Difference" and accessible descriptions present; a refused row has empty duplicate/difference cells
- [X] T004 [P] [US1] Write tests first in tests/gui/test_candidate_decisions_panel.cpp: two candidates of one task and base with equal notes: the later row text contains "same notes as candidate <short hash of the earlier>"; a different candidate has no such phrase
- [X] T005 [US1] Implement the Duplicate and Difference columns, their headers and accessible descriptions, and `summaryText()` in src/gui/variant_generation_panel.cpp ("distinct" | "duplicate of variant N" | "distinctness unknown"; "D distinct of S stored" plus ", U unknown" when U > 0)
- [X] T006 [US1] Implement the "same notes as candidate <short hash>" phrase in src/gui/candidate_decisions_panel.cpp (same task, same base revision, equal `orch::distinctKey` of the candidate versions, earliest candidate named) and the same phrase in the compare dock status for the opened candidate in src/gui/compare_dock.cpp
- [X] T007 [US1] Build and run the two tests (offscreen, timeout) through the tokens; log under the build tree

## Phase 4: User Story 2 - Aligned audition, switch, stop and cancel (P1)

**Goal**: start bar, releases, all-notes-off, cleared preview (FR-005..009, FR-004a; R8F20-AC03 UI). **Independent test**: `test_ab_audition`.

- [X] T008 [P] [US2] Write tests first in tests/gui/test_ab_audition.cpp, printing `R8F20-AC03`: a pair with different tempo maps; `setStartBar(5)` then play: both sides' positions map to bar 5 beat 1; switch mid-note with external output on a MockMidiPort: the port log shows note-offs for the sounding notes and a reset before the other side starts; switch to the active side: no new log entries; Stop: log shows all-notes-off on every channel of the pair, position back at bar 5, `stateWord()` "stopped", `lastReleaseCount()` equals the plan's releases; Cancel: unloaded, `play()` refused with `ab.not_loaded`, `stateWord()` "cleared"; start bar beyond the end refused, previous bar kept; panel controls "Start at bar n&umber", "&Stop", "&Quit preview" (Cancel) exist, Escape cancels, state text says "from bar 5"; compare dock `setSideA(<other candidate>)` labels both sides and `setSideA("")` restores the base; edge cases: `MockMidiPort::unplug()` before Stop (the in-app stop still completes, the state text names the output error, Cancel still clears) and `invalidate()` while playing (Stop and Cancel still release and clear)
- [X] T009 [US2] Implement in src/gui/ab_audition_controller.cpp: start bar via `planAlignedAudition`, play from the origin, releases via `planAlignedSwitch` before the existing boundary stop, `stop()` via `planAlignedStop` with the external safe reset and the origin reset, `cancel()` unloading the pair, `ab.not_loaded` refusals, `stateWord()`/`lastReleaseCount()`
- [X] T010 [US2] Implement the panel controls, mnemonics, Escape shortcut and state words in src/gui/ab_audition_panel.cpp
- [X] T011 [US2] Implement `setSideA` and the side labels in src/gui/compare_dock.cpp
- [X] T012 [US2] Build and run `test_ab_audition` (offscreen, timeout, RUN_SERIAL as registered) through the tokens

## Phase 5: User Story 3 - Refusal journey (P2)

**Goal**: provider state, no call, no retry, explicit offline (FR-010..012, FR-015; R8F20-AC05 UI). **Independent test**: `test_variant_generation_panel` refusal cases.

- [X] T013 [P] [US3] Write tests first in tests/gui/test_variant_generation_panel.cpp, printing `R8F20-AC05` and naming the X06 follow-up MG-1078: a provider engine with a counting mock generator; state Unavailable("not configured"): Generate disabled, reason in status, `generate()` false, call count 0, job count unchanged; ConsentDenied: same with "consent denied"; a running provider job (mock returning a provider error code) stops with the code on the row and no further calls; host sets Unavailable mid-job: remaining rows not run (cancelled), no further calls; `useOfflineEngine()` (button "&Use offline engine", Alt+U): engine label "offline native engine (no provider request)", status announces the person's choice, next `generate()` uses the native generator; the state is ignored for the native engine; read-only reason takes precedence
- [X] T014 [US3] Implement `ProviderState`, `setProviderState`, `generationAllowed`, the disabled Generate/Continue with the reason, the mid-job stop through the existing cancel path, and `useOfflineEngine` with the announced status in src/gui/variant_generation_panel.cpp
- [X] T015 [US3] Build and run `test_variant_generation_panel` through the tokens

## Phase 6: Polish

- [X] T016 Check that no new code path writes the workspace (review the diff of the five files for service writes; only the existing decision actions write)
- [X] T017 After the final `git merge`, run the targeted tests: the three GUI tests, `^(governance|docs)\.`, the studio suite tests touched by src/gui changes (`test_composer_journey` and the compare/decisions tests registered from tests/candidate_comparison.cmake and tests/candidate_decisions.cmake); record inherited failures against the brief's known list
- [X] T018 Save the evidence logs (build, targeted ctest) under the build tree and name them in the commit message

## Dependencies

- MG-1072 implemented → T001 → T002 → US1, US2, US3 (independent of each other; US1 and US3 share the variant panel file, so T005 and T014 run in sequence).

## Parallel examples

- T003, T004, T008 and T013 (test files) can be written in parallel; T009/T010 (A/B files) in parallel with T005 (variant panel).

## Implementation strategy

MVP = US1 (duplicates and difference), then US2 (AC03 UI), then US3 (AC05 UI state; X06 spy by MG-1078).

## Implement record (2026-12-10)

- Targeted run (build/logs/r8-1073-ct-targeted.log, 433 tests: the three GUI tests, composer journey/accessibility,
  focus, keyboard map, shortcut help, journey follow-ups, loop region, audio integration, task harness, the
  comparison/decision core tests, core.variant_distinct/variant_jobs/audition_align, `^(governance|docs)\.`): all
  pass except the brief's known list (r6_cli_reference_complete, r6_evidence_build_record, r6_studio_client_catalog,
  r8_dispositions, r8_loc_census, r8_repo_check_subcommands, r8_module_edges, r6_studio_catalog_docs,
  r6_studio_cli_reference) and two caused here and fixed: governance.r6_repo_check_helpers (ux-capability orphans for
  the six new controls; capability-map rows added) and governance.temp_leak (failed only because of it). Rerun
  build/logs/r8-1073-ct-rerun.log and r8-1073-ct-ux.log: pass, ux.inventory_drift after regenerating the inventory
  (inherited MainWindow::exportBundleTo QMessageBox entry).
- Evidence logs: build/logs/r8-1073-build6.log (build), r8-1073-ct4.log (three GUI tests with R8F20-AC02/AC03/AC05 lines).
- Decisions (reversible lead-agent defaults): mnemonics Alt+U/Alt+S/Alt+Q instead of Alt+T/Alt+N (menu-bar keys);
  duplicate numbering from 1; setStartBar stops playback and moves to the new origin; stateWord adds "paused" and
  "not loaded"; Escape handled in the panel's keyPressEvent (no new QShortcut, so the keyboard action map is unchanged).
