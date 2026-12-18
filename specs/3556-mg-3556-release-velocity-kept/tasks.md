# Tasks: Note release velocity is kept

**Input**: Design documents from `specs/3556-mg-3556-release-velocity-kept/`
**Tests**: requested by the acceptance (one round-trip case).

## Phase 1: Foundational

- [X] T001 Add `int releaseVelocity = 0;` to `Note` in include/midigenesis/core/score.h ("0 = none (written as 64); else 1..127")
- [X] T002 Stored form in src/core/score.cpp: write a ninth note value only when `releaseVelocity != 0`; read it when present, refusing values outside 1..127 with `schema.note`; range check 0..127 in src/core/validate.cpp (`score.invalid_velocity`)
- [X] T003 Register `release_velocity_check` (tests/core_standalone/release_velocity_check.cpp, mg_core) as `core.release_velocity_round_trip` in tests/core/CMakeLists.txt

## Phase 2: User Story 1 - an imported note keeps its release velocity (P1)

- [X] T004 [US1] `ImportOptions::keepReleaseVelocity` (default off) in include/midigenesis/midi/smf.h; in src/midi/smf.cpp `smfToComposition` set the note's value from a 0x80 note-off whose value is not 0 and not 64 when the option is on, and count it as lost only when off
- [X] T005 [US1] Writer in src/midi/smf.cpp `compositionToSmf`: the note-off carries `releaseVelocity` or 64
- [X] T006 [US1] `OpenOptions::keepReleaseVelocity` in include/midigenesis/midi/song_open.h, passed on in src/midi/song_open.cpp
- [X] T007 [US1] Ask for it in src/cli_ws/ws_cli.cpp (`midigenesis_ws import`) and src/gui/mainwindow.cpp (`importMidiFileCommand`)
- [X] T008 [US1] Round-trip case in tests/core_standalone/release_velocity_check.cpp: note-offs 20, 110, 64 read with the option; edit (move, transpose) keeps 20; JSON save and open keeps 20 and 110; export carries 20, 110 and 64; the lost count is 0

## Phase 3: User Story 2 - nothing else changes (P1)

- [X] T009 [US2] Cases in tests/core_standalone/release_velocity_check.cpp: the same file without the option gives no values and the lost count 2; a song without values stores eight-value notes and exports 64 everywhere

## Phase 4: Polish

- [X] T010 Build Release through the build token; run the new test, the import, smf, workspace import and studio import tests, the golden, pin and regression checks; then `ctest --preset agent-ninja-product`

## Dependencies

T001 → T002 → T003 → T004 → T005 → T006 → T007 → T008 → T009 → T010.

## Converge (2026-12-18)

All FR-001..FR-007 and SC-001..SC-003 are built and measured: `core.release_velocity_round_trip` (import with and without the option, move and transpose, JSON save and open, export 20/110/64, eight-value notes and 64 without values) and `backlog.mg_1604.release_velocity_is_named` (the loss is still named for every other reader) pass; the targeted run (100 tests) and `ctest --preset agent-ninja-product` (2388 tests; the one failure was MG-3560's sort order, fixed) pass. Follow-up 2026-12-18 (lead): the refusal of a stored value outside 1..127 (0, 128, -1 give `schema.note`) is now a case in the same test. No unbuilt work remains.
