# Tasks: real_validation CLI checkpoint and resume (MG-1218)

**Input**: spec.md, plan.md, data-model.md, contracts/resume.md

## Phase 1: Foundational

- [x] T001 Extend `Checkpoint` with `backend`, `loopAnswers`, `loopDispatched`, `loopFailedBeforeStart`, loop ordinals and counters; read `checkpoint_backend` and the loop events in `load()`; `makeCheckpoint` writes the backend line on a new file, in tests/tools/real_validation.cpp
- [x] T002 Refuse a checkpoint whose backend differs from `--backend` (exit 2, `real.checkpoint_backend`) in cmdFullSong and cmdAiSong before anything starts, in tests/tools/real_validation.cpp

## Phase 2: User Story 1 - resume without resending (P1)

- [x] T003 [US1] In `runCliLoopCell`: key `loop:<key>#<n>`; serve a saved answer with the same hash (re-run recorded calls through the handlers, return the saved text, no process); `real.replay_diverged` on a differing hash; `real.uncertain` + wire `uncertain_not_resent` for a dispatched-only loop; otherwise write `loop_dispatch` before and `loop_answer`/`loop_failed` after (calls captured by a handler wrapper), in tests/tools/real_validation.cpp
- [x] T004 [US1] Pass the run's checkpoint to the CLI loop runner (global set by cmdFullSong and cmdAiSong) and report `loops_replayed`, `loops_uncertain`, `loops_refused` in `cliRunJson`, in tests/tools/real_validation.cpp

## Phase 3: User Story 2 - attempt numbering (P2)

- [x] T005 [US2] Parse `--attempt N` (1..99, default 1) for fullsong and aisong on both backends, record it on the result record and set `g_cli->attempt`, and add it to the option rows, in tests/tools/real_validation.cpp

## Phase 4: Tests and polish

- [x] T006 Tests: rerun replays all loops with zero processes; removed `loop_answer` gives `real.uncertain` with nothing started; other backend refused; `--attempt 2` recorded; range refusals, in tests/qt/test_real_validation_cli.cpp
- [x] T007 Build and run test_real_validation_cli and test_real_validation_authz through the token

## Dependencies

T001 before T002-T004; T005 independent; T006 after T003-T005; T007 last.
