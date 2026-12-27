# Implementation Plan: An edit made while a background save runs is never thrown away (MG-4265)

**Branch**: `fix/mg-4265-newer-edits` | **Date**: 2026-12-23 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/4265-mg-4265-newer-edits-survive-a-background-save/spec.md`

## Summary

The answer of a background save is handled in one function (`EditAutosave::finishAsync`). On a refusal and on "nothing to
save" it clears the newer edits too. The change: newer edits stay in the list of unsaved edits. They're saved next by the
timer, or held on their old version when the song was changed elsewhere. One new private helper, used by the background
save and by the save the person waits for, recognises an own save that arrived. The studio document gets two small changes:
the save timer is set again when an action was stopped by a refused running save, and the message of MG-4132 names only the
edits that are really unsaved.

## Technical Context

**Language/Version**: C++20 (MSVC, Ninja presets)

**Primary Dependencies**: mg_core (Qt-free): autosave, document bridge, workspace service. Qt 6 only in the studio document.

**Storage**: the song workspace; no new table, column or file.

**Testing**: a new core test with one function per case (tests/core_standalone/mg4265_newer_edits_check.cpp); the existing
autosave, uncertain-save and disk-fault tests; cases with the real writer thread in tests/gui/test_studio_autosave.cpp.

**Target Platform**: Windows x64 (record), Linux and macOS through CI.

**Project Type**: desktop studio with a Qt-free core.

**Performance Goals**: no extra work on a save that goes through. After a "changed elsewhere" answer: one read of the
current version, one read of the history list (at most 1000 entries, no songs) and one content hash per unsaved edit.

**Constraints**: mg_core stays Qt-free; no change of stored data; nothing is written by the check.

**Scale/Scope**: src/workspace/autosave.cpp, include/midigenesis/workspace/autosave.h, src/gui/document.cpp, tests.

## Constitution Check

- I Native toolchains: unchanged. PASS
- II Offline deterministic core: no clock, no network; mg_core without Qt. PASS
- III Modular: one private helper in the class that owns the unsaved edits. PASS
- IV Correctness and locks: every write still goes through the store's own version and lock check. PASS
- V Honest verification: every case first red on today's code; planted faults as patches outside the repository. PASS
- VI/VII: no claims, no data, no licence change. PASS
- Studio 2.0 rules: no silent loss of an edit; no competing song: an edit keeps the version it was made on. PASS

Post-design re-check: PASS (no new public function, no new state, no new file format).

## Project Structure

### Documentation (this feature)

```text
specs/4265-mg-4265-newer-edits-survive-a-background-save/
├── plan.md
├── research.md
├── data-model.md
├── quickstart.md
├── contracts/background-save-answer.md
├── checklists/
└── tasks.md
```

### Source Code (repository root)

```text
src/workspace/autosave.cpp                              finishAsync, flush, arrivedSteps, confirmArrived
include/midigenesis/workspace/autosave.h                rules in words, the two private helpers
src/gui/document.cpp                                    flushPending (timer), storePendingEdits (names)
tests/core_standalone/mg4265_newer_edits_check.cpp      new, one function per case
tests/core_standalone/workspace_autosave_check.cpp      the case that asserted today's loss
tests/gui/test_studio_autosave.cpp                      with the real writer thread
tests/workspace_saving.cmake                            registers the new core test
```

**Structure Decision**: the existing layout; no new folder.

## Complexity Tracking

None.
