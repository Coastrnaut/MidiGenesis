# Implementation Plan: Drafts that are stored can be read again (MG-5018)

**Branch**: `feat/mg-5018-drafts-stay-readable` | **Date**: 2026-12-26 | **Spec**: [spec.md](spec.md)

## Summary

The draft bundle gets one measure: the length of what it writes. A changed draft is refused when the stored form would pass 4 MiB and would get
longer. The reader takes what an earlier version could write at most. Every caller already shows or handles the refusal, so nothing else changes.

## Technical Context

**Language/Version**: C++20 (MSVC, GCC, Clang)

**Primary Dependencies**: none new; the project's own JSON writer

**Storage**: unchanged format `mg.studio.drafts/1` in the song's checkpoints

**Testing**: the standalone check of the plan bridge; Qt Test, offscreen, the studio window on a temporary song folder

**Target Platform**: Windows x64; Linux and macOS as development platforms

**Project Type**: desktop application with a core library

**Performance Goals**: a keystroke measures only the changed draft, not the other drafts of the branch

**Constraints**: what this version stores stays readable for earlier versions; a refusal writes nothing

**Scale/Scope**: one class in the core, one sentence

## Constitution Check

- Platforms: no platform code. Pass.
- Core without Qt: the change is in the core and uses nothing new. Pass.
- Offline default: nothing is sent. Pass.
- Durable composition: a text is refused before the write, never lost after it. Pass.
- Evidence: a test that shows the fault, and a planted fault for each repair. Pass.

Checked again after the design: no change.

## Project Structure

### Documentation (this feature)

```text
specs/5018-mg-5018-drafts-stay-readable/
├── plan.md, research.md, data-model.md, quickstart.md
├── contracts/draft-limit.md
├── checklists/
└── tasks.md
```

### Source Code (repository root)

```text
include/midigenesis/workspace/plan_bridge.h               # the two limits, the measured length
src/workspace/plan_bridge.cpp                             # measuring, refusing, reading
tests/core_standalone/workspace_plan_bridge_check.cpp     # limits, characters, older bundles
tests/gui/test_mg5018_drafts_stay_readable.cpp            # the studio window
docs/guides/professional.md                               # the limit, where the kept texts are explained
```

**Structure Decision**: The existing folders; one new test file.

## Complexity Tracking

No violations.
