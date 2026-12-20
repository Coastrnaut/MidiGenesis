# Tasks: Plan artist-name scan (MG-1977)

**Input**: Design documents from `specs/1977-mg-1977-mgl-plan-and-diagnostics-system-measure-part-2/`
**Tests**: requested by the ledger acceptance (test `ai.plan_artist_scan`).

## Phase 1: Setup

- [X] T001 Declare the scan API (kPlanArtistReferenceCode, planImitationPhrases, artistDenyListFromText, ArtistHit, scanPlanForArtists) per contracts/plan-artist-scan.md in include/midigenesis/orchestration/plan_artist_scan.h

## Phase 2: Foundational

- [X] T002 Implement scanPlanForArtists (ASCII case folding, whole word: no letter or digit before or after, whitespace inside an entry matches any run of spaces or tabs, hits in line then position order, matched text "at most 80 bytes") in src/orchestration/plan_artist_scan.cpp

## Phase 3: User Story 1 - listed names refused before realisation (P1)

**Independent test**: a plan naming a planted entry in another letter case is refused with plan.artist_reference.

- [X] T003 [US1] Add `std::vector<std::string> artistDenyList` to PlanCheckOptions and `setArtistDenyList` to SongSessionPlanner in include/midigenesis/orchestration/llm_song_plan.h
- [X] T004 [US1] In checkLlmPlanReply, scan the extracted plan text and add one refusal reason plan.artist_reference (where `line N`) per hit, so the check is not ok; pass the planner's list on every check (first reply and repair replies) in src/orchestration/llm_song_plan.cpp
- [X] T005 [P] [US1] Test cases: planted listed name in lower and upper case refused; clean plan unchanged; short entry inside a longer word not flagged; multi-word entry with a tab and two spaces matched, in tests/mgl/plan_artist_scan_check.cpp

## Phase 4: User Story 2 - imitation phrases refused without a list (P1)

- [X] T006 [US2] Test cases: "In The Style Of" with no list refused naming the phrase; every one of the six phrases is found; a plan with several hits gives one reason per hit in line order, in tests/mgl/plan_artist_scan_check.cpp

## Phase 5: User Story 3 - deny list read from the owner's text (P2)

- [X] T007 [US3] Implement artistDenyListFromText (one entry per line, trimmed, blank and `#` lines skipped, entries shorter than 2 characters dropped) in src/orchestration/plan_artist_scan.cpp
- [X] T008 [US3] Test case: "# private\n\n  Zorblax Quintet \nQuib Ferro\nX\n" gives exactly ["Zorblax Quintet", "Quib Ferro"], in tests/mgl/plan_artist_scan_check.cpp

## Phase 6: Polish

- [X] T009 Register the test program and `ai.plan_artist_scan` in tests/mgl/CMakeLists.txt; re-run `cmake --preset windows-msvc-ninja`
- [X] T010 Build mg_core_tests and run `ai.plan_artist_scan` plus the existing plan-check tests (`^ai\.`, `plan_honesty`) through the test token; confirm no real artist or song name in the diff

## Dependencies

T001 → T002 → T004; T003 → T004; T007 before T008; T009 after T005-T008; T010 last.

## Implementation Strategy

MVP is US1 + US2 (both P1, one scan). US3 is the small reader. One test program covers all three stories.
