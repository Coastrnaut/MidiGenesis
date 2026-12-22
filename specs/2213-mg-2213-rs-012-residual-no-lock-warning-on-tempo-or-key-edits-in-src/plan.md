# Implementation Plan: MG-2213 Lock warning on tempo or key edits

**Branch**: `feat/r7-g026-workspace` | **Date**: 2026-12-21 | **Spec**: [spec.md](spec.md)

## Summary

A Qt-free listing `orch::tempoKeyLockWarning(before, after)` in the existing lock check (MG-3558) names every locked
section, region lock and locked track whose tempo, metre or key in force changes, using the same timing rule
(`timingAt` at the lock start and every change point inside). The studio document's single edit path
(`StudioDocument::apply`) asks an optional confirmation hook when the list is non-empty, before anything is committed;
the main window installs a warning message box (Change anyway / Cancel, Cancel the default, Escape cancels). Cancel
returns `doc.lock_warning.cancelled` and changes nothing. Without a hook (agents, CLI, older tests) nothing changes.

## Technical Context

**Language/Version**: C++20; Qt 6 Widgets for the studio part

**Primary Dependencies**: mg_core `orchestration/lock_check` (MG-3558), `core/region_locks` (MG-443); mg_gui `StudioDocument`, `MainWindow`

**Storage**: N/A (no stored field; the song is unchanged on cancel)

**Testing**: core `core.tempo_key_lock_warning` (tests/core_standalone/tempo_key_lock_warning_check.cpp, registered in
tests/regen_scope.cmake); studio `test_tempo_key_lock_warning` (tests/gui, offscreen) with the ledger alias
`backlog.cap_0572.ac01_warn_tempo_key_edit_over_locks` (tests/qt/CMakeLists.txt)

**Target Platform**: Windows x64; Linux/macOS CI

**Project Type**: desktop application

**Performance Goals**: one pass over tempo, metre and key change points per lock; negligible next to a commit

**Constraints**: mg_core Qt-free; no change to CLI/MCP/agent behaviour or goldens; existing harmony-lane text unchanged

**Scale/Scope**: about 120 lines of core code, 30 lines of studio code, two tests

## Constitution Check

| Principle | Status |
|---|---|
| II Qt-free core | Pass: the listing is in mg_core; Qt only in mg_gui |
| V Verification | Pass: core oracle on hand-made songs; studio test with a planted fault (hook bypassed) |
| Studio 2.0 human control | Pass: the musician decides; cancel is transactional (no partial commit); locks unchanged |
| Accessibility | Pass: message box text is plain, buttons have accessible names, keyboard default Cancel, Escape cancels, no Alt clash (only "Change &anyway") |

Post-design re-check: pass.

## Project Structure

```text
include/midigenesis/orchestration/lock_check.h   (LockWarningItem, LockWarning, tempoKeyLockWarning)
src/orchestration/lock_check.cpp                 (implementation, reuses timingAt/keyInForce)
src/gui/document.h, src/gui/document.cpp         (LockWarningConfirm hook, check in apply())
src/gui/mainwindow.cpp                           (installs the message box confirmation)
tests/core_standalone/tempo_key_lock_warning_check.cpp (new)
tests/regen_scope.cmake                          (core.tempo_key_lock_warning)
tests/gui/test_tempo_key_lock_warning.cpp        (new, globbed)
tests/qt/CMakeLists.txt                          (alias backlog.cap_0572.ac01_warn_tempo_key_edit_over_locks)
```

**Structure Decision**: existing modules; the check sits in the document's one edit path so every panel is covered (FR-007).

## UX catalogue

No new window, panel or persistent control: the confirmation is a transient standard message box raised by an existing
edit, like the recovery box in mainwindow.cpp. The IA catalogue lists panels and pages; no entry is added (checked with
`mg_repo_check ia-catalogue` and `ux-capability`).
