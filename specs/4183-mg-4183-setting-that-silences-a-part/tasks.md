# Tasks: A setting that leaves a part without notes is named (MG-4183)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/note.md

## Phase 1: Setup

- [X] T001 Bind MG-4183 and create the spec folder specs/4183-mg-4183-setting-that-silences-a-part (mg_ledger bind)

## Phase 2: Foundational

- [X] T002 Add include/midigenesis/mgl/silent_cells.h and src/mgl/silent_cells.cpp: `energyEntry(cell, role)` (the ARRANGE ENERGY entry: PARAM energy_entry, else 0.4 for pad, strings, arpeggio, winds, brass, percussion) and `silencedCellDiagnostics(doc, a)` (DENSITY 0 engine cells, not muted, not ENERGY-rested)
- [X] T003 Use `energyEntry` for the rest rule in src/mgl/compiler.cpp (same values, same order)

## Phase 3: User Story 1 - The part that a setting silences is named (P1)

- [X] T004 [US1] Call `silencedCellDiagnostics` beside `pickupDiagnostics` in src/mgl/compiler.cpp and src/mgl/preview.cpp
- [X] T005 [US1] In src/mgl/compiler.cpp count the engine notes after the cut to the section; after DENSITY and ENERGY thinning, when they were above 0 and none is left and the cell's DENSITY is not 0, add the note naming DENSITY d or ARRANGE ENERGY e and the count
- [X] T006 [US1] Register `mgl.compile.setting_silences` (note) in src/mgl/diagnostic_registry.cpp and its census sample in src/mgl/diagnostic_census.cpp
- [X] T007 [P] [US1] Write tests/core_standalone/setting_silences_check.cpp mode `named` (DENSITY 0 track and IN override, compile and checkPlan, one note per cell with the track's line, ENERGY thinning at compile) and mode `planted` (a check that names nothing fails)
- [X] T008 [US1] Write tests/cli/setting_silences.cmake: `midigenesis mgl compile` and `mgl validate` print the note, exit 0; planted run (output with the note removed) fails

## Phase 4: User Story 2 - Nothing else changes (P1)

- [X] T009 [US2] Mode `same` in tests/core_standalone/setting_silences_check.cpp: the compiled notes of the test plans equal those of the same plans with the check removed from the diagnostics only; tests/cli/setting_silences.cmake compares the MIDI bytes with the sha the build without this change writes (taken from the batch Q try build)

## Phase 5: User Story 3 - A part meant to rest is not named (P2)

- [X] T010 [US3] Mode `rest` in tests/core_standalone/setting_silences_check.cpp: MUTE, not in SECTIONS, ENERGY-rested, THEME cell with DENSITY 0, an engine that writes nothing: no note

## Phase 6: User Story 4 - The same text everywhere (P2)

- [X] T011 [US4] Mode `named` also compares the text from compile and from checkPlan (the check behind mgl validate, MCP mgl_validate and the studio)

## Phase 7: Polish

- [X] T012 Register the tests in tests/core/CMakeLists.txt and tests/cli/CMakeLists.txt with core-step rows; one sentence in docs/mgl/README.md
- [x] T013 After the build: regenerate resources/mgl/diagnostics.json, tests/r6/mgl/diagnostics/locator-baseline.json and tests/resources/generated/engineering/rounds/round6/mgl-diagnostic-quality.md with their write modes, and tests/test-audit.tsv; run the tests

## Dependencies

T002 -> T003, T004, T005; T006 before T013; tests T007-T011 any time after T002.

## Phase: the reader's findings of 22 December

- [x] T014 [US1] Name a DENSITY above 0 that empties a part in the tests (DENSITY 0.01 in tests/core_standalone/setting_silences_check.cpp mode named and in tests/cli/setting_silences.cmake, with its MIDI bytes against the build without MG-4183)
- [x] T015 [US2] Record OLD_SHA in tests/cli/setting_silences.cmake from the batch Q try build without MG-4183 (C:/GIT/MidiGenesis-tmp/q-try-9ad061f557)
- [x] T016 [US3] Settle FR-002 against FR-004 (a DENSITY 0 cell is named whatever its engine writes) and test it in mode rest
  Note (builder, 2026-12-31): the cases of T014 to T016 have been in the two test files since 3d7dcdce92, and the lists of T013 hold the code. They wait only for a reader.
- [x] T017 [US1] [US3] Research's two sentences of 2026-12-25: the ENERGY hint of its own (mode named), and no note where a PATCH adds a NOTE to the track in that section (mode rest) (written 2026-12-31, not built or run yet)
