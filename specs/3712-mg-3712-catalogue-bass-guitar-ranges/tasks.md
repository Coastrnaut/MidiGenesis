# Tasks: GM bass and guitar catalogue ranges (MG-3712)

**Input**: spec.md, plan.md, research.md, quickstart.md

## Phase 1: User Stories 1 and 2 - ranges for every GM guitar and bass program (P1)

- [X] T001 [US1] Declare `gmRangeInstruments()` in include/midigenesis/theory/theory.h and define the 12 entries of research.md (names, programs, ranges, polyphony 1 bass / 6 guitar) in src/theory/voice_counterpoint_instruments.cpp (FR-001..003, FR-010)
- [X] T002 [US1] `instrumentForTrack` and `findInstrument` search `instruments()` first, then `gmRangeInstruments()` in src/theory/voice_counterpoint_instruments.cpp (FR-004)
- [X] T003 [US1] The orchestrator's program lookup goes through `instrumentForTrack` in src/orchestration/orchestrator.cpp (same ranges as the gate)
- [X] T004 [P] [US1] New Qt-free check tests/core_standalone/catalogue_ranges_check.cpp: for each new program, the low and high notes pass and one semitone beyond fails (48 planted checks among the check program's total); PROGRAM 34/30 gate texts name picked_bass/distortion_guitar and "from PROGRAM"; register core.mg_3712_catalogue_ranges (SC-001, SC-002)

## Phase 2: User Story 3 - nothing else moves (P1)

- [X] T005 [US3] In the same check: `instruments()` keeps its 20 entries with their names, programs and ranges; no new entry name is in `instruments()` (FR-005, FR-009)
- [X] T006 [US3] tests/core_standalone/gate_reasons_check.cpp: the "uncatalogued bass program" examples move from 39 to 87 (FR-007; deliberate test change)
- [X] T007 [US3] Equivalence run outside the repository (plan.md); commit specs/3712-.../evidence/equivalence.md with "equal" or the changed metric ids and reasons, plus the fix35 count (FR-006, SC-004)

- [X] T009 [US3] ai.song_layers, core.low_tuning_everywhere and core.opened_song: their untuned "4-string bass" examples move from PROGRAM 34 to 33 (FR-007; found by the product guards)

## Phase 3: Polish

- [X] T008 Build Release (the configure-time Qt-free link guard and governance.qt_free_core cover FR-008); run the quickstart tests and the analysis, gate, chart and theory areas; list any changed fixture or golden hash (FR-007)

## Dependencies

T001 -> T002 -> T003; T004/T005 after T002; T006 after T001; T007 after the build; T008 last.

## Converge note (2026-12-18)

Converged: no findings. Full Release build green; targeted areas 189/189; product guards 2392/2395 with the three
MG-3538/3547 checks fixed by T009 and rerun green (5/5 with core.mg_3712_catalogue_ranges and core.gate_reasons).
