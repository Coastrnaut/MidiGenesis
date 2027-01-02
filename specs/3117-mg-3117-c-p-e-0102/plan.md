# Implementation Plan: A request that never ends is given up after 30 seconds (MG-3117)

**Branch**: `feat/small-4-0102` | **Date**: 2027-01-02 | **Spec**: [spec.md](spec.md)

## Summary

The time limit came with MG-2215, tested inside one process. A built program can still hang at its end, because a reading
thread holds the input; `finish()` in `src/cli_ws/main.cpp` and the same lines in `studio_core_host_main.cpp` prevent that.
This feature tests the built programs.

## Technical Context

Qt test with `QProcess`, own temporary folders. No product change or stored data; not in a risk area: no research.md,
data-model.md or contracts.

## Constitution Check

V (honest verification): not built or run yet; the log of the first green run is named when it exists. Others untouched. Pass.

## What proves each requirement

| Requirement | Test | Where |
|---|---|---|
| FR-001 to FR-004 | `cli.mg3117.open_pipe` | `tests/cli/studio/core/test_mg3117_open_pipe.cpp`: three waiting programs, one stopped at 10 seconds, at the same time |

Planted fault, not run: `closeout/plants-small/3117-no-direct-end.patch`; the test must be red at second 45.
Not covered: `midigenesis_ws studio --request -`, which shares the read and the end of `midigenesis_ws command`.

## Project Structure

Registered in `tests/cli/CMakeLists.txt`.
