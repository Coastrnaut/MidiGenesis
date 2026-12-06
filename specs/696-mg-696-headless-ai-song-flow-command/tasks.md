# Tasks: Headless AI song flow command (MG-696, R6-064)

**Input**: spec.md, plan.md, data-model.md, contracts/studio-song.md
**Gate on MG-685**: Phase 2 onward starts only after MG-685 is merged into main (`git merge main` first).

## Phase 1: Setup

- [X] T001 Merge main once MG-685 is on it; confirm src/cli/studio_provider.h (resolveProvider, dispatchProvider) is present
- [X] T002 [P] Write three R6-004 briefs as JSON (sidecar fields + prose) in tests/cli/studio/song/briefs/main-01.json, main-08.json, main-16.json

## Phase 2: Foundational

- [X] T003 Add flags `--brief --until --approve --resume --abandon-uncertain --fallback` and their params forwarding in src/cli/studio_core.cpp; declare `addSongCommands(Registry&)` in src/cli/studio_core.h; error rows studio.usage.until, studio.usage.approve (2), studio.io.brief (3), studio.parse.brief (4), studio.validation.brief, studio.song.plan (5), studio.song.uncertain (7)
- [X] T004 Brief file reader and validator (tempo 20..400, metre n/d, sections sum to the length; exit 3/4/5, nothing saved) in src/cli/studio_song.cpp

## Phase 3: User Story 1 - step by step (P1)

- [X] T005 [US1] Write core.r6_studio_song_flow (in-memory, 3 briefs x 5 `--until` values, parity with the studio page's calls on an identical copy; plan text sha256 and content hash per step) in tests/cli/studio/song/song_flow_check.cpp; register in tests/core/CMakeLists.txt
- [X] T006 [US1] Implement steps brief, plan (offline and provider via dispatchProvider, request recorded before the send, at most one repair turn), review (divergences, generationPlanText), generate (adoptAndStart on draft `song-<brief sha12>`, ws::compilePlan with the seed, commit on draft (plan.md Design 5)), approve (`--approve` only; awaiting_approval otherwise) in src/cli/studio_song.cpp
- [X] T007 [US1] Implement `song status` (flowSnapshot + draft head; read-only) in src/cli/studio_song.cpp; register both commands in src/cli/studio_commands.cpp and src/cli/studio_sources.cmake

## Phase 4: User Story 2 - offline default, announced fallback (P1)

- [X] T008 [US2] Write core.r6_studio_song_fallback_announced (each mock failure kind: exit 10, fallback {used:false, reason}, 1 provider call; `--fallback offline` -> used true in result and provenance; offline: no provider key) in tests/cli/studio/song/song_flow_check.cpp
- [X] T009 [US2] Implement failure handling and `--fallback offline` (planOffline with the failure as the announcement) in src/cli/studio_song.cpp

## Phase 5: User Story 3 - resume (P2)

- [X] T010 [US3] Write cli.r6_studio_song (real SQLite project via mg::wscli::run: stop at each step and resume to the end equals a straight run; uncertain refused with 7, `--abandon-uncertain` continues; 0 approvals without `--approve`; main unchanged) in tests/cli/studio/song/song_cli_check.cpp; register in tests/cli/CMakeLists.txt
- [X] T011 [US3] Implement `--resume` and `--abandon-uncertain` in src/cli/studio_song.cpp

## Phase 6: Polish

- [X] T012 Add `studio:song create` / `studio:song status` rows to tests/cli/studio/audit/coverage-map.json where the IA maps the AI song flow; regenerate the action audit and docs/lab/reference/cli/command-catalog.md
- [X] T013 Document the AI song flow commands in docs/cli/README.md
- [X] T015 When `song create` is in the catalog, give research.r6_e65 (tests/r6/e65/test_e65.py) a bounded planted-root dry run (two presets, two briefs) instead of the skip note
- [X] T014 Build agent-ninja-release (build token) and run `ctest -R "r6_studio_song"`; then the full Release suite at the group end

## Dependencies

T001 blocks T003..T014. T005 before T006 (test-first); T008 before T009; T010 before T011. US2 and US3 build on T006.

## Phase 7: Convergence

- [X] T016 Add a mock-script parity check to core.r6_studio_song_fallback_announced: the CLI's model plan text sha256 equals `SongSessionPlanner::run` with the same mock script on an identical copy, per SC-001 (partial)
- [X] T017 Add a replay-provider check: `song create --provider replay:<audit>` resolves as class replay (is_mock true, 0 USD) through consent and budget, per FR-007 (partial)
