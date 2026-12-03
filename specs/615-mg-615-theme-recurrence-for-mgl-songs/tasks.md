# Tasks: Theme recurrence for MGL songs (MG-615)

**Input**: design documents in `specs/615-mg-615-theme-recurrence-for-mgl-songs/`
**Tests**: required (test-first; constitution V). Red-phase log before implementation.

## Phase 1: Setup

- [X] T001 Confirm the slot builds (Release + core release presets) and record the source revision in .autonomy/evidence/MG-615/revision.txt

## Phase 2: Foundational

- [X] T002 Record the current MIDI hash oracle (corpus.json pins, compiler reference_midi_sha256) and the frozen metric baseline as the "must stay" set in .autonomy/evidence/MG-615/hash-changes.md

## Phase 3: User Story 1 - A written hook counts as a recurring theme (P1)

**Goal**: compiled themes/phrases are project motifs and their notes are tagged. **Independent test**: corpus pop song >= 0.3.

- [X] T003 [P] [US1] Add test `themeNotesAreTaggedAndRegistered` in tests/unit/test_mgl_compiler.cpp: a two-section plan with THEME MAIN on track LEAD and an engine track; expect `motifs` == [MAIN] with "degrees and durations same count" and provenance starting "mgl theme MAIN", every LEAD note `motifId == "MAIN"`, every engine note `motifId` empty, unplayed theme not registered, muted-cell-only theme not registered, PHRASE registered as "mgl phrase"
- [X] T004 [P] [US1] Add test `themeRecurrenceIsMeasured` in tests/unit/test_mgl_corpus.cpp: compile songs/pop_bright_window.mgl (seed 1), analyze, expect known value >= 0.3 (3 of 10), explanation names HOOK; all 4 theme-playing corpus songs report a known value > 0
- [X] T005 [P] [US1] Add a core-only check in tests/core_standalone/mgl_check.cpp: compile a THEME plan and assert motif registration, tagging and a known theme recurrence of 1.0 over 2 of 2 sections
- [X] T006 [US1] Build and run the new tests; save the failing output as .autonomy/evidence/MG-615/red-phase.log
- [X] T007 [US1] Implement motif registration and note tagging in the theme tiling loop of src/mgl/compiler.cpp (id = name; degrees "pitched notes only, diatonic offsets from the first pitched note in the start key, chromatic -> degree below"; durations = tick lengths; provenance `mgl theme|phrase NAME <identity>`; order = first use over unmuted cells)

## Phase 4: User Story 2 - No tagged notes means unknown (P1)

**Goal**: unknown, never 0, when nothing is tagged. **Independent test**: imported MIDI -> unknown and excluded.

- [X] T008 [P] [US2] Add tests in tests/unit/test_analysis.cpp: `themeRecurrenceUnknownWithoutTags` (motif declared, no tagged notes -> unknown "no notes tagged"), `themeRecurrenceUnknownForImportedMidi` (song-engine song -> SMF bytes -> smfToComposition -> unknown, excluded from compositeScore), `themeRecurrencePicksMostRecurrentMotif` (two motifs: second in more sections wins, ties -> first)
- [X] T009 [US2] Implement the main-theme rule and unknown-when-untagged in src/analysis/analysis.cpp
- [X] T010 [US2] Update the definition and unknown text of longform.theme_recurrence in src/analysis/metric_registry.cpp and regenerate docs/metrics/metric-catalog.md and docs/metrics/metric-registry.json with `metric_tool write-docs`

## Phase 5: User Story 3 - Existing results and fixtures stay trustworthy (P2)

- [X] T011 [US3] Run corpus MIDI pins, compiler reference MIDI hash, metric baseline/catalog checks and the MGL, analysis, orchestration and workspace suites; update any pinned score/project hash only with a reason recorded in .autonomy/evidence/MG-615/hash-changes.md
- [X] T012 [US3] Run the Qt-free core release build and `ctest --preset windows-msvc-core-release -R "mgl|metric|analysis"`; save logs to .autonomy/evidence/MG-615/

## Phase 6: Polish

- [X] T013 Save green logs (.autonomy/evidence/MG-615/green-*.log) and a CLI spot check (compile pop song + analyze) to .autonomy/evidence/MG-615/cli-spot-check.txt
- [ ] T014 Commit scoped on feat/mg-615-theme-recurrence (no ledger, no CLAUDE.md, no attribution)

## Dependencies

T001 -> T002 -> (T003, T004, T005, T008 in parallel) -> T006 -> T007 -> T009 -> T010 -> T011 -> T012 -> T013 -> T014.
US2 tests (T008) are written with US1 tests so one red run covers both.

## Parallel example

T003, T004, T005 and T008 touch different test files and can be written in parallel.

## Implementation strategy

MVP = US1 + US2 together (the acceptance needs both: a known value for MGL songs and unknown for untagged input). US3
is the regression proof.
