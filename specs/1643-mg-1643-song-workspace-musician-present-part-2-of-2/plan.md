# Implementation Plan: Recovery listing, explicit last branch, one-move section history, reported dropped notes

**Branch**: `feat/spec-ahead-2` | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

## Summary

1. **AC-1** new `include/midigenesis/workspace/recovery_listing.h` / `src/workspace/recovery_listing.cpp`:
   `recoveryListing(originalFolder, databaseFileName, open)` opens the original read-only, finds its last verified
   version (newest whose `snapshotAt` succeeds and has no `verifyGraph(true)` finding), checks at most
   `kRecoveryListLimit` (200) sibling folders for a database with the same workspace id, opens each read-only, labels
   it with MG-1642b `songLabel`, and lists missing versions with MG-1642b `compareHistories` (only-first).
2. **AC-2** new `include/midigenesis/workspace/last_branch.h` / `src/workspace/last_branch.cpp`:
   `recordLastBranch(service, branchId)` writes the song-wide view preference (scope `song`, key `last_branch`) through
   `setViewPreference` (service.h:360); `reopenBranch(service)` reads it, resolves it with `resolveSwitchTarget`
   (MG-382, refuses archived and unknown) and returns {branch, message}; it writes nothing and never touches proposals.
3. **AC-3** new `include/midigenesis/workspace/section_move_detect.h` / `src/workspace/section_move_detect.cpp`:
   `detectSectionMoves(from, to)` per the clarification rule; `historyFacts` (history_search.h:86) uses it so the entry's
   `summary` names the move and leaves out the notes it explains; `HistoryEntry` gains `sectionMoves`.
   `VersionDiff` and `studio branch diff` output stay unchanged.
4. **AC-4** `src/mgl/transaction.cpp` `replaceRegion` (:105) collects each skipped clash into the receipt;
   `include/midigenesis/mgl/transaction.h` `TxReceipt` gains `std::vector<DroppedNote> droppedOverlaps`. Music,
   diagnostics and revisions unchanged.

GUI split MG-1643-gui (studio window slot): recovery browser entries, the reopen message in the shell
(`StudioShell::restoreViewSession`, studio_shell.cpp:2394, calls `reopenBranch` and `recordLastBranch` on switch),
and the dropped-note list in the patch review.

## Technical Context

**Language/Version**: C++20 (MSVC, GCC, Clang)
**Primary Dependencies**: MG-346, MG-349, MG-382, MG-387, MG-437, MG-159; MG-1642b `song_origin.h` (AC-1)
**Storage**: one view preference key (`song`/`last_branch`), view state only; no history change
**Testing**: AC-1 QtTest `tests/workspace_qt/test_recovery_listing.cpp` (real SQLite restore) in
`tests/workspace_saving.cmake`; AC-2, AC-3 Qt-free checks in `tests/core_standalone/` registered in
`tests/workspace_alternatives.cmake`; AC-4 Qt-free check `tests/core_standalone/replace_region_dropped_check.cpp`
registered in `tests/core/CMakeLists.txt`
**Target Platform**: Windows x64 (record), Linux, macOS
**Project Type**: library (core) + GUI split
**Performance Goals**: listing bounded by 200 sibling folders; move detection linear in notes
**Constraints**: mg_core Qt-free; recovery and reopen read only (the single view preference write happens on switch);
no network; stored songs replay unchanged
**Scale/Scope**: about 5 h in total, hence the split once proposed (withdrawn 2026-12-23: one id builds all) (MG-1643 = AC-3, AC-4; MG-1643b = AC-1, AC-2)

## Constitution Check

- Qt-free core: all product code in `src/workspace` and `src/mgl`. PASS
- Single durable Song Workspace Service: no new mutable song state; the last branch is view state like MG-404. PASS
- No destructive default: recovery opens copies read-only and never replaces the original. PASS
- Stored projects replay unchanged: patch music identical; the added receipt list is not stored in songs. PASS
- Song kinds: AC-4 covers both workspace and classic projects (the replacement acts on the score); AC-1..AC-3
  workspace songs only. PASS
- Offline, no provider: nothing here sends. PASS

## Project Structure

### Documentation (this feature)

```text
specs/1643-mg-1643-song-workspace-musician-present-part-2-of-2/
├── plan.md, research.md, data-model.md, quickstart.md
├── contracts/recovery-and-history.md
└── tasks.md
```

### Source Code (repository root)

```text
include/midigenesis/workspace/recovery_listing.h, src/workspace/recovery_listing.cpp        AC-1
include/midigenesis/workspace/last_branch.h, src/workspace/last_branch.cpp                  AC-2
include/midigenesis/workspace/section_move_detect.h, src/workspace/section_move_detect.cpp  AC-3
include/midigenesis/workspace/history_search.h, src/workspace/history_search.cpp            AC-3 (shared with MG-1642 AC-1)
include/midigenesis/mgl/transaction.h, src/mgl/transaction.cpp                              AC-4
tests/workspace_qt/test_recovery_listing.cpp           backlog.cap_0231.ac01_recovery_listing
tests/core_standalone/last_branch_check.cpp            backlog.cap_0231.ac02_last_branch_explicit
tests/core_standalone/section_move_history_check.cpp   backlog.cap_0231.ac03_section_move_one_change
tests/core_standalone/replace_region_dropped_check.cpp backlog.cap_0231.ac04_replace_region_reports_dropped
```

## Complexity Tracking

None.
