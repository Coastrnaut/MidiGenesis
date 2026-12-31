# Implementation Plan: Save points by stage keep the drafts

**Branch**: `feat/checkpoint-keeps-drafts` | **Date**: 2026-12-31 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/5220-mg-5220-stage-save-points-keep-drafts/spec.md`

## Summary

The one way to write (`checkpointKeepingDraft`) and the one reader (`storedDrafts`) come from MG-4387; the three writers already call the first. This feature proves them on the song file for the cases of MG-5220, and adds two things to the reader: a record without typed text hides nothing, and an answer to "what does the window have to say about the text that it restores?".

## Technical Context

**Language/Version**: C++20, Qt 6 Widgets for the words

**Primary Dependencies**: MG-4387 on the same branch; nothing new

**Storage**: the song's database, read only; no new table, field or content

**Testing**: CTest; core checks with the store in memory; window checks offscreen on a real song file, stopped without a close

**Target Platform**: Windows x64; Linux x64 and macOS arm64 build the same code

**Project Type**: desktop application over a Qt-free core

**Performance Goals**: a song that never had a typed text opens as fast as today: records with the same content are read once

**Constraints**: at most 512 different texts and 4096 versions looked at; one reader open at a time (the song file allows no second one on a connection)

**Scale/Scope**: 7 source files, 1 new core test file, cases in 2 window test files, 2 changed expectations

## Constitution Check

- I, II: the rule is in the Qt-free core; no network, no tool. Pass.
- III: nothing is sent. Pass.
- IV: no note and no version is touched. Pass.
- V: each requirement has a check on the person's way and a planted fault. Pass.
- VI, VII: the text stays in the song; the words say what is known and when it was saved. Pass.
- Studio 2.0: nothing older is written back over something newer; what comes back is named. Pass.

After the design: no change, no violation.

## Design

1. **Reader** (`plan_bridge.*`, `storedDrafts`): a bundle without typed text (`typedText()` is false: no key, or only `session.view`) is remembered and passed over. The next older bundle with typed text is the answer, and `underStartMark` is set. Without one, the remembered bundle is the answer, as today. A record with the same content as the last one isn't read again.
2. **First record of each text** (`plan_bridge.*`, `firstRecords`): taken over from the unfinished MG-2454 line (`feat/mg-2454-text-age`), with one rule more: a start mark in between doesn't break the row. At the join this version stays. Only this function; the age words stay there.
3. **What to say** (`plan_bridge.*`, `restoredTexts(service, branch)`): `planApplied`, and the texts that were under a start mark with the time of the youngest one. The contract has the rules.
4. **Applied?** The plan of a version is stored under the hash of its content. The text is parsed, printed and parsed again, as the compile step does it, and its hash is compared with those of the versions, from the head back to the version of the text's first record. No version's content is read, so a damaged one doesn't matter.
5. **Window** (`document.*`): asks once when a song is attached and once at a change of the branch, before the start mark is written. `mainwindow.cpp` tells the editor which text was applied (`MglEditorPanel::setAppliedText`) and shows the words for an older text in the status line and as a notice, as MG-4049 does.
6. **Writers**: no change. `autonomy_loop.cpp`, `autonomous_mode.cpp` and `session_controls.cpp` call the helper since MG-4387.

## Neighbours

| Line | What it must do when it meets this branch |
|---|---|
| MG-1638 (`feat/night-group-3`, `draft_reopen.cpp`) | read `storedDrafts` instead of the newest record; ask `restoredTexts().planApplied` instead of comparing with the shown version only |
| MG-4743 and MG-2454 (`feat/mg-2454-text-age`) | their `plan_bridge.*` holds an older `storedDrafts`; keep the one of this branch. Their `draftReopenReport` holds a reader open while it reads the drafts; the song file refuses the second one (`ws.store.busy`), and its test `mg_4743.ac01` is red for that reason |

## Project Structure

### Documentation (this feature)

```text
specs/5220-mg-5220-stage-save-points-keep-drafts/
├── spec.md  plan.md  research.md  data-model.md  quickstart.md  tasks.md
├── contracts/restored-texts.md
└── checklists/requirements.md  checklists/lost-work.md
```

### Source Code (repository root)

```text
include/midigenesis/workspace/plan_bridge.h, src/workspace/plan_bridge.cpp
src/gui/document.h/.cpp, src/gui/mainwindow.h/.cpp, src/gui/mgl_editor.h/.cpp
tests/core_standalone/mg5220_stage_drafts_check.cpp (new), tests/composer_controls.cmake
tests/gui/test_save_and_close_closes.cpp, tests/gui/test_branch_switch_song_text.cpp, tests/qt/CMakeLists.txt
```

**Structure Decision**: the rules are in the core; the window only shows the answer.

## Complexity Tracking

None.
