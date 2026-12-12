# Tasks: studio auto log addresses an album run (MG-1137)

**Input**: specs/1137-mg-1137-auto-log-album-run/ (spec.md, plan.md, research.md, data-model.md,
contracts/auto-log-album-run.md, quickstart.md). **Tests**: requested (SC-001..SC-003), written first.

## Phase 1: Setup

- [X] T001 Confirm MG-1111's album changes in src/composer/autonomous_album.cpp and src/cli/studio/studio_auto.cpp are committed on the group branch (this feature edits the same files after them)

## Phase 2: User Story 1 - read the decision log of an album run (P1)

- [X] T002 [US1] Write tests/cli/studio/auto_album/auto_log_album_run.cmake (cmake -P, midigenesis_ws, offline): A1 clean-4 `auto album` then `auto log --album-run <result.run>` exit 0, `run` = N, `album_run` true, `chain.intact` true, a record with `step.kind` `album_check`; A2 `auto log --run <result.run>` exit 5 `orch.auto.run_unknown`; A3 `--album-run 99` exit 5 naming `auto-album/run-99`; A6 one `auto run` (offline, plan tests/fixtures/r6/main/songs/main-01.mgl, seed 1) and the album run, both 1: the song route has a `run_end` record and no `album_stop`, the album route the reverse; prints `auto_log_album_run: OK`
- [X] T003 [US1] Register `cli.auto_log_album_run` in tests/cli/CMakeLists.txt beside cli.auto_album_saves_album (same arguments, PASS_REGULAR_EXPRESSION `auto_log_album_run: OK`, TIMEOUT 900); reconfigure; see it fail before T004
- [X] T004 [US1] In src/cli/studio/studio_auto.cpp: a selector helper reading `run` / `album_run` (exactly one, each a whole number >= 1, else `studio.usage.run`); `sessionOfAlbumRun` resolving `composer::kAlbumBranchPrefix + N` like `sessionOfRun` (unknown: `orch.auto.run_unknown` "no autonomous album run N (auto-album/run-N) in this workspace"); `cmdAutoLog` uses it, adds `album_run: true` for album runs only, and refuses `trace`, `trace_budget`, `census_runs` with `album_run` (`studio.usage.trace`); song-run output unchanged

## Phase 3: User Story 2 - clear selectors and an album run number (P2)

- [X] T005 [US2] Extend the CLI test: A4 `--run 1 --album-run 1` and no selector exit 2 `studio.usage.run`; `--album-run 0` exit 2; A5 `--album-run 1 --trace` exit 2 `studio.usage.trace`; A7 `auto album` result `run` equals the N in `branch`; `studio --help --json` catalog: `auto log` params list `album_run` and do not require `run`; `auto album` output lists `run`
- [X] T006 [US2] include/midigenesis/composer/autonomous_album.h `AlbumRun::run` (int, album run number); src/composer/autonomous_album.cpp sets it from the run number and `toJson` writes `run`; core.r6_auto_album_loop checks `run == 1` (tests/r6/autonomy/album/auto_album_loop_check.cpp)
- [X] T007 [US2] Schemas in src/cli/studio/studio_auto.cpp: kLogParams (`run` not required, `album_run` integer >= 1 with description, the exactly-one rule stated), `auto log` row summary and an example `--album-run 1` exit 5; kAlbumOutput requires `run` and describes `log_run` as "decision-log index inside the album session, not a run number"

## Phase 4: Polish

- [X] T008 Build; run `^(cli\.r6_auto_log_album_run|cli\.r6_auto_.*|core\.r6_auto_album_.*)$`, the CLI catalog/registry tests and `^(governance|docs)\.` through the test token; record totals below
- [X] T009 Tick tasks, commit `MG-1137 implement: ...`

## Dependencies

T001 -> T002/T003 -> T004; T005 -> T006/T007; T008 after all. MG-1111 T005/T006 precede T004/T006/T007 (same files).

## Implementation Strategy

MVP = US1 (the album log can be read). US2 hardens the selectors and adds the run number.

## Notes
- Implement 2026-12-12: `--album-run` needed its option mapping in src/cli/studio/studio_core.cpp (the auto option
  list) besides the handler; found by the first run of cli.auto_log_album_run (all selector cases failed).
- Catalog docs (docs/lab/reference/cli/command-catalog.md, docs/cli/README.md, scripts/experiments/studio.py client
  block) are generated files: left to the lead's regen on main (cmake/regen_generated.cmake, generated-staleness).
- T008 results 2026-12-12 (after `git merge origin/main`): 615 of 621 targeted tests pass (governance, docs, evidence,
  cli.auto_*, cli.r6_auto_*, core.r6_auto_album_*, cli.r6_lab_arm_*, test_math, cli.r6_studio_c57_e32_routes); the
  6 others are the generated catalog/CLI-reference/studio.py client files left to the lead's regen (5, incl.
  r6_test_honesty's client-catalog case) and the EBR-007 waiver (governance.r6_evidence_build_record), plus 2 skipped.
