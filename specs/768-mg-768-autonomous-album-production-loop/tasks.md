# Tasks: Autonomous album production loop (MG-768)

**Input**: specs/768-mg-768-autonomous-album-production-loop/ (spec.md, plan.md, contracts/auto-album.md, data-model.md)

**Pipelined rule**: implement starts only once MG-703, MG-746, MG-759, MG-765 (album checks) and MG-767 (auto group) are on this branch or main (`git log main --grep`, then `git merge main`).

## Phase 1: Setup

- [x] T001 Bind the feature (`mg_ledger bind MG-768`) and create specs/768-mg-768-autonomous-album-production-loop/
- [X] T002 Confirm MG-703, MG-746, MG-759, MG-765 and MG-767 on main and merge main

## Phase 2: Foundational

- [X] T003 Add include/midigenesis/composer/autonomous_album.h with AlbumRunOptions ("passes 1..10 (default 3), album patience >= 1 (default 1)"), AlbumRepair (reason "accepted|held_broken|lock|not_better"), AlbumRun and AutonomousAlbum as in contracts/auto-album.md; stub src/composer/autonomous_album.cpp; add both to the mg_core source list; re-run `cmake --preset windows-msvc-ninja`
- [X] T004 Write mock-scripted albums tests/r6/autonomy/album/albums/clean-4.json, seam-1-2.json (planted seam between tracks 1 and 2), duplicate-2-3.json (planted near-duplicate between tracks 2 and 3), held-break.json (a repair that would break a held constraint) and empty.json (no track plans)
- [X] T005 Register CTests `core.r6_auto_album_loop`, `core.r6_auto_album_locality` (mg_core_tests programs, PASS_REGULAR_EXPRESSION on their OK line) and `cli.r6_auto_album` (tests/r6/autonomy/album/auto_album_cli.cmake driving midigenesis_ws; prints `skip: ...` plus its OK line when absent) in tests/core/CMakeLists.txt and the CLI test list; honesty-reasons.json entry if a new pass-pattern program key appears

## Phase 3: User Story 1 - produce and check an album (P1)

**Independent test**: `ctest --preset windows-msvc-release -R "^core\.r6_auto_album_loop$"`

- [X] T006 [US1] Write tests/r6/autonomy/album/auto_album_loop_check.cpp: clean-4 ends `satisfied`, track loops in plan order, all five album checks recorded, budget split record first (equal shares, remainder to the last), main head unchanged, one decision log; empty.json ends `no_tracks` with only the budget record; a 1-track album reports relations, seams and duplicates `not_applicable`
- [X] T007 [US1] Implement budget split, pass 0 (AutonomyLoop per track with bible and relation plan in the targets) and the album check step calling the MG-703, MG-759, MG-695, MG-746 and MG-765 functions (no reimplementation) in src/composer/autonomous_album.cpp; the held set is fixed after the first album check

## Phase 4: User Story 2 - repair only the located track (P1)

**Independent test**: `ctest --preset windows-msvc-release -R "^core\.r6_auto_album_locality$"`

- [X] T008 [US2] Write tests/r6/autonomy/album/auto_album_locality_check.cpp: duplicate-2-3 located to track 3 (`auto.album.duplicate`), only track 3's content hash changes and the flag clears; seam-1-2 located to the seam (`auto.album.relation`), only track 2 changes, tracks 1, 3, 4 keep their hashes; held-break logs `held_broken` and keeps the previous state; a locked target logs `lock`; every held constraint still holds at the end
- [X] T009 [US2] Implement locate (MG-763 classifyAlbum, ordered faults; seam: later track, else earlier, else `lock`), repair on a new draft branch of the located track only (one branch per track, see Clarifications) with seed = seed + 1000 * pass + track index, re-check, revert on `held_broken` or `not_better` in src/composer/autonomous_album.cpp; seam metrics are only re-checked, never optimised

## Phase 5: User Story 3 - bounded, reproducible, no promotion, CLI (P1)

**Independent test**: `ctest --preset windows-msvc-release -R "^(core\.r6_auto_album_loop|cli\.r6_auto_album)$"`

- [X] T010 [US3] Extend auto_album_loop_check.cpp: rerun on a copy gives byte-identical result JSON and decision log; an unrepairable album ends `max_album_passes` after 3 passes; album patience 1 ends `patience`; a budget of 1 request ends `budget_requests`
- [X] T011 [US3] Implement the album stop rules in order satisfied, budget_*, patience, max_album_passes, cancelled, and AlbumRun::toJson in src/composer/autonomous_album.cpp
- [X] T012 [US3] Write tests/r6/autonomy/album/auto_album_cli.cmake: envelope `mg.studio.cli/1` with `result.outcome`, exit 0 for verdicts, provider claude exit 7, budget cost exit 9, malformed brief exit 4, main head unchanged, no promote record
- [X] T013 [US3] Implement `studio auto album` (parse, call, serialise) in src/cli/studio_auto.cpp beside the MG-767 group (see Clarifications; the studio_*.cpp glob needs no CMake edit); re-run `cmake --preset windows-msvc-ninja`

## Phase 6: Polish

- [X] T014 Add `studio auto album` and any new codes to docs/cli/README.md and docs/lab/engineering/rounds/round6/contracts/auto-cli.md; regenerate the command catalog and the action audit
- [X] T015 Pins-manifest entries for the album fixtures (`cmake -DCLASS=pins -P cmake/goldens_update.cmake`); run the SC-004 ctest line and record the result in plan.md Known issues

## Dependencies

T002 -> T003 -> T004 -> T005 -> US1 (T006 -> T007) -> US2 (T008 -> T009) -> US3 (T010 -> T011, T012 -> T013) -> T014 -> T015.

## Parallel opportunities

T006 and T008 (different test files) can be written together after T005; T010 and T012 likewise.

## Implementation strategy

MVP is US1 (album checks recorded); US2 adds the locality guarantee that the acceptance names; US3 makes it an E31/E32 command.

## Phase 7: Convergence

- [X] T016 Add the album-level `budget_seconds` stop rule (session-clock seconds summed over the track loops, checked after `budget_requests`; a repair gets what is left of the album seconds) in src/composer/autonomous_album.cpp and a stop-rule case in tests/r6/autonomy/album/auto_album_loop_check.cpp per FR-005 (partial)
- [X] T017 Report relations, seams and duplicates as `not_applicable` in the album check report of an album with fewer than 2 tracks in src/composer/autonomous_album.cpp and assert it in the 1-track case of tests/r6/autonomy/album/auto_album_loop_check.cpp per spec Edge Cases and T006 (partial)
