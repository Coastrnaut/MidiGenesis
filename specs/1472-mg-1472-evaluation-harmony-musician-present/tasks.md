# Tasks: MG-1472 harmony overlay

**Input**: [spec.md](spec.md), [plan.md](plan.md), [data-model.md](data-model.md), [contracts/harmony-overlay.md](contracts/harmony-overlay.md)

## Phase 1: Setup

- [x] T001 Declare the overlay types and functions of the contract in include/midigenesis/analysis/harmony_overlay.h ("`analysed` present iff state == Analysed"; bars 1-based)

## Phase 2: User Story 1 - Overlay apart, explicit choice (P1)

Independent test: `backlog.cap_0149.ac01_show_analysis_harmony_overlay_apart_`.

- [x] T002 [US1] Implement `harmonyOverlay` (key in force per bar, sounding check, per-bar estimateBarChords re-timed to the song bar, estimated = true) in src/analysis/harmony_overlay.cpp
- [x] T003 [US1] Implement `chooseAnalysedChord` (harmony.bad_bar, harmony.no_analysis; replace only chords starting in that bar) in src/analysis/harmony_overlay.cpp
- [x] T004 [US1] Part `overlay` of tests/analysis/harmony_overlay_check.cpp: authored C everywhere, bar 2 spells Am; overlay leaves the song equal; choosing bar 2 changes only bar 2; refusals

## Phase 3: User Story 2 - Provenance marks (P1)

Independent test: `backlog.cap_0149.ac04_mark_authored_inferred_harmony_annot`.

- [x] T005 [US2] Implement `labelMark` / `labelMarkName` in src/analysis/harmony_overlay.cpp
- [x] T006 [US2] Part `provenance` of the test: authored vs analysed vs guessed chord-track chord vs chosen chord

## Phase 4: User Story 3 - Spelling explanation (P2)

Independent test: `backlog.cap_0149.ac03_explain_enharmonic_spelling_choice`.

- [x] T007 [US3] Implement `explainSpelling` (roman parse with b/# prefix, degree letter, accidental, double-accidental fallback, text) in src/analysis/harmony_overlay.cpp
- [x] T008 [US3] Part `spelling` of the test: bVI in C (G# vs Ab, chosen Ab), IV in C (agree), no roman numeral (agree, "none")

## Phase 5: User Story 4 - Tooltip (P2)

- [x] T009 [US4] Implement `harmonyTooltip` and part `tooltip` of the test (equality with the registry card text; contains the checked scope sentence when the card carries it), registered as `backlog.cap_0149.ac05_metric_card_tooltip_verbatim`

## Phase 6: User Story 5 - Passages (carried MG-1470 AC-1) (P2)

Independent test: `backlog.cap_0147.ac01_separate_no_chord_data_unanalysed_pa`.

- [x] T010 [US5] Implement `harmonyPassages`, `harmonyStateName` and `harmonyPassageText` in src/analysis/harmony_overlay.cpp
- [x] T011 [US5] Part `passages` of the test: 8-bar song, analysis of bars 1-4, silent bar 3 → four passages with states and first bars

## Phase 7: Polish

- [x] T012 Register the five tests in tests/analysis/CMakeLists.txt (PASS_REGULAR_EXPRESSION "harmony_overlay_check: OK", TIMEOUT 300)
- [x] T013 Reconfigure, build through the build token and run `-R "^backlog\.cap_01(47|49)\."`

## Dependencies

T001 → T002 → T003; T005, T007, T009, T010 after T001; tests after their implementation; T012 → T013.

## Converge (2026-12-18)

Assessed the code against spec, plan, contracts and tasks after the Release build of feat/w1-g014-evaluation: every FR
and task is built and its tests pass (`ctest --tests-from-file`, 10/10 group tests passed). No remaining work appended.
