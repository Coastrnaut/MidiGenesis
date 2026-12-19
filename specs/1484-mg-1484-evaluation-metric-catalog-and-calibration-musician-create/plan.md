# Implementation Plan: Re-analyse a saved song and keep both results

**Branch**: `feat/g015-evaluation` | **Date**: 2026-12-19 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/1484-mg-1484-evaluation-metric-catalog-and-calibration-musician-create/spec.md`

## Summary

New Qt-free module `ws::AnalysisShelf` (workspace/analysis_shelf.h/.cpp): an append-only folder of analysis records,
`<root>/<revision id>/<sha256(version)>.json`, schema `mg.analysis_record/1` (revision, score hash, analyser version,
result). `ws::reanalyse(service, revisionId, analyser, shelf)` reads the revision with `WorkspaceService::snapshotAt`
(read-only), runs the analyser on `envelope.score`, and stores the record; it never stages or commits. Records are written
with the core atomic writer (`platform::saveAtomic`, MG-1025). `list(revision, currentScoreHash)` returns every record,
flags stale and damaged ones. `defaultAnalyser()` = core metrics (`analysis::computeMetrics`) under `kEngineVersion`.

## Technical Context

**Language/Version**: C++20

**Primary Dependencies**: mg_core: WorkspaceService (service.h), envelope, content hash (sha256), core Json, platform
saveAtomic/bounded read, analysis::computeMetrics

**Storage**: plain files under a caller-named folder (no SQLite schema change)

**Testing**: program `analysis_shelf_check`, test `ws.analysis.reanalyse_keeps_both` (MemoryWorkspaceStore + temp folder)

**Target Platform**: Windows x64 of record; Linux/macOS dev

**Project Type**: native library

**Performance Goals**: one analysis per call; listing is linear in records

**Constraints**: append-only; never commits; deterministic JSON; Qt-free; no network

**Scale/Scope**: 1 header, 1 source, 1 test, CMake source entry

## Constitution Check

- I. Native C++/CMake. PASS
- II. Local-first, offline, deterministic, Qt-free. PASS
- III. Modular: a separate shelf beside the workspace service; the service API is used read-only. PASS
- IV. MIDI correctness: the score is never written (test compares head token, revision count, score hash). PASS
- V. Proportionate verification: one program test with conflict, idempotency, stale and damaged cases. PASS
- VI. Honest quality: stores results as given; changes no metric. PASS
- VII. Provenance/privacy: records hold ids, hashes and versions only; no credentials or paths. Studio 2.0 rule "persist
  every validated output before display" is respected (atomic write before return). PASS

Post-design: PASS.

## Project Structure

```text
include/midigenesis/workspace/analysis_shelf.h
src/workspace/analysis_shelf.cpp
src/CMakeLists.txt                          # mg_core sources
tests/core_standalone/analysis_shelf_check.cpp
tests/CMakeLists.txt or a workspace test cmake file   # registration
```

**Structure Decision**: a file shelf like the MG-3631 replay cache, so the SQLite workspace schema stays unchanged.

## Complexity Tracking

No violations.
