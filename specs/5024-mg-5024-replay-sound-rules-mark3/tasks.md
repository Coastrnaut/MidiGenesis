# Tasks: The history replay reads sound-rules mark 3 as 3 (MG-5024)

**Input**: [spec.md](spec.md), [plan.md](plan.md). The work was done before this list (MG-5322). Boxes are open for the
independent reader; the log is gate 43's `test-product.log` (see plan.md) or a later gate's.

## User Story 1 - An unchanged song is not called different (P1)

- [x] T001 [US1] The test, red first, `soundRuleMarks` in `tests/cli/studio/reports/song_replay_check.cpp` (e2a8cf23ed). Test `backlog.mg_5322.ac01_sound_rules_replayed`.
- [x] T002 [US1] The mark 3 read as 3 by `soundRulesOfSong` in `src/mgl/replay.cpp`, used in `src/workspace/history_replay.cpp` (67e6aaa228). The same test.

## Dependencies

T002 turns T001 green.
