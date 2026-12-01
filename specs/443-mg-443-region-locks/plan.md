# Implementation Plan: MG-443 Region locks

**Branch**: `443-mg-443-region-locks` (worktree branch `worktree-agent-a3139ac6dc0c37cfe`) | **Date**: 2026-11-30 | **Spec**: [spec.md](spec.md)

## Summary

A Qt-free region lock model in core (`include/midigenesis/core/region_locks.h`, `src/core/region_locks.cpp`): parse /
serialize the `locks.regions` metadata value (written only when non-empty), validation, id allocation, protected
material per lock and a digest per lock. The single lock check is extended rather than duplicated:
`orch::lockSummaryOf` adds `regions` ("<id>#<digest>", JSON key written only when non-empty, so existing lock hashes
are unchanged) and `orch::lockViolations` compares each before-lock's protected material ("region:<id>", exempt when
the person removed or changed that lock; "region:malformed" while stored data is unreadable). The workspace's lock-key
sets (`service.cpp`, `document_bridge.cpp`) include region keys, so any region change is a person-only lock_change.
Every agent/workbench/session/assistant/arrangement path already calls these two functions. Person-facing operations
live in `include/midigenesis/arrange/region_locks.h` (from section / track range / chord range / note range / bar range,
add, remove, describe a violation with reasons) and the undocked Qt `RegionLockPanel` commits through
`StudioDocument::apply` (one undo step; one lock_change version when attached).

## Technical Context

**Language/Version**: C++20, MSVC /W4 /WX; Qt 6 Widgets for the panel.

**Primary Dependencies**: `orch::lockSummaryOf/lockSummaryToJson/lockViolations` (MG-1xx/MG-320), workspace service
lock rule (MG-322), MG-327 document bridge gesture kind, `tl` / TimeMap bar-to-tick, MG-442 adaptation (uses the same
check).

**Storage**: Composition metadata key `locks.regions` (canonical compact JSON array, sorted by id). No schema change;
absent key = no region locks (byte-identical songs and hashes).

**Testing**: `core.region_locks` (Qt-free): model round-trip and validation; exact-bound matrix for notes (inside,
ending at start, starting at end, sounding across, one tick in/out), controls, chords, track scoping; kinds; overlapping
locks; exemption on removal; malformed data fail-closed; lock summary hash unchanged without regions; workspace:
agent commit touching protected material refused (ws.service.locked) and outside accepted, agent change to the lock
list refused (not_permitted), person add/remove committed as lock_change, workbench `saveCandidate` refused, store
reopen (new service on the same store) keeps locks, restore of an earlier version restores locks; .mgproj round-trip.
`test_region_lock_panel` (Qt): add from each scope with reason, empty reason refused, one undo step, remove, list text
shows range/tracks/kinds/reason, refusal explanation, names and keyboard.

**Target Platform**: Windows x64. **Project Type**: core extension + Qt widget.

**Performance Goals**: check cost O(locks x material); <= 256 locks.

**Constraints**: hashes of every existing fixture unchanged (no regions key); Qt-free; no network.

## Constitution Check

| Principle | Status |
|---|---|
| II Qt-free core | Pass. |
| IV Exactness | Pass: integer tick bounds, half-open ranges. |
| V Test-first | Pass: red-phase log. |
| VII Provenance | Pass: S621 registered. |
| Studio 2.0 (locks precede every mutation; person-only lock changes) | Pass: extends the single shared check. |

Post-design re-check: pass.

## Project Structure

```text
include/midigenesis/core/region_locks.h, src/core/region_locks.cpp
include/midigenesis/orchestration/state.h (LockSummary::regions), src/orchestration/state.cpp
src/workspace/service.cpp, src/workspace/document_bridge.cpp (lock keys)
include/midigenesis/arrange/region_locks.h, src/arrange/region_locks.cpp (person operations, descriptions)
src/gui/region_lock_panel.{h,cpp}
tests/core_standalone/region_locks_check.cpp, tests/arrangement.cmake, tests/gui/test_region_lock_panel.cpp
docs/round3/research/mg-443-region-locks.md, docs/round3/ux/capability-map.md
```

## Thread and transaction boundaries

Pure functions; commits through the existing service transaction. No new persistence path.

## Complexity Tracking

Touching the shared orchestration lock check is deliberate (one authority for locks); it is additive and keyed so
existing summaries and hashes are unchanged.
