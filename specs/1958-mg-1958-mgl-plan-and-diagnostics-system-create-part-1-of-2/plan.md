# Implementation Plan: Loop refused and limit-stop counts, and an optional repeat-fail stop

**Branch**: `feat/r7-g050-mgl` | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

## Summary

Every MG-758 autonomy loop run gets a `counts` record (brief id, refused, limit stop, repeat-fail stop, the repeat-fail
option), filled when the run finishes, from the run's own steps. A pure helper sums the counts of many runs per brief
id. The MG-761 rule policy gains one optional rule, `repeat_fail`, read from a new progress field the loop fills (how
many of the most recent iterations in a row located the same fault and kept no candidate). The rule is checked after
every existing rule and is off unless set. Studio `auto run` takes `repeat_fail` in `--stop`, lists the outcome and
reports `counts` with the brief id = the SHA-256 of the brief file (or of the plan or mock-script file without one).

## Technical Context

**Language/Version**: C++20 (MSVC, CMake presets)
**Primary Dependencies**: mg_core orchestration (autonomy loop, stop rules); mg_studio_cli (`auto` group)
**Storage**: none new (the counts travel in the run result and the run_end decision record)
**Testing**: CTest, a Qt-free mg_core_tests program on the shared autonomy loop fixture
**Target Platform**: Windows x64 primary; Linux and macOS development
**Project Type**: library + CLI
**Performance Goals**: none (one pass over the run's steps)
**Constraints**: Qt-free core; offline; existing runs unchanged when the option is unset; the existing iteration bound
**Scale/Scope**: about 150 lines of product code, one test program

## Constitution Check

- Qt-free core: the change is in mg_core orchestration and the studio CLI; no Qt. PASS
- Offline default, no spend: the loop and `auto` group stay offline/mock; nothing is sent. PASS
- Honest claims: the counts are records; no quality claim (FR-007). PASS
- Determinism and preserved fixtures: the rule is off by default and checked last; no golden changes expected. PASS
- Public contract change (CLI `--stop` field, outcome list, result field) carries the MG id and regenerated catalogues. PASS

## Project Structure

```text
include/midigenesis/orchestration/autonomy_loop.h   # LoopCounts, LoopRun::counts, LoopOptions::briefId,
                                                     # LoopProgress::repeatFailures, BriefLoopCounts, sumLoopCountsByBrief
include/midigenesis/orchestration/autonomy_stop.h   # StopRules::repeatFail, "repeat_fail" in kStopRuleNames
src/orchestration/autonomy/autonomy_loop.cpp        # repeat-failure tracking, counts at finish, JSON, sum
src/orchestration/autonomy/autonomy_stop.cpp        # validation 2..64, the rule (last)
src/cli/studio/studio_auto.cpp                      # --stop repeat_fail, outcome, counts, brief id
tests/r6/autonomy/stop/loop_counts_check.cpp        # ai.loop_refused_limit_counts
tests/core/CMakeLists.txt                           # registration
```

**Structure Decision**: extend the existing loop and stop-rule units; no new library.

## Complexity Tracking

None.
