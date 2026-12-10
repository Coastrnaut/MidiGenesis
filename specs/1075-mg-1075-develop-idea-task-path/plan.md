# Implementation Plan: Develop-idea task path

**Branch**: `round8/mg-1074-1077-taskpaths` | **Date**: 2026-12-10 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/1075-mg-1075-develop-idea-task-path/spec.md`

## Summary

Bring a person's own MIDI idea into the studio and build around it in the Compose workspace: File > Import MIDI
(and an Import MIDI idea button on the Develop idea panel) reads the file offline (`midi::readSmf` +
`midi::smfToComposition`, which marks `source = smf-import`) into the document as one undoable change; the new
Develop idea panel lists tracks with lock state, offers Lock hook (existing track lock), Add bass and drums (adds the
missing empty tracks, then `edit::proposeRegeneration` over the hook's bars for the new tracks only, kept in an
`edit::ProposalSet`), a scope display in words, Accept / Reject / Undo, and the stale refusal with a "Make a new
proposal" button. A Qt-free helper computes the hook bars and the scope display text so the wording is tested
without a window. One offscreen key-only test drives the whole path and writes the task log.

## Technical Context

**Language/Version**: C++20

**Primary Dependencies**: mg_core (`midi::readSmf`, `smfToComposition`, `edit::proposeRegeneration`, `RegenScope`,
`ProposalSet`, `checkScopedResult`, `canonicalEventHash`), Qt 6 Widgets (mg_gui), existing `StudioDocument`
(apply/setComposition/undo/revisionToken)

**Storage**: the song goes through the document (legacy file or song workspace); proposals are in memory only
(MG-1060 rule); task log JSON at `MG_DEVELOP_IDEA_REPORT`

**Testing**: new Qt-free `core.develop_idea` (shell helper: hook bars, scope text, accept decision) and
`test_develop_idea_task_path` (tests/gui glob, offscreen, RUN_SERIAL, TIMEOUT 300)

**Target Platform**: Windows x64 of record; Linux/macOS dev builds

**Project Type**: desktop application plus Qt-free core

**Performance Goals**: proposal for a 4-bar hook is computed synchronously by the existing regeneration (bounded by the
existing engine; the test bounds the whole run by its 300 s CTest timeout)

**Constraints**: offline, zero outbound connections; key events only in the test; locked tracks byte-identical;
nothing resent, retried or merged after a stale refusal; Qt-free core helper; files owned by the other G-slot
(ab_audition*, variant_generation_panel, compare_dock, candidate_decisions_panel) untouched; regeneration code
(src/generators/edit.cpp) untouched ("non-regen parts" of mainwindow.cpp only)

**Scale/Scope**: one new panel, one new menu action, one Qt-free helper, two tests

## Constitution Check

| Principle | Check | Result |
|-----------|-------|--------|
| I Native toolchains | C++/CMake; tests registered through existing globs and shell.cmake | PASS |
| II Local-first, deterministic core | Import and regeneration offline; helper in mg_core without Qt; fixed seed per proposal shown in the log | PASS |
| III Modular engines | Uses the existing generators through the MG-1059 strategy resolution | PASS |
| IV Verified MIDI correctness | Hook notes compared with an independent `readSmf` reading of the fixture file | PASS |
| V Test-first | Core and GUI tests written before the panel | PASS |
| VI Honest quality | Log records software timings; human fields "not evaluated"; no participant | PASS |
| VII Provenance | Imported songs keep `source = smf-import`; rights not set automatically; synthetic hook written by the test | PASS |
| Studio 2.0 control | One writer (the document); locks checked by regeneration and again by the workspace; stale base refused, no silent merge; Undo exact | PASS |

## Project Structure

### Documentation (this feature)

```text
specs/1075-mg-1075-develop-idea-task-path/
├── plan.md, research.md, data-model.md, quickstart.md
├── contracts/develop-idea.md
└── tasks.md
```

### Source Code (repository root)

```text
include/midigenesis/shell/develop_idea.h     # Qt-free: hookBars, scopeDisplay, acceptDecision
src/shell/develop_idea.cpp
src/gui/develop_idea_panel.h/.cpp            # the panel (Compose workspace)
src/gui/studio_shell.cpp                     # hosts the panel under the Compose page
src/gui/mainwindow.cpp/.h                    # File > Import MIDI... (actionImportMidi), importMidiFile(path)
src/CMakeLists.txt                           # new sources (mg_core / mg_gui lists)
tests/core_standalone/develop_idea_check.cpp + tests/shell.cmake   # core.develop_idea
tests/gui/test_develop_idea_task_path.cpp + tests/qt/CMakeLists.txt  # RUN_SERIAL TIMEOUT 300
```

**Structure Decision**: wording and decisions Qt-free in `mg::shell` (as MG-394's first-song flow), widgets in mg_gui,
the menu action in the window, the panel hosted by the shell's Compose page.

## Complexity Tracking

Not applicable.
