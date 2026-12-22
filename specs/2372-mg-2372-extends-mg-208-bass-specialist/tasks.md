# Tasks: Bass rubs and syncopated kicks (MG-2372)

**Input**: Design documents from `specs/2372-mg-2372-extends-mg-208-bass-specialist/`
**Tests**: requested by the acceptance (backlog.r8_099.ac01, ac02 with planted faults).

## Phase 1: Setup

- [X] T001 Write RESUME.md in specs/2372-mg-2372-extends-mg-208-bass-specialist/RESUME.md

## Phase 2: Foundational

- [X] T002 Append `deliberateRubs`, `syncopatedKicks` to BassOptions and BassRequest; `deliberateRubs`, `syncopatedKicks`, `syncopatedMet`, `syncopatedAlignment` ("-1 when no syncopated kick or the switch is off") to BassMeasures; `keptRubs` to BassCandidate in include/midigenesis/orchestration/bass_specialist.h

## Phase 3: User Story 1 - deliberate rubs (P1)

**Independent test**: backlog.r8_099.ac01 passes; its planted variant fails.

- [X] T003 [US1] Rub validation (`orch.bass.rub`: unknown, not locked, no kick, on a kick or outside the flam window) in src/orchestration/specialists/bass_specialist.cpp
- [X] T004 [US1] measure(): rubs give `bass.deliberate_rub` Info findings, are excluded from flams; review summary and JSON keys only when set, in src/orchestration/specialists/bass_specialist.cpp
- [X] T005 [US1] proposeBassLines(): keep check after each dry run ("lost deliberate rub"), keptRubs, rationale suffix, in src/orchestration/specialists/bass_specialist.cpp
- [X] T006 [US1] Check modes `rub` and `rub-planted` in tests/core_standalone/bass_rub_syncopation_check.cpp: review findings, every candidate keeps and lists the rub, staged preview does not list it, approved song holds it, 4 refusals, options-off equals MG-208 output

## Phase 4: User Story 2 - syncopated kicks (P1)

**Independent test**: backlog.r8_099.ac02 passes; its planted variant fails.

- [X] T007 [US2] measure(): syncopated kicks per bar beat (TimeMap::ticksPerBeat), met count, share, `bass.syncopated_kick_missed` Info findings, in src/orchestration/specialists/bass_specialist.cpp
- [X] T008 [US2] Ranking `round4(0.8 x base + 0.2 x share)` (0.5 when not applicable) and rationale suffix, in src/orchestration/specialists/bass_specialist.cpp
- [X] T009 [US2] Check modes `syncopation` and `syncopation-planted` in tests/core_standalone/bass_rub_syncopation_check.cpp: independent recount (3 kicks, 1 met), 2 missed findings, every candidate score recomputed, order follows score

## Phase 5: Polish

- [X] T010 Register backlog.r8_099.ac01, ac01_planted, ac02, ac02_planted in tests/agent_insight.cmake and 4 rows in tests/governance/gate_core_step/core-step-dropped-tests.tsv
- [X] T011 Build mg_core_tests and the MG-208 unit test through the token; run `-R "^(backlog\.r8_099\.|.*orch_bass)"`; record in RESUME.md

## Dependencies

T002 first; US1 and US2 share one source file, so they run in order; Polish last.

## Parallel example

None: one source and one test file.

## Implementation strategy

MVP US1, then US2; one build at the end.

## Phase 6: Convergence

- [ ] T012 Cover the per-bar beat in a 6/8 bar (eighth-note beats: a kick on an eighth is not syncopated) in the syncopation mode, and the no-kick rub refusal in the rub mode, in tests/core_standalone/bass_rub_syncopation_check.cpp per FR-005 and FR-002 (partial)
