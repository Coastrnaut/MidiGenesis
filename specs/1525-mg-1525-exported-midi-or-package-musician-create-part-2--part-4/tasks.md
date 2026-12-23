# Tasks: MG-1525 the export drop report lists each difference under its own file

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/drop-report-per-file.md
**Tests**: requested by the ledger acceptance (`backlog.cap_0173.ac04_drop_report_per_file`).

## Phase 1: Setup

- [X] T001 Create tests/core_standalone/mg1525_drop_report_check.cpp and register `backlog.cap_0173.ac04_drop_report_per_file` (PASS_REGULAR_EXPRESSION "mg1525_drop_report_check: OK") in tests/core/CMakeLists.txt; add its row to tests/governance/gate_core_step/core-step-dropped-tests.tsv (sorted)

## Phase 2: User Story 1 - each difference under its own file (P1)

**Independent test**: `backlog.cap_0173.ac04_drop_report_per_file`

- [X] T002 [US1] Build the planted song in the driver: 2 bars, key D dorian, a bass part with two overlapping notes of one pitch, a pad part with CC7 events; export it with exportBundle (renderAudio off, variations off) into a fresh temp folder
- [X] T003 [US1] Implement the per-file rule over the parsed export_report.json: score-only kinds (tempo_change, overlap_truncated, percussion_track, microtiming, controllers, velocities, chord_symbol, legato, top_voice_accent) never under a `.mid` target; MIDI-only kinds (same_pitch_overlap, muted_track) never under score.musicxml; per-target counts sum to `total`; the rule returns the first offending item as text
- [X] T004 [US1] For each same_pitch_overlap item read its MIDI file back and require a note-on of its pitch at its tick (part file: its note track; full file: the track named by trackName); for each key_change item of a MIDI file require a key signature at its tick
- [X] T005 [US1] Require at least one MIDI-only item, one score-only item and one key_change item in the planted report (SC-001)
- [X] T006 [US1] Planted fault: relabel the first controllers item as full_composition.mid in a copy and require the rule to fail naming it (SC-004)

## Phase 3: Polish

- [X] T007 Build mg_core_tests, run the test and `^backlog\.cap_0173\.` plus export.smf_contract; run the honesty and interface checks named in the brief; remove the temp folder at the end of the test

## Dependencies

T001 -> T002 -> T003 -> T004 -> T005 -> T006 -> T007 (one file).

## Implementation strategy

One story, one test file; product code is touched only if T003-T005 find a misplaced item (then a fix task is added).

## Implementation notes (2026-12-22)

- The planted report has 7 items: full_composition.mid key_change and same_pitch_overlap, tracks/01_bass.mid
  same_pitch_overlap, and score.musicxml velocities (2), overlap_truncated and controllers. The rule holds; no product
  change was needed. The planted relabel is caught as `score-only kind under a MIDI file: full_composition.mid controllers`.
- `^backlog\.cap_0173\.` 4/4, export.smf_contract, governance.gate_core_step_dropped_list and governance.r6_test_honesty
  pass (test honesty OK, 2510 tests); one core-step row added.

## Phase 4: Convergence

- [X] T008 Resolve the plan's honesty-reasons.json entry: `mg_repo_check test-honesty` reports OK for the new test without an entry (its driver is a mg_core_tests program, like the other backlog core tests), so no entry is added per plan: project structure (partial)
