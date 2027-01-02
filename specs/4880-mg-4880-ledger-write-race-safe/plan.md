# Implementation Plan: MG-4880 a ledger write by another writer is never lost

**Branch**: `feat/mg-4780-4798-group` | **Date**: 2026-12-25 | **Spec**: [spec.md](spec.md)

## Summary

A new platform function `platform::checkedPlace` (src/platform/platform.cpp, used only by the ledger save through
`writeLedgerFile` in tools/ledger/ledger.cpp; `checkedReplace` and the plan writes stay as they are) does: move the target
aside under a name of its own, run the check on the moved file (Windows: held open without write sharing), put the new
file under the target's name without replacing anything, then delete the set-aside file. On a failed check or when a
file took the name meanwhile, the set-aside file is put back without replacing anything (or named), and the save is
refused.

## Technical Context

**Language/Version**: C++20 | **Primary Dependencies**: Win32 MoveFileExW (no REPLACE_EXISTING), POSIX `link`+`unlink`
or `renameat2(RENAME_NOREPLACE)` | **Storage**: the ledger file and its siblings
**Testing**: CTest `governance.r8_ledger_stale` (tests/ledger_cpp/planning/stale.cmake) on a test copy
**Target Platform**: Windows, Linux, macOS | **Project Type**: tool + platform seam
**Constraints**: byte-identical saves without a racing writer; only test copies used by tests | **Scale/Scope**: two functions

## Constitution Check

| Principle | Result |
|---|---|
| I Native toolchains | Pass: C++/CMake only, MSVC/Ninja presets, no new language |
| II Local-first, offline, deterministic core | Pass: no network, no provider; platform seam stays Qt-free |
| III Modular engines | Pass: no new engine or integration |
| IV Verified MIDI correctness | Pass: no MIDI writer change; MGL 1 and CHART 1-3 songs untouched |
| V Proportionate, honest verification | Pass: a test and a plant per acceptance point; tasks ticked only from logs |
| VI Honest quality | Pass: no quality claim |
| VII Provenance, privacy, licence | Pass: synthetic data in temporary folders only |

## Design

1. `checkedPlace(tmp, target, check)` (`check` receives the set-aside path, empty when there was no target):
   a. flush tmp (as today);
   b. aside = `target + ".<pid>-<n>.old"`; if target exists, rename target -> aside (fails when aside exists: refuse);
      on Windows open aside with share mode read only (no write, no delete) and keep the handle;
   c. `check(aside or target-missing)` - the ledger's `refuseStale` now reads the path it is given;
   d. place tmp at target with a no-replace move; when the target exists now (another writer), the result is
      `io.changed` naming target and aside;
   e. close the handle, delete aside.
   On any refusal after b: try a no-replace move aside -> target; when it fails the message names aside.
2. ledger.cpp: `refuseStale(file, ledger)` reads the file it is given; `writeLedgerFile` passes the moved file and
   maps `io.changed` to a `stale ledger: the ledger changed during the save` refusal that names the files.
3. A leftover `<ledger>.*.old` beside the ledger at the start of `saveLedger` (after the lock) -> refuse naming it (FR-005).
4. Test switch `MG_LEDGER_TEST_FAULT=after-check-race` (test copies only): after the check, copy `MG_LEDGER_TEST_RACE_FROM`
   to the ledger's name (the late writer).

## Limits

- Linux/macOS: a writer that keeps the old ledger open and writes in place after step b writes into the set-aside file;
  its bytes are not lost if the check runs after (they fail the hash) but a write after the check can be lost there.
  This limit is named here and in the spec's Assumptions.
- The name is empty between the move aside and the placement: a lock-free reader can find no ledger for that moment,
  and a crash there leaves the old ledger only under its set-aside name (the next save refuses and names it).
- Implementation note (2026-12-25): the new steps are a new platform function `checkedPlace` used only by the ledger
  save (`writeLedgerFile`); `checkedReplace` and the plan writes are unchanged, because a crash during the plan's check
  must leave the plan whole (governance.ledger_crash_safety).

## Plants

- P4880-1 `replace-after-check.patch`: restore today's check-then-replace -> the after-check-race case red (the other
  writer's bytes are gone).
- P4880-2 `no-leftover-check.patch`: drop the leftover refusal -> the leftover case red.

## Project Structure

src/platform/platform.cpp (checkedPlace), src/platform/platform_windows.cpp and src/platform/platform_posix.cpp
(detail::holdWithoutWriters), include/midigenesis/core/checked_replace.h, tools/ledger/ledger.h,
tools/ledger/ledger.cpp, tests/ledger_cpp/planning/stale.cmake.

## Complexity Tracking

None.
