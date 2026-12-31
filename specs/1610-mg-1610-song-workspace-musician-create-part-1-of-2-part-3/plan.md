# Implementation Plan: Clear a lock, then edit, in two versions

**Branch**: `feat/spec-ahead-4` | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

## Summary

Coverage of existing service rules as the CAP-0223 AC-3 acceptance test: a new Qt-free core check `lock_clear_edit_check` drives
`WorkspaceService` on one in-memory song through three refused attempts and the allowed two-version path, and reads the stored record of the
lock change. No product change is expected. Test `backlog.cap_0223.ac03_lock_clear_then_edit_two_commits`.

## Technical Context

**Language/Version**: C++20 | **Primary Dependencies**: mg_core (src/workspace) | **Storage**: MemoryWorkspaceStore (in memory) | **Testing**:
`mg_test_program(mg_core_tests ...)` in tests/workspace_alternatives.cmake | **Target Platform**: Windows x64, Linux, macOS CI | **Project
Type**: library check | **Performance Goals**: under 1 s | **Constraints**: Qt-free, offline | **Scale/Scope**: 1 new test file, 1 CMake block

## Code read

- src/workspace/service.cpp:596-643: when the lock summary changes, a non-person caller gets `ws.service.not_permitted` (611-612); a kind other
  than LockChange (and not a restore) gets `ws.service.locked` "lock changes need kind lock_change" (613-614); a non-interactive caller needs the
  override (623-635).
- service.cpp:652-659: a LockChange whose content differs from the base once lock marks are copied over is refused
  `ws.service.lock_change_content`; 663-667 the same for heard changes in locked bars.
- service.cpp:860-867: the commit event records `kind` (changeKindName, "lock_change" at 338) and `author_type`.
- include/midigenesis/workspace/service.h:71-74 `Actor::user()`, `Actor::agent(role)`, `Actor::cli(...)`; 181-191 `RevisionMetadata`
  (`authorType`, `author`, `operation`) read by `revisionMetadata(revision)` (327).
- tests/core_standalone/workspace_service_check.cpp:385-430 `checkCliLockOverrideAndLockChangeContent` already proves the combined refusal
  and the CLI override; its helpers `change(...)` and `scoreWith(...)` are local to that file, so the new check has its own small helpers.
- tests/workspace_alternatives.cmake:110-149: CAP-0223 AC-1, 2, 4, 5, 6 are registered; AC-3 is missing between AC-2 (124) and AC-4 (132).

## Design

1. tests/core_standalone/lock_clear_edit_check.cpp: one song (one track, two notes); the person locks note 2 (LockChange, `Actor::user()`).
   Refused, each leaving head and history length unchanged: (a) LockChange clearing the lock and moving the note, by the person, commit and
   stage (`ws.service.lock_change_content`); (b) LockChange clearing the lock by `Actor::agent("arranger")` (`ws.service.not_permitted`);
   (c) ManualEdit clearing the lock by the person (`ws.service.locked`). Allowed: (d) LockChange clearing only, by the person: one version;
   `revisionMetadata` gives `authorType == User`, `author == "user"`, `operation == "lock_change"`; note 2 unchanged; (e) ManualEdit moving
   note 2 by the person: a second version with the new pitch; history grew by 2. Prints `lock_clear_edit_check: OK`.
   Added 2026-12-30 (research's sentences): (c2) MglCompile, Merge and Approval by the person that clear the lock: `ws.service.locked`;
   (f) `Actor::cli(false, driver)` for a script and an agent session: `ws.service.lock_override_required`; (g) `Actor::cli(true, driver)` on a
   draft branch each: stored with `lockOverrideAuthor(driver)`; (h) the person's undo of the lock: the lock is gone, the note unchanged.
2. tests/workspace_alternatives.cmake: register it between AC-2 and AC-4 as `backlog.cap_0223.ac03_lock_clear_then_edit_two_commits`.

## Constitution Check

- One workspace service; atomic validated commits; lock refusals. PASS (the test proves them). Qt-free: core test only. PASS. No stored field;
  offline; no provider, spend or metric rows. PASS. Post-design: PASS.

## Project Structure

```text
tests/core_standalone/lock_clear_edit_check.cpp
tests/workspace_alternatives.cmake
```

## Complexity Tracking

None. About 1 h; no split. If a step fails on current main, the product fix is in src/workspace/service.cpp and stays in this feature.
