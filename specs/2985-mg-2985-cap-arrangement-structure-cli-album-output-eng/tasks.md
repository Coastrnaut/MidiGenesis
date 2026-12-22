# Tasks: A changed album bible field changes the controls of exactly the tracks it targets (MG-2985)

**Input**: specs/2985-mg-2985-cap-arrangement-structure-cli-album-output-eng/ (spec.md, plan.md, research.md, data-model.md, contracts/)

**Tests**: the feature is a contract test (cli.album_bible_track_controls).

## Phase 1: Setup

- [ ] T001 Create tests/cli/studio/album_export/album_bible_track_controls.cmake with `cmake_minimum_required(VERSION 3.25)`, inputs -DWS -DFIXTURES -DWORK, a fail counter and a `run` helper

## Phase 2: Foundational

- [ ] T002 In the same file, a `plan(name keys n out)` macro: import main-01 into WORK/<name>, `studio album create --project P --title Plan --keys K --tracks N --json`, exit 0, and the rows "id|title|key|tempo|slot|energy" of `result.track_list` into `out`
- [ ] T003 In the same file, `controls_diff(a b targeted newkey result)`: "" when the rows not in `targeted` are equal as text and each targeted row equals its row in `a` with the key replaced by `newkey` (Clarifications Q3); else the first difference

## Phase 3: User Story 1 - Changing one key moves only its tracks (P1)

- [ ] T004 [US1] Run A (keys C_major,G_major,A_minor, 5 tracks): keys C major, G major, A minor, C major, G major; tempo 120 for all; slots opener, up, down, up, closer (FR-001, FR-002)
- [ ] T005 [US1] Run B (keys C_major,D_major,A_minor, 5 tracks): `controls_diff(A B "t2;t5" "D major")` is "" (FR-003)
- [ ] T006 [US1] Run C (keys C_major,G_major,A_minor, 2 tracks): keys C major, G major; slots opener, closer (FR-005)

## Phase 4: User Story 2 - Planted lists are rejected (P1)

- [ ] T007 [US2] B with t3's key set to D major, and B with t5's key set back to G major: `controls_diff` must be non-empty for both (FR-004)

## Phase 5: Polish

- [ ] T008 Register `cli.album_bible_track_controls` in tests/cli/CMakeLists.txt after cli.album_export_contracts (TIMEOUT 300, PASS "album_bible_track_controls: OK", Qt PATH); re-run configure; build midigenesis_ws through the token and run the test

## Dependencies

T001 -> T002, T003 -> T004 -> T005, T006, T007 -> T008. One file except T008; no [P] tasks.

## Implementation strategy

MVP = US1; US2 adds the planted lists.
