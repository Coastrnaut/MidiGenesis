# Implementation Plan: Drafts survive when the program stops after a pause

**Branch**: `feat/mg-4387-typed-text-kept` | **Date**: 2026-12-23, updated 2026-12-25 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/4387-mg-4387-drafts-survive-a-stop-after-pause/spec.md`

## Summary

One new way to write an automatic record: it takes over the typed text of the newest record of the branch that has one, in the same transaction. The five places that write records of a run use it. One reader finds the same text for the open and for everything else that asks for it. Before Pause and "Save and close" the window stores what is in no record yet.

## Technical Context

**Language/Version**: C++20, Qt 6 Widgets for the window part

**Primary Dependencies**: none new

**Storage**: the song's database; no new table, field or content; the new record names the text that is stored already

**Testing**: CTest; core checks with the store in memory and in a file; GUI checks offscreen on the window, as in `tests/gui/test_save_and_close_closes.cpp`

**Target Platform**: Windows x64; Linux x64 and macOS arm64 build the same code

**Project Type**: desktop application over a Qt-free core

**Performance Goals**: none; one more read of one row per record of a run; the open reads 64 rows at a time, in most songs once

**Constraints**: a caller of the present function gets what it gets today; no provider

**Scale/Scope**: 17 source files, 1 new test file and 8 new cases in an existing one, 4 tests with a changed expectation, 2 pages

## Constitution Check

- I, II: core stays Qt-free, no network, no new tool. Pass.
- III: nothing is sent. Pass.
- IV: records aren't versions; no note is touched. Pass.
- V: each requirement has a check on the person's way and a planted fault. Pass.
- VI, VII: the text stays in the song, where it is today. Pass.
- Studio 2.0: every state is durable before the program says "paused". Pass.

After the design: no change, no violation.

## Design

1. **The record that keeps the text** (`include/midigenesis/workspace/service.h:350`, `src/workspace/service.cpp:1087-1117`): `checkpointKeepingDraft(branch, reason, caller, session)`. Inside the write transaction it reads the newest record of the branch that has a text (`draftCheckpoints(branch, 1)`) and takes over its `draftHash`; the text itself isn't read, so damaged text can't stop it.
   Both functions share one local body. `checkpoint` stays as it is, also for commands from outside (`src/workspace/commands.cpp:181`).
2. **Pause** (`src/orchestration/pause_resume.cpp:149`): uses it. This place also serves the pause that comes into force later (`:222`).
3. **"Save and close"** (`src/orchestration/session_controls.cpp:277-306`): uses it for its own record. The reading before the pause (`:277-279`) and the comparison of versions (`:299-305`) go away.
4. **Autonomous sessions** (`src/orchestration/autonomy/autonomous_mode.cpp:263`, `src/orchestration/autonomy/autonomy_loop.cpp:729`): use it.
   **Resume** (`src/orchestration/pause_resume.cpp`, at the end of `resume`; new on main since MG-2454): uses it, too. Before, it read the text when the run already went on, and gave an error when the text was damaged.
5. **The window stores first**: `StudioDocument::keepDraftsNow()` in `src/gui/document.*`: when a text is in no record yet, write the window's record now, as a change of the branch does today (`document.cpp:1467-1471`). `SessionControlsBar` (`src/gui/session_controls_bar.*`) gets a function that it calls first in `pause()` and `saveAndClose()`; it
   gives a reason or nothing. `src/gui/studio_shell.cpp:1447` sets it. With a reason, Run controls add the sentence of the contract to their own message. The text stays marked as not stored, so the timer tries again.
6. **Page**: one sentence in `docs/guides/ai-composer.md`, at the session controls; the paragraph on an open after a crash in `docs/architecture/README.md`.
7. **The reader** (FR-012, FR-008): both stores give the records of a branch that have a text, newest first (`StoreReader::draftCheckpoints` in `store.h`, `store.cpp`, `sqlite_store.cpp`). `storedDrafts` in `plan_bridge.*` takes the newest one that can be read and lists the
   others. `latestDrafts` gives its text, so its callers need no change. The recovery check (`startup_recovery.cpp`) and the list of open work at a change of the branch (`branch_switch.cpp`) use it. No change of the song's database.
8. **Amendments**: `specs/370-mg-370-pause-and-resume/amendments/` and, when MG-4405 is recorded by then, `specs/4405-mg-4405-save-and-close-closes/amendments/`: what the record holds now. The texts of both specs stay.

## Neighbours in the same files

| File | Neighbour | What to watch |
|---|---|---|
| `session_controls.cpp` | MG-4405 (built) | its test `session_controls_check` must pass unchanged |
| `document.cpp` | MG-4259, MG-4350, MG-4370 | one new function; the reason `stage` stays, so that MG-4350 can tell the records apart |
| `studio_shell.cpp` | MG-4441, MG-4942 (Brief tab) | other lines |
| `plan_bridge.*`, `document.cpp` | MG-4555 | builds on `storedDrafts` and says where the text comes from |
| `plan_bridge.*`, `pause_resume.cpp`, `sqlite_store.cpp` | MG-4743 | not on this branch (2026-12-31); `draftsToExtend` came over from it, `readDrafts` stays there |
| `session_controls_bar.cpp` | MG-4749 (on main) | its two ways for a composer run store the typed text, too |
| `document.cpp` | MG-4735, MG-4749, MG-4783, MG-4406 | none of them changes the reader; checked with `git merge-tree` |

## Project Structure

### Documentation (this feature)

```text
specs/4387-mg-4387-drafts-survive-a-stop-after-pause/
├── spec.md  plan.md  research.md  data-model.md  quickstart.md  tasks.md
├── contracts/record-of-the-run.md
└── checklists/requirements.md  checklists/typed-text.md
```

### Source Code (repository root)

```text
include/midigenesis/workspace/service.h, src/workspace/service.cpp
include/midigenesis/workspace/store.h, src/workspace/store.cpp, src/workspace_qt/sqlite_store.cpp
include/midigenesis/workspace/plan_bridge.h, src/workspace/plan_bridge.cpp
include/midigenesis/workspace/startup_recovery.h, src/workspace/startup_recovery.cpp, src/workspace/branch_switch.cpp
src/orchestration/pause_resume.cpp, src/orchestration/session_controls.cpp
src/orchestration/autonomy/autonomous_mode.cpp, src/orchestration/autonomy/autonomy_loop.cpp
src/gui/document.h/.cpp, src/gui/session_controls_bar.h/.cpp, src/gui/studio_shell.cpp
tests/core_standalone/mg4387_typed_text_check.cpp (new), tests/gui/test_save_and_close_closes.cpp (same window, same helpers); docs/guides/ai-composer.md
```

**Structure Decision**: the rule is one function of the workspace, not four copies in the callers.

## Complexity Tracking

None.
