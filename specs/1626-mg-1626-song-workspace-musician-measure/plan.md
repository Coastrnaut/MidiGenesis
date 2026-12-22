# Implementation Plan: A region merge names what only partly overlaps the region

**Branch**: `feat/spec-ahead-4` | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

## Summary

In `stageMerge`, the note, chord and section loops skip items that start outside the region. For such an item that the
alternative changed and whose span overlaps the region, add a left-out entry with reason `partial_overlap`. Nothing else
in the staged merge changes; the existing JSON (`left_out`, merge_action.cpp:48-55) already carries it.

## Technical Context

**Language/Version**: C++20 | **Primary Dependencies**: mg_core (src/workspace) | **Storage**: none (staging writes
nothing) | **Testing**: one core standalone check | **Target Platform**: Windows x64 (CI Linux, macOS) | **Constraints**:
staged merges without partial overlaps unchanged | **Scale/Scope**: about 1.5 h

## Code read

- src/workspace/selective_merge.cpp:219 `inRegion(scope, t)`; :657-687 notes loop (`in` = start inside on any side;
  `if (!in && !leftRemovedTrack) continue;`); :693-701 chords loop (`if (!inRegion(scope, t)) continue;`); :703-712
  sections loop (start bar's tick); :725-868 left-out block (`leave(part, reason)`, sorted by part at :868).
- include/midigenesis/workspace/selective_merge.h:33-39 `MergeScope{begin, end}`, :72-75 `MergeLeftOut{part, reason}`;
  the reasons list in the MG-3563 comment (69-71) gains `partial_overlap`.
- src/workspace/merge_action.cpp:48-55 writes `left_out` [{part, reason}] for the CLI and MCP merge results.
- tests/workspace_alternatives.cmake:40-45 MG-3563 registration (`ws.merge_song_parts`), :53 merge conflicts check.

## Design

- Helper `bool overlapsRegion(const MergeScope&, Tick start, Tick length)`: `scope.begin && start < *scope.begin &&
  start + std::max<Tick>(length, 1) > *scope.begin`.
- Notes loop, at the `continue` for `!in`: if `trackInScope` for the incoming or current note's track, `i != c`, and any
  side's note overlaps the region -> `out.leftOut.push_back({"note:" + id, "partial_overlap"})`.
- Chords loop (when `scope.chords`): for `t` not in region, if `i != c` and any side's chord `overlapsRegion(t, duration)`
  -> `chord:<t>`. Sections loop (when `scope.sections`): start tick `barToTick(bar)`, length `barToTick(bar + bars) -
  barToTick(bar)` -> `section:<bar>`.
- Comment in selective_merge.h: reasons gain `partial_overlap`.
- No change to what is taken; FR-003 is today's behaviour and gets an assertion.
- Studio text for the new reason: if the merge view maps reasons to sentences, the studio window slot adds "starts
  before the chosen bars" (split; grep found no reason table in src/gui today, so the raw reason shows).

## Constitution Check

Qt-free; offline; no provider, spend or metric rows. PASS. Stored versions and committed merges unchanged (staging only
adds a list entry). PASS. Song kinds: workspace songs (region merges). PASS. Post-design: PASS.

## Project Structure

```text
src/workspace/selective_merge.cpp
include/midigenesis/workspace/selective_merge.h   (comment only)
tests/core_standalone/partial_overlap_check.cpp
tests/workspace_alternatives.cmake
```

## Complexity Tracking

About 1.5 h; no split.
