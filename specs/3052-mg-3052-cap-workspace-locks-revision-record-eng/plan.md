# Implementation Plan: Revision record keeps identity across cosmetic renames (MG-3052)

**Branch**: `feat/spec-ahead-2` | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

## Summary

A Qt-free `ws::musicIdentity(const Composition&)` in a new include/midigenesis/workspace/music_identity.h and
src/workspace/music_identity.cpp: copy the score, blank the cosmetic fields (title, every track's name and group, every
section's label), clear every `locked` flag (tracks, sections, notes, chords) and erase `metadata["locks.regions"]` (the MG-443
region locks), then `sha256Hex("mg.music_identity/1\n" + toJson(copy).dump())` (core/project.h, core/score.h). A second
function `cosmeticOnly(child, firstParent)` (records and envelopes) is true when `envelopeHash` differs and music identity,
`lockHash`, `constraintHash` and `planHash` are all equal. `studio revision show` (src/cli/studio/studio_branch.cpp
`cmdRevisionShow` ~308) adds `music_identity` and `cosmetic_only` (false without a parent); its output schema (~604) gains the
two optional properties. Nothing is stored, so stored projects replay unchanged. Track and note ids already survive renames
(StableIds); the test proves it with `diffEnvelopes` (version_diff.h).

## Technical Context

**Language/Version**: C++20

**Primary Dependencies**: `Composition`, `toJson(const Composition&)` (core/score.h); `sha256Hex` (core/project.h); `WorkspaceService::snapshotAt`, `RevisionRecord` (service.h, store.h); `diffEnvelopes` (version_diff.h)

**Storage**: none added

**Testing**: CTest; new Qt-free program `music_identity_check` (tests/core_standalone/music_identity_check.cpp, in-memory workspace) registered in tests/workspace/CMakeLists.txt; the `studio revision show` fields checked by a second program `revision_identity_check` built with `mg_reports_program` in tests/cli/studio/reports/reports.cmake (the Qt-free studio command layer, mg_studio_cli), as other studio report checks are

**Target Platform**: Windows x64 record; Linux and macOS build

**Project Type**: mg_core library plus the studio CLI

**Performance Goals**: one copy and one hash per shown version

**Constraints**: Qt-free core; no stored field; existing revision show fields unchanged; existing hashes unchanged

**Scale/Scope**: one new header and source, one CLI edit, one test program

## Constitution Check

- I/II: mg_core, no Qt, no network; deterministic hash with a domain label. PASS.
- V/VI: planted identity breaks rejected. PASS.
- Studio 2.0: renames still go through the single commit path as versions; no stored field; replay unchanged. PASS.

Re-check after design: PASS.

## Project Structure

```text
include/midigenesis/workspace/music_identity.h
src/workspace/music_identity.cpp                   # mg_core glob (re-configure)
src/cli/studio/studio_branch.cpp                   # revision show: music_identity, cosmetic_only
tests/core_standalone/music_identity_check.cpp
tests/workspace/CMakeLists.txt                     # backlog.mg_3052.* core registration
tests/cli/studio/reports/revision_identity_check.cpp
tests/cli/studio/reports/reports.cmake             # backlog.mg_3052.ac01_revision_show_fields
```

## Splits

None.

## Complexity Tracking

None.
