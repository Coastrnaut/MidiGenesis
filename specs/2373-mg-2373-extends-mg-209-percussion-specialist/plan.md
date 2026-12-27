# Implementation Plan: Percussion fill intent and ranking check (MG-2373)

**Branch**: `feat/r7-g136-roles` | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

## Summary

Add an opt-in fill-intent mark to the MG-209 percussion review: the fills it already detects are listed as fill intents
(with reason and counts) apart from the playability findings, and each finding in a fill bar is marked. The review
document gains `fill_intents` and `in_fill` only when marked. `midigenesis analyze FILE --drums` adds `drumReview` (the
marked review). A Qt-free check proves the fill intents and, with an independent oracle, the candidate ranking of
`proposeGrooves`, and refuses planted rankings.

## Technical Context

**Language/Version**: C++20
**Primary Dependencies**: mg_core (percussion specialist, MGL parser/compiler, CompositionState snapshot); midigenesis CLI
**Storage**: none
**Testing**: `mg_core_tests` program `perc_fill_ranking_check` (`backlog.r8_100.ac01`, `backlog.r8_100.ac02`); cmake
script `tests/cli/analyze_drums.cmake` (`backlog.r8_100.ac01_cli`); MG-209 `test_orch_percussion` unchanged
**Target Platform**: Windows x64, Linux, macOS
**Project Type**: library + CLI option
**Performance Goals**: the review is linear in notes; no extra dry runs
**Constraints**: default output byte-identical; no Qt in core; no provider
**Scale/Scope**: two edited core files, one CLI edit, one doc edit, two new test files

## Constitution Check

- Qt-free core, offline, deterministic: PASS. Preserve fixtures: PASS (opt-in; default bytes unchanged).
- Honest verification: PASS (independent oracle; planted rankings).

Post-design re-check: PASS.

## Project Structure

```text
include/midigenesis/orchestration/percussion_specialist.h    (PercOptions::markFillIntents, PercFillIntent, PercReview::fillIntents, fillIntentsMarked, PercFinding::inFill)
src/orchestration/specialists/percussion_specialist.cpp      (fill intents, in-fill marks, JSON when marked)
src/cli/main.cpp                                             (analyze --drums -> drumReview)
docs/cli/README.md                                           (the option)
tests/core_standalone/perc_fill_ranking_check.cpp            (new)
tests/cli/analyze_drums.cmake                                (new; first line cmake_minimum_required(VERSION 3.25))
tests/core/CMakeLists.txt, tests/cli/CMakeLists.txt, tests/governance/gate_core_step/core-step-dropped-tests.tsv
tests/resources/generated/reference/interfaces/interface-index.json (regenerated if the CLI option is indexed)
```

## Complexity Tracking

None.
