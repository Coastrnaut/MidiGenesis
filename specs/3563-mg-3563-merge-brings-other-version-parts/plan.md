# Implementation Plan: A merge brings the other version's song-wide parts, or names each one it leaves out

**Branch**: `feat/mg-3562-3564-merge` | **Date**: 2026-12-18 | **Spec**: [spec.md](spec.md)
**Input**: Feature specification from `specs/3563-mg-3563-merge-brings-other-version-parts/spec.md`

## Summary

`mergeEnvelopes` gains a step after chords, sections and constraints: a three-way comparison of the tempo map, the metre map, the key (key, declared flag, key changes), each motif by id and each region lock by id. Tempo and key are taken when only the other version changed them, the scope is the whole song and the trial result passes the save's lock rules; motifs are taken when only the other version changed them; metre and region locks are never taken. Each part not taken is recorded in a new `StagedMerge::leftOut` list (part, reason), and after the track facts are set, every track that came from the other version and lost its engine record is added. The merge report gains `left_out`; `midigenesis_ws merge` prints it, the MCP and studio output schemas name it, and the studio's merge window adds it to its status line.

## Technical Context

**Language/Version**: C++20 (MSVC, CMake presets); the window part in Qt Widgets (src/gui only)
**Primary Dependencies**: none new
**Storage**: the merged envelope as today; nothing new stored
**Testing**: new check program `merge_song_parts_check` in `mg_core_tests`, planted versions only
**Target Platform**: Windows x64 of record; Linux and macOS build the same code
**Project Type**: library, command lines, studio window
**Performance Goals**: a few comparisons per merge; at most two trial lock checks
**Constraints**: Qt-free core (selective_merge, merge_action); merges with none of these changes behave exactly as before (FR-008)
**Scale/Scope**: src/workspace/selective_merge.cpp, include/midigenesis/workspace/selective_merge.h, src/workspace/merge_action.cpp, src/cli_ws/ws_cli.cpp, src/cli/studio/studio_branch.cpp (schema), src/mcp/tools/song_workspace_tools.cpp (schema), src/gui/merge_dialog.cpp

## Constitution Check

- I. Native toolchains: C++ and CMake. Pass.
- II. Deterministic, Qt-free core: the merge stays in mg_core; the list is sorted. Pass.
- III. Modular engines: engine records only read. Pass.
- IV. MIDI correctness: tempo and key taken whole, metre never; locked music is checked with the save's rule. Pass.
- V. Proportionate verification: one planted case per acceptance scenario. Pass.
- VI. Honest quality: every part not taken is named. Pass.
- VII. Provenance: synthetic fixtures only. Pass.
- Studio 2.0 human control: locks change only by the person's lock change; a merge never changes one. Pass.

Post-design re-check: unchanged, pass.

## Project Structure

### Documentation (this feature)

```text
specs/3563-mg-3563-merge-brings-other-version-parts/
├── spec.md, plan.md, research.md, data-model.md, quickstart.md
├── contracts/merge-song-parts.md
├── checklists/
└── tasks.md
```

### Source Code (repository root)

```text
include/midigenesis/workspace/selective_merge.h   # MergeLeftOut, StagedMerge::leftOut
src/workspace/selective_merge.cpp                 # the comparison, taking and naming
src/workspace/merge_action.cpp                    # report: left_out
src/cli_ws/ws_cli.cpp                             # plain text: one line per part left out
src/cli/studio/studio_branch.cpp                  # output schema
src/mcp/tools/song_workspace_tools.cpp            # output schema
src/gui/merge_dialog.cpp                          # status line
tests/core_standalone/merge_song_parts_check.cpp  # planted versions
tests/cli/CMakeLists.txt                          # registration
```

**Structure Decision**: everything happens in the one merge that every door uses, so the doors only show the list.

## Complexity Tracking

No violations.
