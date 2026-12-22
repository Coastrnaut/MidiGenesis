# Implementation Plan: A merge brings every change it can, and names every change it leaves out

**Branch**: `fix/mg-4158-4159-lost-edits` | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/4159-mg-4159-whole-merge-names-what-it-drops/spec.md`

## Summary

The merge staging (`ws::stageMerge`, src/workspace/selective_merge.cpp, step 3) looks at chords and sections only when the
scope sets them, which only a bar range does (src/workspace/merge_action.cpp:138-150, src/gui/merge_dialog.cpp:92-104);
the song's settings (metadata) are never compared. The fix is in the staging, so the command line, the window, the MCP
tools and the promotion all get it: a whole-song scope takes chords and sections; every chord, section and constraint the
incoming version changed that the scope does not take is named `outside_scope`; settings are compared as song-wide parts
like tempo and key (MG-3563). `ws::runMergeAction` refuses a merge that takes nothing (`ws.merge.nothing_taken`).

## Technical Context

**Language/Version**: C++20 (MSVC, CMake presets)

**Primary Dependencies**: mg_core workspace (selective merge, merge action); the studio CLI; the Qt merge window

**Storage**: the song workspace store (unchanged; one merge version when something is taken)

**Testing**: CLI script test `backlog.mg4159.ac01..ac04` through `midigenesis_ws`; window test `backlog.mg4159.ac02_window`
(mg_studio_tests, offscreen); the existing merge tests (`gui.merge.*`, `cli.*merge*`, workspace selective-merge checks)

**Target Platform**: Windows x64 (record); Linux and macOS build the same code

**Project Type**: desktop app plus CLI; the change is in the Qt-free core

**Performance Goals**: unchanged (one more pass over the metadata keys)

**Constraints**: mg_core Qt-free; nothing written on a refusal; locked music unchanged

**Scale/Scope**: 2 core files, 1 CLI exit mapping, 1 window label, 2 test files, generated references if the codes change

## Constitution Check

| Principle | Check |
|---|---|
| II Local-first, deterministic core | staging stays deterministic; left_out sorted as today |
| IV Verified correctness | locks and "heard as before" checks apply to every taken setting, chord and section |
| V Proportionate verification | one test per AC with its planted fault; the user's way: command line and window |
| VI Honest quality | nothing silently dropped: every change is taken, a conflict, or named |
| Studio 2.0 human control | a change on both sides is the person's question (chords, sections) or named (settings) |

Gate: pass. Post-design: pass.

## Project Structure

```text
src/workspace/selective_merge.cpp     # whole-song scope takes chords and sections; outside_scope names; settings
src/workspace/merge_action.cpp        # ws.merge.nothing_taken; report field nothing_taken
src/cli/studio/studio_core.cpp        # exit mapping of ws.merge.nothing_taken (refused, 7)
include/midigenesis/workspace/selective_merge.h  # MergeScope comment
src/gui/merge_dialog.cpp              # whole-song label names chords, sections and settings
tests/cli/studio/branch/merge_drops.cmake        # new: backlog.mg4159.ac01..ac04
tests/cli/CMakeLists.txt              # registration
tests/gui/test_studio_merge.cpp, tests/qt/CMakeLists.txt  # window case
docs/cli/README.md                    # one sentence
```

## Design

1. **Whole song**: `wholeSong = scope.tracks.empty() && !scope.begin && !scope.end`; chords are considered when
   `scope.chords || wholeSong`, sections likewise. `decide()` makes them taken, a conflict (both changed) or kept (locked).
2. **Outside the scope**: for every chord start, section bar and constraint id where incoming differs from base and the
   item was not considered, `leftOut += {kind:identity, "outside_scope"}`.
3. **Settings**: keys of the three versions' metadata, minus `engines.bars.*`, `preview.sound.*`, `locks.regions`,
   `merge.numbers`, `mgl.plan`, `workspace.projectId`. Per key the MG-3563 rule `change(i==b, i==c, c==b)`; how 1 and
   whole song: taken through `takeWhole` (lock and "heard as before" trial) as `setting:<key>`; else named
   (`outside_scope`, `both_changed`, `locked`).
4. **Nothing taken**: in `runMergeAction`, not a promotion, after staging and answers: `applied` empty and no conflict
   → report `nothing_taken: true` and, when applying, error `ws.merge.nothing_taken` ("the merge takes nothing from
   <from>; left out: ...; nothing was written") with the report beside it. Otherwise `nothing_taken: false`.
5. **Window**: the whole-song item's label says "(notes, tracks, chords, sections and settings)"; its status already
   lists taken counts and left-out parts.

## Complexity Tracking

None.
