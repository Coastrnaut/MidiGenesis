# Implementation Plan: MG-2715 Fixed-point stop, revision cap and fresh samples (extends MG-761)

**Branch**: `feat/spec-ahead-3` | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

## Summary

Extend `StopRules` (include/midigenesis/orchestration/autonomy_stop.h) with `fixedPoint` (bool, default false),
`revisionCap` (optional 1..64) and `freshSamples` (bool, default false, needs `evaluationBudget`); add the rule names
`fixed_point` and `revision_cap` to `kStopRuleNames` in check order; give `LoopProgress`
(include/midigenesis/orchestration/autonomy_loop.h:108) a `repeatedRevision` flag set by the loop from the set of
revisions evaluated in the run; add the fresh-samples phase to `AutonomyLoop::run` (src/orchestration/autonomy/
autonomy_loop.cpp, around the repair loop at ~475); extend `AnytimeRecord` with `phase` and `seed`; parse the new keys in
the mock-script stop object (autonomy_loop.cpp:924).

Amendment 2026-12-26 (spec Session 2026-12-26, research R1 and R4 amended): when any new option is on, `AutonomyLoop::run`
keeps a run-best candidate over every evaluated song the run may keep (iteration 0, repair candidates that passed the
recheck and the recurrence guard, including ones the selection refused, fresh samples); the fresh phase starts from it and it is
staged as the final revision with a `select` step when it is not the draft head, also when no fresh phase ran. Fresh
sample k uses seed run seed + last + k. Tests: ac02 gains a selection case (a selector that refuses every candidate; a repair candidate that is
the run's best by the MG-761 objective is kept) and the seed case expects the fresh seeds after the repair seeds; plants R-g and R-h live
outside the repo in C:/GIT/MidiGenesis-tmp/w-2715/. Expected test changes (no golden song changes): ac02's seed
expectation {2, 3, 4} becomes {5, 6, 7} (run seed 1, revision_cap 3); tests/cli/group4/auto_fresh_end_to_end.cmake is
checked for seed values.

## Technical Context

**Language/Version**: C++20. **Primary Dependencies**: mg_core orchestration (autonomy loop, stop policy, greedy
selector at autonomy_loop.cpp:324). **Storage**: the loop run JSON (schema mg.auto.loop/1; new fields optional, written
only when used, so default runs serialise byte-identically). **Testing**: new check program `auto_fixed_point_check` in
mg_core_tests registered as `backlog.r8_442.ac01`, `ac02`, `ac03` (three modes), plus the existing core.r6_auto_stop_rules
and core.r6_auto_anytime_curve unchanged. **Constraints**: offline, mock only, 0 USD; defaults unchanged.
**Scale/Scope**: two rules, one phase.

## Constitution Check

- Deterministic offline core, Qt-free. PASS
- Stored runs and scripts unchanged at defaults (new JSON keys omitted when unused). PASS
- No metric or registry change (decision 325). PASS
Post-design: PASS.

## Project Structure

```text
include/midigenesis/orchestration/autonomy_stop.h    # StopRules fields, rule names
src/orchestration/autonomy/autonomy_stop.cpp         # validate + stop(): fixed_point after budget_evaluations, revision_cap before patience
include/midigenesis/orchestration/autonomy_loop.h    # LoopProgress::repeatedRevision; AnytimeRecord phase, seed; LoopRun freshOutcome
src/orchestration/autonomy/autonomy_loop.cpp         # evaluated-revision set; fresh phase; final select step; JSON
tests/r6/autonomy/stop/auto_fixed_point_check.cpp    # new
tests/r6/autonomy/stop/scripts/                      # new mock scripts (fixed point; worse round 3; fresh better)
tests/core/CMakeLists.txt                            # ac01..ac03 beside core.r6_auto_stop_rules (line 1062)
```

## Complexity Tracking

None.
