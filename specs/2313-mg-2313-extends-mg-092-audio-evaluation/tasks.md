# Tasks: MG-2313 silent and clipped tracks, labelled loudness-matched A/B

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/audio-eval.md

## Phase 1: Setup

- [x] T001 Write RESUME.md in specs/2313-mg-2313-extends-mg-092-audio-evaluation/ (done, next, commands; implementation finished in one sitting, so the WIP commits served instead and no RESUME.md remains)

## Phase 2: Foundational

- [x] T002 Declare TrackRenderLine, AbSide, LabelledAB, trackRenderReport, trackRenderReportText and matchLoudnessAB in include/midigenesis/export/audio_eval.h (status "ok" | "silent" | "clipped" | "muted"; gainDb <= 0)

## Phase 3: User Story 1 - per-track report (P1)

- [x] T003 [US1] Implement trackRenderReport and trackRenderReportText in src/export/audio_eval.cpp (each unmuted track rendered alone; silent = no notes or peak <= -60 dBFS, checked before clipped)
- [x] T004 [US1] Mode ac01 in tests/core_standalone/mg2313_audio_eval_check.cpp: five-track song, limiter off and on, summary names, whole-song render and describe equal to a second call and to the unchanged song

## Phase 4: User Story 2 - labelled A/B (P1)

- [x] T005 [US2] Implement matchLoudnessAB in src/export/audio_eval.cpp (lower the louder side; ab.silent, ab.bad_label, ab.format_mismatch; FR-006 wording)
- [x] T006 [US2] Mode ac02 in tests/core_standalone/mg2313_audio_eval_check.cpp: 6 dB apart matched within 0.1 dB, no sample grows, gains per label, refusals, wording

## Phase 5: Polish

- [x] T007 Register backlog.r8_040.ac01, ac02 in tests/core/CMakeLists.txt; core-step rows in tests/governance/gate_core_step/core-step-dropped-tests.tsv if dropped
- [x] T008 Build mg_core_tests and run `^(backlog\.r8_040\.|.*audio)` plus governance interface_index, r6_test_honesty, gate_core_step_dropped_list
- [x] T009 Planted faults: never "silent" (ac01 fails), louder side not lowered (ac02 fails); revert

## Dependencies

T002 before US1 and US2; US1 and US2 independent.

## Phase 5: Convergence

- [ ] T010 State in spec.md FR-003 and contracts/audio-eval.md that a muted track's line is "<name>: muted" with no measurements (it is not rendered), matching trackRenderReportText and ac01 per FR-003 (partial)
