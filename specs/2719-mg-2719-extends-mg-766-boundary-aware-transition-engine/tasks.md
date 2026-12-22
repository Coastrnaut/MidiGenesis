# Tasks: MG-2719 regenerated spans know their place in the form

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/regen-form.md

## Phase 1: Setup

- [x] T001 Write RESUME.md in specs/2719-mg-2719-extends-mg-766-boundary-aware-transition-engine/ (done, next, commands)

## Phase 2: Foundational

- [x] T002 Add `RegenFormPosition`, `regenFormPosition(song, startBar, endBar)` and `shapeRegenBoundary(...)` in include/midigenesis/generators/regen_form.h and src/generators/regen_form.cpp (Qt-free; section name = label, else type; reasons exactly "shaped" | "not on a section boundary" | "no following section" | "no sections"; no random draws)
- [x] T003 Add `bool formAware = false` to RegenSpec and `formSection`, `formNext`, `formBoundary` to RegenReport in include/midigenesis/generators/edit.h

## Phase 3: User Story 1 - form cue for the engine (P1)

- [x] T004 [US1] In src/generators/edit.cpp, with spec.formAware, compute the position once and set `in.form = pos.cue` before `reg.run`; fill the report fields and append the log line "form: <section> -> <next|none> (<reason>)"
- [x] T005 [US1] Test program tests/core_standalone/mg2719_regen_form_check.cpp mode ac01: report names verse 1 of 3 with tension; flag off equals the pre-feature regeneration event for event; a tension-reading engine differs with the flag and repeats per seed

## Phase 4: User Story 2 - named boundary shaping (P1)

- [x] T006 [US2] In src/generators/edit.cpp, after the protection filter, call `shapeRegenBoundary` on the candidates of each track when the flag is set
- [x] T007 [US2] Mode ac02 in tests/core_standalone/mg2719_regen_form_check.cpp: drums fill ramp non-decreasing, same note count, body before the fill bar equals the unshaped run; pitched last note next to the arrival root held to the boundary; inside-section span not shaped; last-section end not shaped; no sections reason

## Phase 5: User Story 3 - held-out guard (P2)

- [x] T008 [US3] Extend tier A (regen_form.cpp, regen_form.h) and tier B (src/generators/edit.cpp) in tests/r6/boundary_transitions/heldout_check.cmake; add an optional `-DEXTRA_TIER_A=` file (tests/r6/boundary_transitions/mg2719_heldout_adjacent.cmake passes a planted copy of regen_form.cpp that must be reported)
- [x] T009 [US3] Register backlog.r8_446.ac01, ac02 (program) and ac03 (guard run plus planted run) in tests/core/CMakeLists.txt

## Phase 6: Polish

- [x] T010 Reconfigure, build mg_core_tests, run `^(backlog\.r8_446\.|core\.r6_boundary_transitions|governance\.r6_boundary_transition_heldout|governance\.(interface_index|r6_test_honesty|gate_core_step_dropped_list)$)` plus the regeneration tests; add sorted core-step rows in tests/governance/gate_core_step/core-step-dropped-tests.tsv if dropped
- [x] T011 Planted faults: flag ignored (ac01 fails), shaping skipped (ac02 fails), planted held-out call (ac03 fails); revert

## Dependencies

T002-T003 before US1/US2; US3 independent of US1/US2 except T008 needs T002's files.
