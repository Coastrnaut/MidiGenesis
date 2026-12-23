# Implementation Plan: Accepting or merging keeps the title (MG-4120)

**Branch**: `fix/draft-merge-faults` | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

## Summary

Every way of accepting a version ends in `mergeEnvelopes` (src/workspace/selective_merge.cpp): promote through
`stagePromotion` (candidate_promotion.cpp:57-69), merge through `stageMerge`, the studio window through the bridge, MCP
`song.merge`/`song.promote` and the command line through `runMergeAction`. Its song-wide block (MG-3563) uses `takeWhole`
for tempo and key: nothing when the other version did not change the part, `both_changed` when both did, `outside_scope`
for a part-merge, `locked` when taking it would change locked music, else taken and listed in `applied`. The title is not in
that block, so it is never taken nor named (re-check MG-1399 G1).

1. Title: one more `takeWhole("title", change(i.title == b.title, i.title == c.title, c.title == b.title), take title)` beside
   tempo and key. Taking a title changes no note, so the lock trial always passes.
2. Metre for an empty song: when the current song (before the merge) has no note in any track, the metre goes through
   `takeWhole("metre", ...)` with a take that keeps the result's tempo list and sets the other version's metre list;
   otherwise the MG-3563 line (`metre_not_merged` / `both_changed`) stays as it is.
3. No change in the doors: they all print `taken` and `left_out` from the staged merge already.

MG-4159 (another agent, branch fix/mg-4158-4159-lost-edits) edits the same block (it moves `wholeSong` up and adds a
settings loop after the region locks). The title and metre lines stay next to the tempo/key lines so the two changes meet
in neighbouring lines only; the lead merges them.

## Technical Context

**Language/Version**: C++20 (MSVC, CMake presets)
**Primary Dependencies**: mg_core (Qt-free); `midigenesis_ws` for the command-line flow
**Storage**: workspace store (MemoryWorkspaceStore in the core test; a project folder in the CLI test)
**Testing**: CTest: a Qt-free core check and a CMake script on the real `midigenesis_ws`
**Target Platform**: Windows x64 (record), Linux/macOS development
**Constraints**: mg_core never links Qt; no MGL change; merge_action.cpp untouched; the export rule (smf.cpp:581) unchanged
**Scale/Scope**: about 15 lines in one source file, two tests

## Constitution Check

- Qt-free core: the change is in src/workspace. PASS.
- Offline: `compose` is offline (provider_calls 0); no provider. PASS.
- Locks and transactions: the title and metre go through the same trial against locked music as tempo and key. PASS.
- Fixture hashes: none change; a stored song is only different after a new merge. PASS.

## Project Structure

```text
specs/4120-mg-4120-accepted-version-keeps-title/  plan.md research.md data-model.md quickstart.md contracts/title-and-metre.md tasks.md
src/workspace/selective_merge.cpp                 # title and empty-song metre in the song-wide block
include/midigenesis/workspace/selective_merge.h   # header comment of the left-out parts
tests/core_standalone/mg4120_title_merge_check.cpp  # rule cases, planted fault, every door through runMergeAction/bridge
tests/cli/ws_mg4120_title_chain.cmake             # create, compose (stated title / jig), export draft, promote, export main
tests/merge_faults_r7.cmake                       # registration
```

## Doors

| Door | Path | Test |
|------|------|------|
| `midigenesis_ws promote` / `merge` | runMergeAction -> stagePromotion / stageMerge -> mergeEnvelopes | ws_mg4120_title_chain.cmake (promote), core check (merge) |
| studio window | DocumentBridge stageMerge + commitMerge | core check |
| MCP `song.merge` / `song.promote` | runMergeAction | same code path as the command line (covered by the core check of runMergeAction) |
| `studio proposals accept`, selective acceptance, collaborative mode, stale reapply | stagePromotion (studio_proposals.cpp:194, selective_acceptance.cpp:151), stageMerge (collaborative_mode.cpp:224), mergeEnvelopes (stale_reapply.cpp:52) | the same rule in mergeEnvelopes; no change in these files |

## Complexity Tracking

None.
