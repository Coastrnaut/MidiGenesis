# Tasks: Draft album review by album identity (MG-2938)

**Input**: specs/2938-mg-2938-cap-mg-1111-eng/ (spec.md, plan.md, research.md, data-model.md, contracts/)

**Tests**: the feature is a contract test (cli.album_draft_review).

## Phase 1: Setup

- [X] T001 Create tests/cli/studio/auto_album/album_draft_review.cmake with `cmake_minimum_required(VERSION 3.25)`, inputs -DWS -DFIXTURES -DROOT -DWORK, a fail counter, a `run` helper and the import of main-01 into WORK/p

## Phase 2: Foundational

- [X] T002 In the same file, record main's head (`branches[]` row named "main", field `head`) from `info <project> --json` and add a `main_same` check that fails when it changed (FR-004)
- [X] T003 In the same file, add the comparison helpers `list_diff(a b result)` and `expected_pairs(order result)` ("a|b" for i < j) (research R3)

## Phase 3: User Story 1 - Review the draft I choose (P1)

**Independent test**: both tokens review to their own tracks, order and pairs.

- [X] T004 [US1] Run `studio auto album` with the clean-4 brief, provider offline, stop max_iterations 2, fixed clock, seeds 1 and 2; read tokens T1 and T2 (distinct) in tests/cli/studio/auto_album/album_draft_review.cmake
- [X] T005 [US1] For each token run `album duplicates --album T`: token named; tracks ids equal `result.order`; record branches and song versions; pairs equal `expected_pairs` of the measured tracks; count n(n-1)/2 (FR-001)
- [X] T006 [US1] For each token run `album check --album-revision T`: token named and `result.order.tracks[].track` equal to the duplicates order (FR-002)
- [X] T007 [US1] T1's and T2's branch sets are disjoint (FR-003)

## Phase 4: User Story 2 - Nothing is promoted (P1)

- [X] T008 [US2] Call the T002 check after each run and each review command; an unknown token exits 2 and also leaves main unchanged (FR-004, FR-006)

## Phase 5: User Story 3 - A mixed-up review is caught (P2)

- [X] T009 [US3] Planted: T2's pairs against T1's expected pairs and T2's branches against T1's must give a non-empty difference (FR-005)

## Phase 6: Polish

- [X] T010 Register `cli.album_draft_review` in tests/cli/CMakeLists.txt beside cli.auto_album_persisted_handoff (TIMEOUT 900, PASS "album_draft_review: OK", Qt PATH); re-run configure; build midigenesis_ws through the token and run the test

## Dependencies

T001 -> T002, T003 -> T004 -> T005..T009 -> T010. All tasks touch the one test file except T010; no [P] tasks.

## Implementation strategy

MVP = US1; US2 and US3 add checks to the same script.
