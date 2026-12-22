# Implementation Plan: A draft that locks something can be merged (MG-4155)

**Branch**: `fix/draft-merge-faults` | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

## Summary

The fault comes from three steps:
1. `mergeEnvelopes` (src/workspace/selective_merge.cpp:556) decides each track header, note, chord and section by
   comparing whole values (`decide`, :584-602).
2. The lock flag is part of those values (`Track.locked`, `Note.locked`, `ChordEvent.locked` and `Section.locked`,
   in include/midigenesis/core/score.h:26, 59, 83 and 95). So a draft that only set a lock has `i != b` and `c == b`,
   and the incoming value, lock included, is applied to the merged song.
3. The commit then reaches `WorkspaceService::commit`. Its lock rule (src/workspace/service.cpp:605-613) sees another
   lock summary and refuses every kind other than `lock_change` with `ws.service.locked`, which the command line shows
   as exit 7. The preview never runs that rule, so it shows a clean merge.

The fix works on one place, the incoming side, before any decision is made.

1. A new step `keepLocksOfCommon(StagedMerge&)` runs after `out.incoming = withNumbers(...)` and `separateChannels`
   (:568-569). It compares each track, note, chord and section of `out.incoming` with the same item in `out.base`
   (tracks and notes by number, chords by start tick, sections by start bar).
   - When the lock flag differs, it puts back the common version's flag.
   - A new item takes `false`.
2. It names the item in `out.leftOut` as `lock:<kind>:<identity>`. The reason is `lock_not_merged`, or `both_changed`
   when the current version also changed the same flag to another value. Nothing is named when the current version
   already has the draft's flag.
3. Every later decision then sees no lock difference, so:
   - the other changes of the item merge as before;
   - an answer that takes the incoming value (merge_conflicts.cpp resolution) takes it with the common lock flag;
   - the proposed envelope's lock summary equals the current one wherever the current version did not change it,
     so the service's commit rule has nothing to refuse.
4. Locks of the current version still protect: `locksOf(current.score)` (:577) and `lockedInCurrent` are
   unchanged (AC-4).

No other file changes. merge_action.cpp, service.cpp, merge_dialog.cpp and the MCP tool are not touched. They render
`leftOut` generically: merge_action.cpp:49-55 and merge_dialog.cpp:138-140; the MCP output schema is
studio_branch.cpp:497.

## Technical Context

**Language**: C++20, mg_core (Qt-free).

**Code read**:
- selective_merge.cpp:540-880.
- selective_merge.h:33-149 (MergeValue holds the header with `locked`; MergeLeftOut).
- service.cpp:590-640.
- merge_action.h:1-73.
- merge_conflicts.h:1-40.
- score.h:19-99.
- merge_numbers.h:19.

**Tests** (registered in a new `tests/merge_faults_r7.cmake` included from the place `workspace_alternatives.cmake`
is included):
- `tests/core_standalone/mg4155_draft_lock_merge_check.cpp` (mg_core).
- `tests/core_standalone/mg4155_draft_lock_mcp_check.cpp` (mg_mcp, the MCP door).

## Constitution Check

- Qt-free core: the change is inside mg_core. PASS.
- Locks are changed only by the person's lock change; a merge never changes one. Stricter than today's preview, and
  the same as the commit rule. PASS.
- Replay: merges without lock differences take the same path; the new step changes nothing in them. PASS.
- No provider, no metric rows, no GUI code. PASS.

## Project Structure

```text
src/workspace/selective_merge.cpp                          keepLocksOfCommon + call
include/midigenesis/workspace/selective_merge.h            comment: lock:<kind>:<identity>, lock_not_merged
tests/core_standalone/mg4155_draft_lock_merge_check.cpp     AC-1, AC-2, AC-4, studio door (DocumentBridge), command door (runMergeAction)
tests/core_standalone/mg4155_draft_lock_mcp_check.cpp       AC-3 MCP door
tests/merge_faults_r7.cmake                                 registrations (shared with MG-4156, MG-4120, MG-4109)
```

## Doors (AC-3)

| Door | What it calls | Test |
|---|---|---|
| Command line `midigenesis_ws merge` and `studio branch merge` | `runMergeAction` (merge_action.h:69; the one action for both) | merge_check case 3 |
| Studio window | `stageMerge` + `commitMerge` on the person's `DocumentBridge` (merge_dialog.cpp) | merge_check case 3 |
| MCP `song.merge` | MCP server tool, then runMergeAction | mcp_check |
| Promotion of a draft | `runMergeAction` with `promote` (stagePromotion, then mergeEnvelopes) | merge_check case 3 |
