# Tasks: `studio song create` accepts per-field plan values (MG-1279)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/studio-song-accept-plan-value.md, quickstart.md

## Phase 1: Setup

- [X] T001 Read cmdSongCreate (src/cli/studio/studio_song.cpp), the option mapping in src/cli/studio/studio_core.cpp and the MG-674 decision API in include/midigenesis/orchestration/llm_song_plan.h

## Phase 2: Foundational

- [X] T002 Map repeated `--accept-plan-value` to params `accept_plan_value` (JSON array, every value in order) in src/cli/studio/studio_core.cpp
- [X] T003 Add `accept_plan_value` ("array of 1..2 strings (each 1..32 chars)") to the song create params schema and `decisions` to the result schema in src/cli/studio/studio_song.cpp

## Phase 3: User Story 1 - Take the plan's value for one named field (P1)

**Independent test**: `core.studio_song_accept_plan_value`

- [X] T004 [US1] Write tests/cli/studio/song/accept_plan_value_check.cpp: brief 84/4-4, mock plan 140/3-4; with `tempo` the draft is 140 and 4/4 (fails before T005); without flag 84 and 4/4; both flags both plan values; agreeing tempo warns "no conflict"
- [X] T005 [US1] At the review step in src/cli/studio/studio_song.cpp, after restoreBrief, compute `planValueDecisions(divergences, accept)` and `applyPlanValueDecisions` on the reviewed plan; warn for a named field without a conflict
- [X] T006 [US1] At the generate step adopt with `adoptAndStart(attempt, reviewed, accept, ...)` in src/cli/studio/studio_song.cpp
- [X] T007 [US1] Register `core.studio_song_accept_plan_value` in tests/core/CMakeLists.txt (links mg_studio_cli, mg_core)

## Phase 4: User Story 2 - The decision and its source are durable (P1)

- [X] T008 [US2] Store `accept_plan_value` and `plan_value_decisions` in the flow record and report `plan.decisions` in the result and in `song status` (src/cli/studio/studio_song.cpp); on resume after review reuse the recorded list unless flags are given
- [X] T009 [US2] Extend the test: reopen the song, read the adoption event `decisions` and the flow record; both list tempo plan_accepted/accept_plan_value and meter brief_kept/default

## Phase 5: User Story 3 - An unknown field is refused (P1)

- [X] T010 [US3] Validate the list before any save in src/cli/studio/studio_song.cpp: unknown -> `studio.usage.accept_plan_value` (exit 2) naming the field and "tempo, meter"; flag on a flow with an adopted plan -> same code, nothing changed
- [X] T011 [US3] Extend the test: `key` exits 2, names key, no draft branch, no provider call; `metre` refused; late flag after generate refused

## Phase 6: Polish

- [X] T012 Build Release; run `core.studio_song_accept_plan_value`, `core.r6_studio_song_flow`, `cli.r6_studio_song`, the MG-674 checks and the studio catalog tests (build token, QUIET check)

## Dependencies

T002, T003 before T005; T005 -> T006 -> T008; T010 independent of T005.

## Implementation strategy

MVP US1; US2 and US3 complete the acceptance; all three are P1 and land together.

## Phase 7: Convergence

- [X] T013 Set the song create params schema `accept_plan_value` to "array of 1..2 strings (each 1..32 chars)" in src/cli/studio/studio_song.cpp (code allows 8) per plan: data-model params (contradicts)
