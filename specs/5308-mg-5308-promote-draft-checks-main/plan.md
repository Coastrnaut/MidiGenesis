# Implementation Plan: Promote draft never takes a main that changed after the person saw it

**Branch**: `feat/mg-5308-promote-checks-main` | **Date**: 2026-12-29 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `/specs/5308-mg-5308-promote-draft-checks-main/spec.md`

## Summary

The document already knows which version of main it shows; it also remembers the last one it showed when it leaves main. Promote draft compares that version with main as it is stored
now. Is the content another one, it names the difference and asks. The store still refuses when main moves after that, and the window then asks again.

## Technical Context

**Language/Version**: C++20

**Primary Dependencies**: Qt 6 Widgets in the studio; no new one

**Storage**: none new; the last seen version lives as long as the song is open in the window

**Testing**: QtTest offscreen in the real window; another writer is a second bridge on the same song

**Target Platform**: Windows x64 (record), Linux x64, macOS arm64

**Project Type**: desktop application

**Performance Goals**: one read of the seen version and one comparison, only when main has moved

**Constraints**: `mg_core` stays free of Qt; the merge, its refusals and its record aren't changed

**Scale/Scope**: about 60 lines in the studio, about 50 in the core; not Edit > Merge from branch and Edit > Promote candidate (MG-5350)

## Constitution Check

*GATE: passed before research and after the design.*

| Principle | How it is met |
|---|---|
| I Toolchains | C++ and CMake only |
| II Local-first, Qt-free core | the naming of the difference is in `mg_core`, without Qt; no connection |
| V Honest verification | each requirement has a window test; nothing is called red or green without a log |
| Studio 2.0 | the person promotes; the commit stays atomic and refuses a stale version |

## Project Structure

### Documentation (this feature)

```text
specs/5308-mg-5308-promote-draft-checks-main/
├── spec.md, plan.md, research.md, data-model.md, quickstart.md, tasks.md
├── contracts/changed-main.md
└── checklists/
```

### Source Code (repository root)

```text
include/midigenesis/workspace/selective_merge.h, src/workspace/selective_merge.cpp   changedPlaces: the difference of two versions for a person
src/gui/document.h, src/gui/document.cpp                                             mainSeen: the main that the window last showed
src/gui/session_controls_bar.h, src/gui/session_controls_bar.cpp                     the question and the status after a No
src/gui/studio_shell.cpp                                                             the order: compare, ask, merge, ask again
tests/gui/test_mg5308_changed_main.cpp, tests/qt/CMakeLists.txt                      tests
docs/guides/ai-composer.md                                                           two sentences at Autonomous mode
specs/4704-mg-4704-promote-draft-through-merge/contracts/promote-and-record.md       its line on a changed main says what the core does and names this feature
```

**Structure Decision**: the comparison sits in the shell's promoter, where main is read at the click. `promoteDraft` keeps its own check against the version it is given.

## The change, step by step

1. `changedPlaces(seen, now)`: a list of texts from the comparison of the two versions, in the words that Merge from branch uses. Two versions that differ only in what no text names
   give "other details of the song".
2. `StudioDocument::mainSeen()`: main as shown now, or as remembered at the opening or at the switch to another branch. `sawMain()` after a promotion.
3. The promoter: store the pending edit; read main; another version than the seen one with other content: ask. No: follow the stored song and end. Yes: that version is the seen one.
   Then merge as today.
4. The store refuses because main moved: step 3 again with the newer main. When main hasn't moved since the last round, the refusal is said as today, so this always ends.

## Complexity Tracking

No violation to justify.
