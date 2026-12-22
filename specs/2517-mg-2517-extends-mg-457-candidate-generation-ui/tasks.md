# Tasks: MG-2517 Extends MG-457 Candidate generation UI

**Input**: specs/2517-mg-2517-extends-mg-457-candidate-generation-ui/ (plan, spec, research, data-model, contracts)
**Tests**: requested by the ledger acceptance (backlog.r8_244.ac01 with a planted variant).

## Phase 1: Setup

- [X] T001 Confirm the residual: no code groups CritiqueRoundRecord by cited fact (search include/ and src/ for a grouping of `citation`); note it in RESUME.md

## Phase 2: Foundational

(none)

## Phase 3: User Story 1 - candidates answering the same critique fact share one label (P1)

**Independent test**: backlog.r8_244.ac01 and backlog.r8_244.ac01_planted.

- [X] T002 [US1] Declare `CritiqueFactGroup` and `groupCritiqueRounds` per contracts/critique-groups.md in include/midigenesis/orchestration/critique_groups.h (fields: metric, kind "bar | track | phrase", track "" unless kind is track, bar >= 1, bars >= 1, rounds in round order, kept, candidates, label)
- [X] T003 [US1] Implement grouping (key metric, kind, track, bar, bars; groups in first-round order) and the label of research.md R3 in src/orchestration/critique_groups.cpp
- [X] T004 [US1] Write tests/core_standalone/critique_groups_check.cpp: mode `ac01` (4-round fixture -> 3 groups with the scenario 1 label; different bars split; all rolled back reads "0 kept" and "no candidate"; kept without branch reads "candidate not stored"; empty input -> no groups; same records -> same groups), mode `ac01-planted` (the passed state, one unlabelled row per round, fails the same oracle)
- [X] T005 [US1] Register backlog.r8_244.ac01 and backlog.r8_244.ac01_planted in tests/candidate_comparison.cmake (PASS_REGULAR_EXPRESSION, TIMEOUT 300)

## Phase 4: Polish

- [X] T006 Add sorted rows for both tests to tests/governance/gate_core_step/core-step-dropped-tests.tsv
- [X] T007 Reconfigure, build mg_core_tests through the token, run `ctest -R "^(backlog\.r8_244\.|governance\.(interface_index|r6_test_honesty))"`; confirm durable_critique.* untouched and goldens unchanged; remove RESUME.md at converge

## Dependencies

T001 -> T002 -> T003 -> T004 -> T005 -> T006 -> T007.

## Implementation strategy

Single story; MVP = T002-T005.
