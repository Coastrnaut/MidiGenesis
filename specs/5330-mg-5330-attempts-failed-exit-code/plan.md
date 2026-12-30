# Implementation Plan: Every attempt failed ends with the exit code of a refused plan

**Branch**: `feat/g17-small-faults` (MG-5330) | **Date**: 2026-12-29 | **Spec**: [spec.md](spec.md)

## Summary

One row in the table of exit codes, one row in the guide, and the exit code in the test that already plays the case.

## Technical Context

C++20, Qt-free; no new dependency, no storage, no network. Testing: the core check of MG-1406 with a mock model.

## Constitution Check

Principles I to V: pass (offline, Qt-free, the test shows the fault at the old code). Post-design re-check: unchanged, pass.

## Design by FR

| FR | Where | Change |
|---|---|---|
| FR-001 | `src/cli/studio/studio_core.cpp` (studioErrorCodes, exitCodeFor) | `studio.song.attempts_failed` stands beside `studio.song.plan` |
| FR-002 | `src/cli/studio/studio_song.cpp` | not touched |
| FR-003 | `docs/cli/README.md`, table "Error codes" | one row |

## Project Structure

`specs/5330-mg-5330-attempts-failed-exit-code/` (spec, plan, research, contracts/exit-code.md, quickstart, tasks, checklists);
`src/cli/studio/studio_core.cpp`; `tests/cli/studio/song/best_of_n_check.cpp`, `tests/cli/studio/core/studio_core_check.cpp`;
`docs/cli/README.md`. There is no data-model.md: nothing is stored.
