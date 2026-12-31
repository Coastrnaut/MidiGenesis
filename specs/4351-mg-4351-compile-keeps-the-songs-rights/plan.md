# Implementation Plan: Applying a plan keeps the song's rights and AI mark (MG-4351)

**Branch**: `spec/wave-a` | **Date**: 2026-12-23 | **Spec**: [spec.md](spec.md)

## Summary

One small function copies the three entries from the old song to the new one. It is called where a plan becomes a version of a song, and where a plan is compiled over an
open song that has no workspace folder.

## Technical Context

**Language/Version**: C++20 (MSVC, GCC, Clang)
**Primary Dependencies**: none new
**Storage**: the three existing entries in the song's details; no format change
**Testing**: `mg_core_tests` (Qt-free), `mg_studio_tests` offscreen, CLI tests in CTest
**Constraints**: `mg_core` stays Qt-free; songs without the entries keep every byte
**Scale/Scope**: one function, about seven calls

## Constitution Check

Offline, nothing is sent, no new dependency, no lock rule changed, no pinned hash changed (SC-003). Pass; the same after the design.

## Design

1. `keepSongRights(Composition& to, const Composition& from)` beside the licence functions (`include/midigenesis/core/reference_licence.h`, `src/core/reference_licence.cpp`).
   For each of `reference_licences`, `licence`, `ai_provenance`: when `from` has the entry, `to` gets the same text; else `to` is unchanged. The text isn't read.
2. Calls:
   - `ws::attachPlan` (`src/workspace/envelope.cpp:256`), from the base version. This covers `ws::compilePlan` (MGL editor, Load MGL plan with a folder,
     `studio plan apply`) and the MCP tool that stores a candidate (`authoring_tools.cpp:187`).
   - `orch::wb::loadPlan` (`workbench.cpp:227-262`) from `current`: Load MGL plan in a song without a folder, and what the window previews.
   - `orch::compileOverSong` (`session_locks.cpp:36-60`) from `song`: the composer's session.
   - beside `keepImportOrigin` in `state.cpp:606` and `specialist_util.cpp:125`: accepted plan proposals, also when compiled fresh.
   - in the compiler beside `keepImportOrigin` (`compiler.cpp:1488`), for callers that hand the old song over.
   - in the MGL editor's own compile (`mgl_editor.cpp`, `compileChecked`): Apply in a song without a folder, and with a lock, replaces the song by it. Found when the test of
     the window was written; `attachPlan` and `loadPlan` don't see that way.
   - in the run of agents, as soon as a song is made from the plan and before its revision is taken (`autonomy_loop.cpp`), from the version that the draft stands on: the check at the end of
     a run compares the stored song with the chosen one. The candidates of `--arm best-of-n` get them too (`studio_auto.cpp`), so that the revision in their list is the one that is stored.
     `studio auto revise` needs nothing: every arm starts from the song and changes only notes.
3. Transactions of proposals change the song in place (`src/mgl/transaction.cpp:360-364`) and need nothing.

## Project Structure

```text
include/midigenesis/core/reference_licence.h, src/core/reference_licence.cpp
src/workspace/envelope.cpp, src/mgl/compiler.cpp
src/orchestration/{workbench,session_locks,state}.cpp, specialists/specialist_util.cpp, autonomy/autonomy_loop.cpp
src/cli/studio/studio_auto.cpp
tests/core_standalone/plan_keeps_rights_check.cpp   new, registered in tests/workspace/CMakeLists.txt
tests/gui/test_composer_workbench.cpp, test_mgl_workspace.cpp   one slot each
docs/guides/professional.md
```

data-model.md and contracts/ are left out: no new entry, no new words, no new command.

**Same place, other ids**: MG-4332 (the copyright line in the MIDI export, `smf.cpp`, `package.cpp`), MG-4320 (`decompiler.cpp`, parser), MG-4036 (`keepImportOrigin`, the
neighbouring line), MG-4469 (`mgl_editor.cpp`, other lines).

## Complexity Tracking

None.
