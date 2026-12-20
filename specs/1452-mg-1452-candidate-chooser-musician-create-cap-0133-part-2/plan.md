# Implementation Plan: A re-imported MIDI file becomes a candidate against the version it came from

**Branch**: `feat/g-candidate-chooser` | **Date**: 2026-12-20 | **Spec**: [spec.md](spec.md)

## Summary

A core function reads an edited MIDI file, finds the version it was exported from (named by the caller or read from the
MG-510 export manifest beside the file), opens a new draft branch at that version and commits the file's music there as
a file import by the person. It returns the origin, the branch, the new version and per-category counts (notes added,
removed, changed; controller events added, removed; tempo changes). Main and every other branch keep their heads.

## Technical Context

**Language/Version**: C++20

**Primary Dependencies**: none new; MG-1392 MIDI reading (`readLegacy`, `sameMidiMusic`, `applyManualEdit`), MG-510
export manifest, the workspace service (`snapshotAt`, `branches`, `createBranch`, `commit`), all used without contract
changes

**Storage**: song workspace (one branch record and one version per re-import; no schema change)

**Testing**: CTest `core.candidate.reimport_against_origin` (new, Qt-free, planted synthetic songs)

**Target Platform**: Windows, Linux, macOS (Qt-free core)

**Project Type**: desktop application, core library

**Performance Goals**: none beyond the existing reader; counting is O(n log n) in notes

**Constraints**: mg_core stays Qt-free; nothing is stored on refusal; no branch head other than the new draft moves

**Scale/Scope**: one header, one source file, one test program

## Constitution Check

- I (native toolchains): core C++ only, no Qt. Pass.
- II (offline, deterministic): no network; equal inputs give equal counts and content. Pass.
- III (one service writes): the only writes are the service's createBranch and commit. Pass.
- IV (MIDI correctness): the file and the origin are read by the same reader, so the counts compare like with like. Pass.
- V (proportionate verification): one targeted test with planted edits and planted refusals. Pass.
- VI (honest results): counts are counts of events, never quality. Pass.
- VII (privacy): only the file name and SHA-256 are recorded, as in MG-1392. Pass.
- Studio 2.0 (durable, human control): the candidate is a draft version; the person promotes it with the existing
  promotion. Pass.

Re-checked after design: no violation.

## Project Structure

```text
include/midigenesis/orchestration/reimport_candidate.h     # ReimportCounts, ReimportCandidate, functions
src/orchestration/candidates/reimport_candidate.cpp
tests/core_standalone/reimport_candidate_check.cpp
tests/candidate_comparison.cmake                            # registers core.candidate.reimport_against_origin
```

**Structure Decision**: beside the other candidate sources in `src/orchestration/candidates/` (globbed, no CMake list
change); the MG-1392 function stays untouched.

## Complexity Tracking

No violation.
