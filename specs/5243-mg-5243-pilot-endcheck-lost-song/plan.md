# Implementation Plan: The end check finds a lost song behind the pilot

**Branch**: `feat/small-s2-cost-consent` | **Date**: 2027-01-01 | **Spec**: [spec.md](spec.md)

## Summary

`endCheck` already collects the starts of the event log and takes back those of MG-4858. Before a song without a folder counts as `not_run_pilot`, it is looked for in that list.

## Technical Context

C++20, Qt-free, read only. The report keeps its form (`mg.factory.endcheck/1`); one new failure code, `attempts.lost_maybe_paid`.

## Decisions

- A code of its own instead of `attempts.missing`, so that a person sees that money may be involved.
- The older test of the pilot rule removed a started song and expected a pass. That was this fault. It now removes the start from the event log too, for the case of a song that never started.

## Constitution Check

No network, no Qt in the core, nothing written. Pass, also after the design.

## Project Structure

```text
src/ai/factory/factory_endcheck.cpp                   the look at the event log
tests/core_standalone/factory_endcheck_check.cpp      the pilot block
docs/cli/README.md                                    the new code
```

## How to check

`ctest --preset agent-ninja-release -R "endcheck"`. Fault patch (not run): `5243-counts-as-not-run.patch` must turn the end check test red.
