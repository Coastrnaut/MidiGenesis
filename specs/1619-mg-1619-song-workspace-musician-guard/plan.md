# Implementation Plan: The section filter finds tempo, key and sustained changes

**Branch**: `feat/spec-ahead-4` | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

## Summary

Widen the touched-section rule in `historyFacts` (src/workspace/history_search.cpp:205-264): a changed note counts for every section its
sounding span overlaps on either side; added, removed or changed tempo changes and key changes count for the section they lie in and for
the section whose first beat they govern; a changed opening key counts for every section before the first key change. A new core check
`take_filter_check` registers `backlog.cap_0225.ac01_take_filter_finds_sustained_changes`.

## Technical Context

**Language/Version**: C++20 | **Primary Dependencies**: mg_core (src/workspace, src/core) | **Storage**: none (derived read model; nothing
written) | **Testing**: `mg_test_program(mg_core_tests ...)` in tests/workspace_alternatives.cmake | **Target Platform**: Windows x64 (CI
Linux, macOS) | **Project Type**: library | **Performance Goals**: history index build stays linear in changes; the MG-387 timing check
still passes | **Constraints**: Qt-free; nothing stored | **Scale/Scope**: one source function, one new test

## Code read

- src/workspace/history_search.cpp:168-176 `sectionsAt(score, tick, out)`: sections whose bar range contains one tick.
- src/workspace/history_search.cpp:242-262: touched sections come only from changed note starts (`n.before->start`, `n.after->start`),
  chord starts and changed sections. Tempos and keys are ignored; a note sounding into a section from before is ignored.
- include/midigenesis/workspace/version_diff.h:83-96 `VersionDiff::song` lists changed song settings by name only ("key",
  "key_changes", "tempos", ...), with no positions, so the positions are read from the two scores.
- include/midigenesis/core/score.h:114-118 `KeyChange{bar, key}`; 125-133 `Composition::timeMap`, `key`, `keyChanges`.
- include/midigenesis/core/time.h:29-34 `TempoChange{tick, microsPerQuarter}`; 73 `TimeMap::tempos()`; 83 `barToTick`.
- include/midigenesis/workspace/history_search.h:114 `scanHistory` (the test oracle) uses the same `HistoryEntry::sections`, so index and
  oracle stay equal.
- tests/workspace_alternatives.cmake:64-72 registers `core.workspace_history_search_standalone` (MG-387).

## Design

1. `sectionsOverlapping(score, from, to, out)`: sections of `score` whose range `[barToTick(start), barToTick(start+bars))` overlaps
   `[from, to)`; `sectionsAt` becomes the case `to = from + 1`.
2. Notes: for each changed note, `before` adds `sectionsOverlapping(older, start, start + max(duration, 1))` and the same in `newer`;
   `after` likewise.
3. Tempos: when `d.song` contains "tempos", take the symmetric difference of `older.timeMap.tempos()` and `newer.timeMap.tempos()`
   (compared by tick and microsPerQuarter); for each differing change at tick t, add the sections of both scores that contain t, and the
   sections whose start lies in `[t, next tempo tick on that side)` (the change governs their first beat).
4. Keys: when `d.song` contains "key_changes", the same with `keyChanges` (bar based: tick = `barToTick(bar)`); when it contains "key",
   the range is `[0, barToTick(first key change bar))` (or the whole song when there is none), on each side.
5. Sort and unique as today. No struct, field or query change; `HistoryEntry` stays as it is.

## Constitution Check

One workspace service read model, nothing stored, so stored projects replay unchanged. PASS. Qt-free core. PASS. Offline; no provider,
spend or metric rows. PASS. No GUI change (the studio history view calls the same filter). PASS. Song kinds: workspace songs only (classic
.mgproj has no history). Post-design: PASS.

## Project Structure

```text
src/workspace/history_search.cpp
tests/core_standalone/take_filter_check.cpp
tests/workspace_alternatives.cmake
```

## Complexity Tracking

None. About 2 h; no split.
