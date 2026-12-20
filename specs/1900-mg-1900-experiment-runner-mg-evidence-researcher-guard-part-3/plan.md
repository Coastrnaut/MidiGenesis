# Implementation Plan: Composite ranking resists a one-metric hack (MG-1900)

**Branch**: `feat/g005-runner` | **Date**: 2026-12-19 | **Spec**: [spec.md](spec.md)

## Summary

Add `mg_evidence composite-rank --candidates FILE (--profile NAME | --weights FILE) [--json]`: read a pool of candidate
metric values, build the weight profile (a built-in one through the product's profile resolver, or a researcher's weights
file), compare every pair metric by metric with the composite's own per-term fit, count robust wins (a win must survive
removing the winner's heaviest supporting metric), and report standings, rank, the unique winner or a tie, plus each
candidate's plain composite and `composite_first_not_winner`.

## Technical Context

**Language/Version**: C++20 (MSVC on Windows of record; GCC/Clang on Linux and macOS)

**Primary Dependencies**: mg_core analysis (WeightProfile, weightProfileFor, termFit, compositeScore; Qt-free),
mg_evidence_lib (command table, JSON input bounds)

**Storage**: none (reads two files)

**Testing**: CTest `evidence.composite_resists_hack` (label `evidence`): a CMake script running `mg_evidence composite-rank`
on planted pools in tests/evidence/g005/

**Target Platform**: Windows x64 of record; Linux and macOS dev builds

**Project Type**: CLI command of the experiment runner (`mg_evidence`)

**Performance Goals**: 500 candidates x 50 metrics ranks in under 2 s (pairwise, about 6 million term comparisons)

**Constraints**: Qt-free, offline, read-only, deterministic (std::map ordering, ids as tie order)

**Scale/Scope**: one new source file, registration, one test script with four planted pools

## Constitution Check

| Principle | Check | Result |
|---|---|---|
| I Native toolchains | C++/CMake only | Pass |
| II Local-first, offline, deterministic core | read-only, deterministic, mg_core used, not changed | Pass |
| III Modular engines | a new command in mg_evidence | Pass |
| IV Verified MIDI correctness | not touched | Pass |
| V Proportionate verification | planted hack pools with a plain-composite control | Pass |
| VI Honest quality claims | the output ranks metric fits; it never claims the winner is better music; an ungated range profile is refused | Pass |
| VII Provenance and privacy | no data leaves the machine | Pass |

Post-design re-check: unchanged, all pass.

## Project Structure

### Documentation (this feature)

```text
specs/1900-mg-1900-experiment-runner-mg-evidence-researcher-guard-part-3/
├── spec.md, plan.md, research.md, data-model.md, quickstart.md
├── contracts/cli.md
├── checklists/
└── tasks.md
```

### Source Code (repository root)

```text
tools/evidence/composite_rank.cpp            # the command
tools/evidence/commands.h, commands.cpp, CMakeLists.txt
tests/evidence/g005/composite.cmake          # acceptance script
tests/evidence/g005/composite/*.json         # planted pools and weights
tests/evidence/CMakeLists.txt                # registration
```

## Complexity Tracking

None.
