# Implementation Plan: A song with a damaged newest draft still opens at its accepted version

**Branch**: `feat/checkpoint-keeps-drafts` | **Date**: 2026-12-31 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/4743-mg-4743-damaged-draft-opens-accepted/spec.md`

## Summary

The refusal itself ends with MG-4387: `storedDrafts` passes over a draft that can't be read, and the opening and the switch read through it. What is missing is that nobody is told. This feature finds the unreadable drafts, with the first record, the branch and the older draft that stands in; the window says it; the damage report calls a draft a draft. MG-4049's read-only opening stays as it is and is proven for drafts.

## Technical Context

**Language/Version**: C++20, Qt 6 Widgets for the window

**Primary Dependencies**: MG-4387 and MG-5220 on the same branch; MG-4049, MG-4114 on main; nothing new

**Storage**: the song's database, read only; nothing new is stored

**Testing**: CTest; window checks offscreen on a real song file whose stored bytes the test damages; one core check for the report's words

**Target Platform**: Windows x64; Linux x64 and macOS arm64 build the same code

**Project Type**: desktop application over a Qt-free core

**Performance Goals**: no additional read for a song without unreadable drafts

**Constraints**: the song file allows one reader at a time per connection (`ws.store.busy`): no function holds one while it calls another that opens its own. Every draft of a damaged song is read only in the check that runs off the window's thread

**Scale/Scope**: 1 new core file pair, 10 changed source files, 1 new window test file, 3 extended core checks

## Constitution Check

- I, II: the finding and the words are in the Qt-free core; no network, no tool. Pass.
- III: nothing is sent. Pass.
- IV: no note, lock or version is touched. Pass.
- V: each requirement has a check on the person's way on a real file and a planted fault. Pass.
- VI, VII: the sentence holds no draft text and no path. Pass.
- Studio 2.0: the damaged bytes stay, and nothing older passes for the newest. Pass.

After the design: no change, no violation.

## Design

1. **What the reader tells** (`plan_bridge.*`): `storedDrafts` also returns the unreadable drafts that lie under a start mark when no older text is found. Until now they were left out of the answer, so `draftsToExtend` would have written over a damaged draft there. `RestoredTexts` gets `unreadable` and `older`, taken from the read that it makes anyway.
2. **Unreadable drafts** (`unreadable_drafts.*`, new): `unreadableDrafts(service, branch, restored)` for the branch in front and `damagedDrafts(service)` for the whole song. Both give the first record, the branch's name, whether it is damaged, and the time of the older draft. `unreadableDraftsText` makes the sentence.
3. **Opening** (`document.cpp`): the check of MG-4049, which runs off the window's thread, asks `damagedDrafts` when it has found damage, and keeps the answer in `SongDamage`. Attaching a song joins it with those of the branch in front; a switch asks for its branch only.
4. **Window** (`mainwindow.cpp`): `showUnreadableDrafts()` beside `showRestoredTexts()`: one warning for the drafts that no warning has named since the opening, and a few words added to the status line.
5. **Report** (`damage_context.*`): the index also lists the records with drafts. A part that is in no version but is a draft gets the words of a draft. The index holds one reader and asks everything through it.

## Neighbours

| Line | What it must do when it meets this branch |
|---|---|
| MG-1638 (`feat/night-group-3`, `draft_reopen.cpp`) | it says `Unreadable` for the draft of the branch in front too. This branch's warning says the same with more; let `draftReopenReport` give no sentence for that state, or leave its sentence out of the window |
| `rescue_note.cpp` (same line) | not touched here |
| MG-4743 as built in `feat/mg-2454-text-age` | replaced by this folder and this code; its `damagedDrafts`, `openedDraftsText`, `newestCheckpoint` and `checkpointDrafts` don't come along |

## Project Structure

### Documentation (this feature)

```text
specs/4743-mg-4743-damaged-draft-opens-accepted/
├── spec.md  plan.md  research.md  data-model.md  quickstart.md  tasks.md
├── contracts/unreadable-drafts.md
└── checklists/requirements.md  checklists/kept-bytes.md
```

### Source Code (repository root)

```text
include/midigenesis/workspace/unreadable_drafts.h, src/workspace/unreadable_drafts.cpp (new)
include/midigenesis/workspace/plan_bridge.h, src/workspace/plan_bridge.cpp
include/midigenesis/workspace/damage_context.h, src/workspace/damage_context.cpp
src/gui/document.h/.cpp, src/gui/mainwindow.h/.cpp
tests/gui/test_damaged_draft_opens.cpp (new), tests/qt/CMakeLists.txt
tests/core_standalone/damage_context_check.cpp, tests/core_standalone/mg5220_stage_drafts_check.cpp
```

**Structure Decision**: a file of its own for the unreadable drafts, so that it doesn't meet MG-1638's `draft_reopen.*`.

## Complexity Tracking

None.
