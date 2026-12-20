# Tasks: Offline-lane song from the studio CLI (MG-1715)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/song-create-lane.md
**Tests**: required by the ledger acceptance (`backlog.cap_0259.ac03_offline_lane_song`).

## Phase 1: Setup

- [x] T001 Add the `lane` and `out_dir` entries to the create parameter schema and the `lane` entry to the create output schema in src/cli/studio/studio_song.cpp

## Phase 2: Foundational

- [x] T002 Check the new options before anything is saved in cmdSongCreate (src/cli/studio/studio_song.cpp): `--lane` other than `offline` exits 2 `studio.usage.lane`; `--lane offline` with `--provider` other than `offline` exits 2 `studio.usage.lane`; `--out-dir` with `--out`/`--plan-out` or with `--until` brief, plan or review exits 2 `studio.usage.out_dir`

## Phase 3: User Story 1 - offline-lane song (P1)

**Independent test**: an offline-lane run on a project with no consent and no budget exits 0, writes both files, lists 3 skipped provider stages and records no provider call.

- [x] T003 [US1] Add the lane block in `finish` (src/cli/studio/studio_song.cpp): `name` "offline", `stages_run` = flow steps from brief to the reached step, `stages_skipped` = provider_plan_request, provider_plan_repair, role_proposals each with a reason, `outbound_connections` 0; only when `--lane offline` is given
- [x] T004 [US1] Write `DIR/song.mid` and `DIR/song.mgl` (the reviewed generation plan) at generate with `--out-dir`, through `Invocation::writeOutput`, reusing the `output`/`plan_output` result fields (src/cli/studio/studio_song.cpp)
- [x] T005 [US1] Write the check tests/cli/studio/song/offline_lane_check.cpp: offline-lane run with `--until generate --out-dir`; lane block, `calls` 0, no `provider`, offline plan source; song.mid parses and its notes equal the notes compiled from song.mgl at the seed; planted failures (missing stage list, provider attempted)
- [x] T006 [US1] Register `backlog.cap_0259.ac03_offline_lane_song` (mg_core_tests offline_lane_check) in tests/core/CMakeLists.txt

## Phase 4: User Story 2 - refusals (P1)

- [x] T007 [US2] Extend tests/cli/studio/song/offline_lane_check.cpp with the refusals of T002 (exit 2, error code, no song branch saved) and the unchanged result without `--lane`

## Phase 5: Polish

- [x] T008 Document `--lane offline` and `--out-dir` in the `studio song create` entry of docs/cli/README.md
- [ ] T009 Build `mg_core_tests` and run `backlog.cap_0259.ac03_offline_lane_song` plus the song CLI tests (`core.studio_song_accept_plan_value`, `cli.r6_studio_song`) through the test token

## Dependencies

T001 → T002 → T003/T004 → T005/T006 → T007 → T008 → T009. US2 depends on T002 only.

## Parallel opportunities

T008 (docs) can run beside T005-T007 (tests).

## Implementation strategy

MVP is US1 (T001-T006); US2 adds the refusal checks; then docs and the test run.
