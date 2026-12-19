# Implementation Plan: Escape keeps the recovery journal

**Branch**: `feat/g007-workspace` | **Date**: 2026-12-19 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/1632-mg-1632-song-workspace-musician-persist-part-1-of-2-part-3/spec.md`

## Summary

The legacy recovery offer (`MainWindow::checkRecovery`) becomes a three-way question built in a new studio unit
`src/gui/recovery_prompt.h/.cpp`: Restore, Keep for later (default for Escape and the close button) and Discard..., which
asks a second question whose default and Escape keep the journal. Keep for later moves this window's own autosave to a
free sibling journal name, so the kept journal is never written. The workspace recovery question (MG-346) moves into the
same unit unchanged (Escape = Open read-only) so both can be driven by a test. The bool decider used by tests and tools
keeps its meaning.

## Technical Context

**Language/Version**: C++20, Qt 6 Widgets (studio only)
**Primary Dependencies**: `StudioDocument` journal API (`hasRecovery`, `recover`, `clearJournal`), `RecoveryJournal`
**Storage**: the existing journal file; one new sibling name `<stem>-N<ext>` only after Keep for later
**Testing**: new `tests/gui/test_recovery_journal_kept.cpp` (mg_studio_tests, offscreen), registered also as
`backlog.cap_0228.ac03_recovery_journal_kept_until_confirmed`; existing `test_studio`, `test_studio_recovery`
**Target Platform**: Windows x64 of record; same code on Linux and macOS
**Project Type**: desktop application with a Qt-free core
**Performance Goals**: n/a (one dialog at start)
**Constraints**: mg_core untouched (no Qt in core); no format change; smoke test and harnesses stay non-interactive
**Scale/Scope**: 1 new studio unit, 3 changed studio files, 1 new GUI test

## Constitution Check

*GATE: passed before research and again after design.*

- Local-first, offline: no network, no provider. Yes.
- Human control and no destructive default (Studio 2.0 rules): the only deleting path is a confirmed Discard. Yes.
- Qt-free core: only src/gui changes. Yes.
- Accessibility: buttons with mnemonics, outcome in the status line. Yes.
- Proportionate verification: one focused GUI test with file-byte oracles. Yes.

No violation to justify.

## Project Structure

### Documentation (this feature)

```text
specs/1632-mg-1632-song-workspace-musician-persist-part-1-of-2-part-3/
├── plan.md, research.md, data-model.md, quickstart.md
├── contracts/recovery-offer.md
└── tasks.md
```

### Source Code (repository root)

```text
src/gui/recovery_prompt.h/.cpp        new: JournalOffer, askJournalOffer, confirmJournalDiscard, askWorkspaceRecovery
src/gui/mainwindow.h/.cpp             offer decider (JournalOffer), checkRecovery outcomes and status text,
                                      workspace decider calls askWorkspaceRecovery
src/gui/document.h/.cpp               keepJournalForLater(): moves this window's journal to a free sibling name
tests/gui/test_recovery_journal_kept.cpp   new
tests/workspace_saving.cmake          registers the ledger name for it
```

**Structure Decision**: a separate small unit so the dialogs can be driven by tests without constructing the whole
window flow, and mainwindow.cpp does not grow.

## Complexity Tracking

None.
