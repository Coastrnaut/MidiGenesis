# Implementation Plan: Reproduce reports its identities, its trace and its limits (MG-3832)

**Branch**: `feat/g-open-points` | **Date**: 2026-12-21 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/3832-mg-3832-reproduce-identities-and-trace/spec.md`

## Summary

`studio reproduce` keeps its report and gains new entries: three separate answers, the differences of the build, the transform trace, the seed scope, the model request and the plan as two records, two labelled comparisons, the distribution over seeds and the lineage. The parts that need no project live in the MGL module of the core, the lineage check in the workspace module. The export manifest gains the seed scope, the model request and the plan.

## Technical Context

**Language/Version**: C++20 (MSVC, GCC, Apple Clang)

**Primary Dependencies**: `mg_core` (compiler, replay, history description, archive); the studio command registry

**Storage**: nothing new is stored in a song or project; the manifest file of an export gains three entries

**Testing**: CTest; one Qt-free check program with a case per acceptance point; one program with real archives for the lineage

**Target Platform**: Windows x64 (record), Linux x64 and macOS arm64 (development)

**Project Type**: desktop application with command line and core library

**Performance Goals**: at most ten compiles of the plan for a default report (one replay, one repeat, eight seeds)

**Constraints**: Qt-free core, offline, deterministic, read only; no existing field, outcome or exit code changes

**Scale/Scope**: three core file pairs (about 500 lines), one command with three new options, one manifest

## Constitution Check

- I Native toolchains: no platform code. Pass.
- II Local-first, deterministic: no network, clock or random number beyond the plan's own seeds; seeds are listed. Pass.
- III Modular engines: the core modules do not depend on the command line. Pass.
- IV Verified MIDI: nothing new is written to MIDI. Pass.
- V Honest verification: one test per acceptance point, each with its planted failure run. Pass.
- VI Honest quality: the report says what it did not measure and gives no number for it. Pass.
- VII Provenance and privacy: only the model name and the audit number that the project already shows; no prompt text, no paths. Pass.
- Studio 2.0: reads through the workspace service; no mutation. Pass.

Checked again after the design: unchanged.

## Project Structure

### Documentation (this feature)

```text
specs/3832-mg-3832-reproduce-identities-and-trace/
├── spec.md, plan.md, research.md, data-model.md, quickstart.md, tasks.md
├── contracts/reproduce-report.md
└── checklists/requirements.md, reproduce.md
```

### Source Code (repository root)

```text
include/midigenesis/mgl/transform_trace.h, src/mgl/transform_trace.cpp         # new: the transform trace
include/midigenesis/mgl/replay_report.h, src/mgl/replay_report.cpp            # new: seed scope, seed distribution, plan comparison
include/midigenesis/mgl/replay.h, src/mgl/replay.cpp                          # Replay keeps the trace
include/midigenesis/workspace/lineage_check.h, src/workspace/lineage_check.cpp # new: chain and archive check
src/cli/studio/studio_reproduce.cpp                                           # the new entries and options
include/midigenesis/export/package.h, src/export/package.cpp                  # the three manifest entries
src/cli/studio/studio_album_export.cpp                                        # passes the recorded model request
tests/core_standalone/reproduce_identities_check.cpp                          # new: ac02, ac03, ac04, ac05, ac07, ac08
tests/cli/studio/reproduce/test_mg3832_lineage.cpp                            # new: ac06 with real archives
docs/cli/README.md                                                            # the options and the entries
```

**Structure Decision**: the existing single project; three new core file pairs.

## Complexity Tracking

No violation to justify.
