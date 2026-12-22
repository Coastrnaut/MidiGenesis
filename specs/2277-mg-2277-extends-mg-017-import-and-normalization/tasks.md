# Tasks: Correct imported notation without changing timing (MG-2277)

**Input**: Design documents from `specs/2277-mg-2277-extends-mg-017-import-and-normalization/`
**Prerequisites**: plan.md, spec.md, research.md, data-model.md, contracts/notation-correction.md, quickstart.md

**Tests**: requested by the spec (FR-008, test `backlog.r8_004.ac01`).

## Phase 1: Setup

- [X] T001 Declare `NotationMeter`, `NotationCorrection` (optional key, optional meter), `CorrectionOutcome` (applied, changed, code, reason, changes) and `correctNotation(Composition&, const NotationCorrection&)` in include/midigenesis/analysis/notation_correction.h (Qt-free, contract link)
- [X] T002 Add src/analysis/notation_correction.cpp to the mg_core sources (CMake list of the analysis module)

## Phase 2: User Story 1 - correct key and meter, timing unchanged (P1)

**Goal**: FR-001..FR-007, FR-009, FR-010.
**Independent Test**: `backlog.r8_004.ac01`.

- [X] T003 [US1] Key correction in src/analysis/notation_correction.cpp: refuse `notation.bad_key` for "tonic 0..11" violations and scales unknown to the theory library; set the key and mark it declared; an undeclared key set to the same value counts as a change (FR-010)
- [X] T004 [US1] Meter correction in src/analysis/notation_correction.cpp: build a new time map with the old tempos and the new opening meter, using the time map's own rule ("numerator 1..64, denominator a power of two <= 64 dividing 4 x PPQ") and returning `notation.bad_meter` on refusal (FR-009)
- [X] T005 [US1] Re-anchor later meter changes, key changes and section bounds by their unchanged tick to the bar starting there; refuse `notation.would_move` naming the item and its bar when a tick falls inside a bar (FR-004); work on a copy and assign it back only when every check passes (SC-002)
- [X] T006 [US1] Outcome lines in src/analysis/notation_correction.cpp: "opening key set to ...", "opening meter set to N/D", re-anchor lines, "chord labels are kept as imported" when chords exist; "The song already has this notation; nothing was changed." for a no-op (FR-006)
- [X] T007 [US1] Test program tests/core_standalone/mg2277_notation_correction.cpp: build SMF bytes (480 PPQ, 3/4 then 4/4 at tick 5760, two tempos, a held note), read them with the MG-017 importer and check its pairing first (FR-008); then key-only, meter 3/4 -> 4/4, meter 3/4 -> 6/8 (spec scenario 2), a moving meter (5/4) refused, bad keys and meters refused, a no-op, and a file without a key signature; compare every note, tempo, chord and event tick, and the whole song text for refusals
- [X] T008 [US1] Register `mg2277_notation_correction` in mg_core_tests and the test `backlog.r8_004.ac01` (PASS_REGULAR_EXPRESSION "mg2277_notation_correction ac01: OK", TIMEOUT 300) in tests/analysis/CMakeLists.txt; add the core-step-dropped row if the gate's core filter drops it

## Phase 3: Polish

- [X] T009 Build `mg_core_tests`, run `^backlog\.r8_004\.`; plant re-anchoring by bar number instead of tick and record that ac01 fails; plant the MG-017 note-pairing revert (note-off not paired) and record that ac01 fails
- [X] T010 Report the import preview window wiring (src/gui/import_preview_dialog.cpp, slot 8) as a split: the dialog offers key and meter fields and calls `correctNotation` before opening

## Dependencies

T001 -> T002 -> T003 -> T004 -> T005 -> T006 -> T007 -> T008 -> T009 -> T010 (one source file; sequential).

## Parallel opportunities

T010 (a report line) is independent of the rest.

## Implementation strategy

One story: the core unit and its test are the MVP; the window wiring follows as a split.

## Implementation notes (speckit-implement, 2026-12-22)

- T001, T003-T006: the G028 header and source were checked against these tasks and kept unchanged.
- T002: no CMake edit; mg_core collects src/analysis/*.cpp by glob (src/CMakeLists.txt).
- T007: added the 3/4 -> 6/8 case (spec scenario 2), with the change-line checks.
- T008: registration kept; added the missing core-step-dropped row `backlog.r8_004.ac01` (tests/analysis is in the
  Qt-free core build and `backlog.*` is outside the gate's core filter).
- T009: `backlog.r8_004.ac01` passed. Planted controls, each caught: (d) key changes re-anchored by bar number instead
  of tick; (e) the MG-017 importer's note length off by one tick (smf.cpp FIFO pairing).
- T010 split: the import preview window (src/gui/import_preview_dialog.cpp, slot 8) needs key and meter fields that call
  `correctNotation` before the song is opened, showing `changes` or the refusal sentence.
