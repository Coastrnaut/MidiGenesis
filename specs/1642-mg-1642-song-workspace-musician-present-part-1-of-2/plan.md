# Implementation Plan: Change source, restored-copy label, merge bases, compare by id

**Branch**: `feat/spec-ahead-2` | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

## Summary

Four read-only additions in the Qt-free workspace module, each with its own acceptance test:

1. **AC-1**: `HistoryEntry` gains `mergedVia` (a list of `MergeLink{sequence, targetBranch}`). `HistoryIndex::build`
   fills it and `extend` refreshes it (a later merge carries older versions), from `RevisionGraph` (`isAncestor`) using
   the carry rule of the clarification. File: `include/midigenesis/workspace/history_search.h`, `src/workspace/history_search.cpp`.
2. **AC-2**: new `include/midigenesis/workspace/song_origin.h` / `src/workspace/song_origin.cpp`: `songLabel(store
   reader)` reads the newest `workspace.restored` event (`StoreReader::events`, restore.cpp:234 writes backup id and
   time); `compareHistories(a, b)` matches versions by id and refuses different workspace ids (`ws.compare.unrelated`).
3. **AC-3**: `RevisionGraph::mergeBases(a, b)` (all common ancestors not an ancestor of another common ancestor, by
   sequence) beside `nearestCommonAncestor` (revision_graph.h:56); new `include/midigenesis/workspace/merge_bases.h` /
   `src/workspace/merge_bases.cpp`: `mergeBaseReport(service, currentRef, incomingRef)` → per base two `VersionDiff`s
   (`diffVersions`, version_diff.h:107); no base → `ws.merge.unrelated`.
4. **AC-5**: test only, plus nothing in product code unless the test finds a fault: the studio command line's `branch
   diff --from <id> --to <id>` and `diffVersions` must report the fingerprints of exactly the two versions;
   `nameVersion` and `branches` are used as they are.

GUI split MG-1642-gui (studio window slot): showing the link, the label, the comparison and the two-version chooser.

## Technical Context

**Language/Version**: C++20 (MSVC, GCC, Clang)
**Primary Dependencies**: none new; history search (MG-387), revision graph (MG-377), version diff (MG-383), restore (MG-349)
**Storage**: none new; reads only
**Testing**: Qt-free core checks under `tests/core_standalone/` registered in `tests/workspace_alternatives.cmake`
(AC-1, AC-3, AC-5); a QtTest under `tests/workspace_qt/` for AC-2 (needs a real backup and restore), registered in
`tests/workspace_saving.cmake`
**Target Platform**: Windows x64 (record), Linux, macOS
**Project Type**: library (core) + studio command line + GUI split
**Performance Goals**: `mergedVia` costs one ancestor walk per merge (merges are few); mergeBases linear in history
**Constraints**: mg_core Qt-free; no writes; no network
**Scale/Scope**: about 4-5 h in total, hence the split once proposed (withdrawn 2026-12-23: one id builds all) in the spec Assumptions (MG-1642 = AC-3, AC-5; MG-1642b = AC-1, AC-2)

## Constitution Check

- Qt-free core: all product code in `src/workspace`. PASS
- Single durable Song Workspace Service: read-only; no new mutable state. PASS
- Stored projects replay unchanged: no stored field added; `mergedVia` is derived in memory; CLI output unchanged. PASS
- Song kinds: workspace songs only (classic `.mgproj` has no history). PASS
- Offline: no network objects. PASS

## Project Structure

### Documentation (this feature)

```text
specs/1642-mg-1642-song-workspace-musician-present-part-1-of-2/
├── plan.md, research.md, data-model.md, quickstart.md
├── contracts/history-and-merge.md
└── tasks.md
```

### Source Code (repository root)

```text
include/midigenesis/workspace/history_search.h, src/workspace/history_search.cpp   AC-1 mergedVia
include/midigenesis/workspace/song_origin.h, src/workspace/song_origin.cpp         AC-2
include/midigenesis/workspace/revision_graph.h, src/workspace/revision_graph.cpp   AC-3 mergeBases
include/midigenesis/workspace/merge_bases.h, src/workspace/merge_bases.cpp         AC-3 report
tests/core_standalone/change_source_check.cpp        backlog.cap_0230.ac01_search_names_change_source
tests/workspace_qt/test_restored_copy_label.cpp      backlog.cap_0230.ac02_restored_copy_labelled
tests/core_standalone/merge_bases_check.cpp          backlog.cap_0230.ac03_merge_reports_both_bases
tests/core_standalone/compare_by_id_check.cpp        backlog.cap_0230.ac05_compare_two_versions_by_id
```

New sources are picked up by the module glob (src/CMakeLists.txt:12); only test registrations are CMake edits.

## Complexity Tracking

None.
