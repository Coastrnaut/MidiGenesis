# Tasks: Percussion fill intent and ranking check (MG-2373)

**Input**: spec.md, plan.md, data-model.md, contracts/fill-intent.md
**Tests**: requested (FR-007, tests `backlog.r8_100.ac01`, `backlog.r8_100.ac01_cli`, `backlog.r8_100.ac02`).

## Phase 1: Setup

- [X] T001 Confirm the MG-209 fill rule and ranking code in src/orchestration/specialists/percussion_specialist.cpp (sectionFill, score, stable_sort) and record line references in specs/2373-mg-2373-extends-mg-209-percussion-specialist/research.md

## Phase 2: Foundational

- [X] T002 Add `PercOptions::markFillIntents` (default false), `PercFillIntent` {track, bar, section, reason "toms"|"density", hits, othersMean "2 decimals"}, `PercReview::fillIntents` and `fillIntentsMarked`, `PercFinding::inFill` in include/midigenesis/orchestration/percussion_specialist.h

## Phase 3: User Story 1 - fill intent apart from playability (P1)

**Independent test**: hand-placed fixture with a tom fill (A) and a density fill (B) plus a five-hand chord in the B fill bar.

- [X] T003 [US1] In src/orchestration/specialists/percussion_specialist.cpp, when marked: list fill intents (ordered by bar, then track) from the same fill rule, reason `toms` first; set `inFill` on each finding in a fill bar of its track; leave findings, `playable` and summary unchanged
- [X] T004 [US1] In `percussionReviewToJson`, write `fill_intents` and per-finding `in_fill` only when `fillIntentsMarked`
- [X] T005 [US1] In src/cli/main.cpp add the `drums` flag to the analyze option table and the `drumReview` key (marked review of the loaded composition); update docs/cli/README.md
- [X] T006 [US1] Write tests/core_standalone/perc_fill_ranking_check.cpp mode `fills`: fixture, expected intents and marks, unmarked bytes equal to a review without options, playable unaffected, edge cases (one-bar section, empty other bars, no drum track)
- [X] T007 [US1] Write tests/cli/analyze_drums.cmake (first line `cmake_minimum_required(VERSION 3.25)`): generate a house song, analyze with and without `--drums`, every top-level key of the plain output equal in the drums output, `drumReview` present only with the flag and holding `fill_intents`

## Phase 4: User Story 2 - ranking asserted (P1)

- [X] T008 [US2] In the same check, mode `ranking`: proposals with and without genre and with a density range on the MG-209 fixture; oracle score per candidate from genreMatch, mean hits per bar of its section hits and fill; descending order, ties in attempt order; at least 3 candidates overall; three planted rankings (reversed, fill weight 0, density fit 1) refused

## Phase 5: Polish

- [X] T009 Register `backlog.r8_100.ac01` (fills) and `backlog.r8_100.ac02` (ranking) in tests/core/CMakeLists.txt, `backlog.r8_100.ac01_cli` in tests/cli/CMakeLists.txt; add dropped rows for the core-filtered ones in tests/governance/gate_core_step/core-step-dropped-tests.tsv; honesty entry for the new cmake script in tests/r6/end_user_paths/honesty-reasons.json
- [X] T010 Regenerate the interface index (write, then check "0 defects"); build mg_core_tests and midigenesis; run `^backlog\.r8_100\.|^test_orch_percussion$|^cli\.analyze|^governance\.(interface_index|r6_test_honesty|cmake_script_policy|gate_core_step_dropped_list)$`

## Dependencies

T001 -> T002 -> T003 -> T004 -> T005; T006/T007 after T005; T008 after T002; T009 -> T010.

## Implementation strategy

One increment; both stories ship together.
