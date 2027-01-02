# Implementation Plan: A tie in both orders is shown as a tie (MG-5130)

**Branch**: `feat/small-3-0102` | **Date**: 2027-01-02 | **Spec**: [spec.md](spec.md)

## Summary

The words are on main (MG-1389). The case where both orders answer tie had no test; this feature adds it.

## Technical Context

Qt-free C++ core; a test only. No stored song data and no risk area, so there is no research.md, data-model.md or contracts folder.

## Constitution Check

V (honest verification): no build or test has run yet; the log of the first green run is named when it exists. All other
principles: untouched. Pass.

## What proves each requirement

Code: `judgeDecisionText` in `src/orchestration/pairwise_judge.cpp` (unchanged).

| Requirement | Test | Where |
|---|---|---|
| FR-001, FR-002 | `backlog.cap_0099.ac01_show_judge_order_disagreement_tie` | `ac01` in `tests/core_standalone/ab_player_text_check.cpp`: the whole text is compared, so a winner or "disagree" in it fails |
| SC-002 | same | `ac01` also has a tie from disagreement, which says "The two orders disagree" |

Not covered: The panel that shows the text is not opened here.

## Project Structure

`specs/5130-mg-5130-judge-ties/`: spec.md, plan.md, quickstart.md, tasks.md, checklists/.
Changed: `tests/core_standalone/ab_player_text_check.cpp`.
