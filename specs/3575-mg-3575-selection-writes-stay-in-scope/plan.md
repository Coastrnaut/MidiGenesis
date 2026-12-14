# Implementation Plan: Extension and Regenerate selection write only their selection

**Branch**: `feat/mg-3575-3579-protect-writes` | **Date**: 2026-12-13 | **Spec**: [spec.md](spec.md)

## Summary

Two studio commands stop writing into the song. Each makes a selection proposal on a copy with the existing scoped proposal check, and the person accepts or discards it. Accept uses the song's approval path with the base the proposal was made on.

## Technical Context

**Language/Version**: C++20

**Primary Dependencies**: mg_core (Qt-free) for the proposal helpers; Qt Widgets for the studio window only

**Storage**: none new; an accepted proposal is one ordinary version or undo step

**Testing**: one Qt-free check program `selection_scope_check` (test `core.selection_scope`) and changed cases in `tests/gui/test_studio.cpp`; written, not run (BUILD-1000)

**Target Platform**: Windows x64, Linux and macOS alike; no platform code

**Project Type**: desktop studio plus core library

**Performance Goals**: one extra scope check per proposal; an extension proposal checks each new note once (linear in its notes times the track's notes)

**Constraints**: direct note editing unchanged; no provider calls; core stays Qt-free

**Scale/Scope**: one new file pair in src/generators, one window file, one test file new, one test file changed

## Constitution Check

- II Offline, deterministic: no network, clock only for the seed the studio already takes. Pass.
- III Modular: helpers in the Qt-free generators library beside the scoped proposal they use. Pass.
- V Tests: every FR has a named check; written and compiled, run in the one full test run. Pass with that note.
- Studio 2.0 human control: nothing reaches the song without the person's accept. Pass.

Checked again after the design: no change.

## Project Structure

```text
include/midigenesis/generators/scoped_write.h   new: SelectionProposal, proposeSelectionRegeneration, proposeExtensionInsert, selectionProposalText
src/generators/scoped_write.cpp                 new (globbed source)
src/gui/mainwindow.h, mainwindow.cpp            pending proposal, accept and discard buttons
tests/core_standalone/selection_scope_check.cpp new
tests/generators/CMakeLists.txt                 registration of core.selection_scope
tests/gui/test_studio.cpp                       Ctrl+R and extension cases accept the proposal first
```

## Design

1. **Regenerate selection** (FR-001..003, FR-005). The engine regenerates whole bars on a copy (`regenerateRegion`). The result keeps every song note that starts outside the selection, and every protected note; from the copy it takes only new notes that start inside the selection, passed through the collision and clip rule (`resolveFreshNotes`) against the kept notes and the selection end. `makeScopedProposal` with the scope {active track, [start, end)} refuses anything else.
2. **Extension** (FR-004, FR-005). Every song note is kept. Extension notes that start in the selection pass the collision and clip rule; a note that would sound in a locked section or a notes region lock is left out and counted. The scope check runs on the whole result.
3. **Window** (FR-006, FR-007). One pending proposal and its base token. Accept: `StudioDocument::approve(result, baseToken, label)`; a different current token, or `ws.service.stale`, gives `selection.stale` and drops it. Discard drops it. The status line shows `selectionProposalText`.
4. **Undo** (FR-006). approve is one step by the person, so undo gives the base back exactly.

## Complexity Tracking

None.
