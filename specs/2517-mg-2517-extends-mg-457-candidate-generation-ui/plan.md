# Implementation Plan: MG-2517 Extends MG-457 Candidate generation UI

**Branch**: `feat/r7-g110-studio-window` | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

## Summary

A new Qt-free rule `mg::orch::groupCritiqueRounds(const std::vector<CritiqueRoundRecord>&)` (new files
include/midigenesis/orchestration/critique_groups.h and src/orchestration/critique_groups.cpp; durable_critique.* are
not touched) groups one loop's round records by the fact they cite (metric, kind, track, bar, bars), in the order of
the first round, and labels each group in words. A check (tests/core_standalone/critique_groups_check.cpp) builds
planted records, checks the groups and labels, and in a planted mode runs the same oracle on the passed MG-457 state
(one unlabelled row per round), which must be caught.

## Technical Context

**Language/Version**: C++20 | **Primary Dependencies**: mg_core (orchestration: CritiqueRoundRecord)
**Storage**: none (reads records only) | **Testing**: CTest, mg_core_tests check program
**Target Platform**: Windows, Linux, macOS | **Project Type**: core library
**Performance Goals**: linear in the number of rounds (at most kMaxIterationRounds per loop)
**Constraints**: Qt-free, offline, no record or schema change, goldens unchanged | **Scale/Scope**: 2 new source files, 1 check

## Constitution Check

- II Qt-free deterministic core: pure function in mg_core; same records give the same groups. Pass.
- VI honest: measured values shown as context, never a judgement; nothing recomputed. Pass.
- V proportionate verification: planted passed-state check. Pass.
Post-design: pass.

## Project Structure

```text
specs/2517-mg-2517-extends-mg-457-candidate-generation-ui/ plan.md research.md data-model.md quickstart.md contracts/critique-groups.md
include/midigenesis/orchestration/critique_groups.h
src/orchestration/critique_groups.cpp
tests/core_standalone/critique_groups_check.cpp
tests/candidate_comparison.cmake                         backlog.r8_244.ac01, backlog.r8_244.ac01_planted
tests/governance/gate_core_step/core-step-dropped-tests.tsv  sorted rows for the two tests
```

## Complexity Tracking

None.
