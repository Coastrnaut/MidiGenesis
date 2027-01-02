# Implementation Plan: The history replay reads sound-rules mark 3 as 3 (MG-5024)

**Branch**: `feat/done-main-0102` | **Date**: 2027-01-02 | **Spec**: [spec.md](spec.md)

## Summary

Nothing is built. MG-5322 repaired the fault; this plan names the lines that prove it for the history replay.

## Technical Context

Qt-free C++ core and the `studio song replay` command, offline. The mark is the existing metadata `mgl.sound_rules`; no
stored form changes, so there is no research.md, data-model.md or contracts folder. No risk area: a replay only reads.

## Constitution Check

II (deterministic core): a version is replayed under its own rules. V: only tests that ran are named. Pass.

## What proves each requirement

| Requirement | Test | Where |
|---|---|---|
| FR-001 | `backlog.mg_5322.ac01_sound_rules_replayed` | `src/mgl/replay.cpp` `soundRulesOfSong` ("3" gives 3), used by `src/workspace/history_replay.cpp` through `storedCompile`; test `soundRuleMarks` in `tests/cli/studio/reports/song_replay_check.cpp`, which first shows that rules 2 and 3 give different files |
| FR-002 | the same | the marks "2", "4", empty and none at the top of `soundRuleMarks`; the mixed history |
| FR-003 | the same | the history of three versions with one changed note |

Also: `backlog.mg_3487.ac01_stored_song_replay` (`songOfRulesThree`) for the single-song replay, `studio reproduce`.

Commits: e2a8cf23ed (tests first, red), 67e6aaa228 (repair).

Gate 43 (run 20270102T033636Z at e684946632, `.autonomy/evidence/MG-1807/20270102T033636Z/test-product.log`): tests 5126 and
4806 passed.

## Project Structure

`specs/5024-mg-5024-replay-sound-rules-mark3/`: spec.md, plan.md, quickstart.md, tasks.md, checklists/. No source file changes.
