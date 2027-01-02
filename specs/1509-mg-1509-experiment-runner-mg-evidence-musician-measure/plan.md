# Implementation Plan: The same passage of two candidates, with a switch between them (MG-1509)

**Branch**: `feat/done-main-2-0102` | **Date**: 2027-01-02 | **Spec**: [spec.md](spec.md)

## Summary

Nothing is built. This plan names the lines and tests that prove the passage and the switch in the A/B player.

## Technical Context

C++ with Qt Widgets, tests without a screen or sound device. No new file, option, stored data or contract, so there is no
research.md, data-model.md or contracts folder. No risk area.

## Constitution Check

V (honest verification): only tests that ran are named, with what they do not cover. All other principles: untouched. Pass.

## What proves each requirement

Code: `setLoopRegion` and `switchTo` in `src/gui/ab_audition_controller.cpp`; the bar fields in `src/gui/ab_audition_panel.cpp`;
`setSideA` in `src/gui/compare_dock.cpp`.

| Requirement | Test | Where |
|---|---|---|
| FR-001 | `test_loop_region_audition` | `exactLoopNoUnrelatedChanges` in `tests/gui/test_loop_region_audition.cpp`: bars 9 to 10 with one bar around them, the repeat's start and end in seconds; both songs unchanged. `panelLoopByKeyboard`: the same from the panel |
| FR-001 | `core.loop_region` | `tests/core_standalone/loop_region_check.cpp`: bars to time across a tempo and a metre change |
| FR-002 | `test_loop_region_audition` | `exactLoopNoUnrelatedChanges`: after the switch to B the same start and end, still playing |
| FR-003 | `test_ab_audition` | `compareDockSideA` in `tests/gui/test_ab_audition.cpp`: one stored candidate as side A, another as side B, both loaded |
| Edge cases | `test_loop_region_audition` | refusals for nothing loaded, bars out of range, a changed song, and external MIDI (`externalOutputHasNoLoop`) |

Not covered: no single test does all three steps with two stored candidates; the passage and the switch are proved with two
songs given to the player directly, the choice of two candidates in its own test. The passage test uses the same tempo on
both sides. For different tempos the code converts through the score position, but no test has a passage with them. Nothing was listened to.

Gate 43 (run 20270102T033636Z at e684946632, `.autonomy/evidence/MG-1807/20270102T033636Z/test-product.log`): all three
passed, tests 1971, 2140 and 6443.

## Project Structure

`specs/1509-mg-1509-experiment-runner-mg-evidence-musician-measure/`: spec.md, plan.md, quickstart.md, tasks.md, checklists/.
No source file changes.
