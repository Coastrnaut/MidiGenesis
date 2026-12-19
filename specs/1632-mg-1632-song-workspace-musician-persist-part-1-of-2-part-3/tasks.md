# Tasks: Escape keeps the recovery journal (MG-1632)

**Input**: plan.md, spec.md, research.md, data-model.md, contracts/recovery-offer.md, quickstart.md
**Tests**: requested by the ledger acceptance (`backlog.cap_0228.ac03_recovery_journal_kept_until_confirmed`).

## Phase 1: Setup

- [X] T001 Register `test_recovery_journal_kept` under the ledger name `backlog.cap_0228.ac03_recovery_journal_kept_until_confirmed` (mg_studio_tests, offscreen, RESOURCE_LOCK qt-offscreen, TIMEOUT 300) in tests/workspace_saving.cmake

## Phase 2: Foundational

- [X] T002 Create src/gui/recovery_prompt.h and src/gui/recovery_prompt.cpp: `enum class JournalOffer { Restore, Keep, Discard }`; `askJournalOffer(QWidget*)` (buttons "&Restore" default, "&Keep for later" escape button, "&Discard..." which calls `confirmJournalDiscard`; a declined confirmation returns Keep); `confirmJournalDiscard(QWidget*)` ("&Discard" destructive, "&Keep" default and escape button); `askWorkspaceRecovery(QWidget*, const ws::RecoveryScan&)` moved from the MainWindow constructor with Open read-only as escape button
- [X] T003 Add `StudioDocument::keepJournalForLater()` in src/gui/document.h/.cpp: journal path becomes the first free `<stem>-N<ext>` (N 2..99) beside the kept file, `journalWritten_` false; when no name is free the journal path is cleared and false is returned

## Phase 3: User Story 1 and 2 - Escape keeps, Discard asks (P1)

**Independent test**: leave a journal, answer the offer with Escape / close / Discard+Escape / Discard+Enter / Discard+Discard; compare the file bytes.

- [X] T004 [US1] Write tests/gui/test_recovery_journal_kept.cpp: Escape at the real offer keeps the journal byte-identical and it is offered again by a new window; close button the same; Restore restores; after Keep the window autosaves to `recovery-2.mgj` and the kept file is unchanged; status texts per contract
- [X] T005 [US2] Add the Discard cases to tests/gui/test_recovery_journal_kept.cpp: Discard then Escape keeps; Discard then Enter keeps; Discard then Discard deletes and says so
- [X] T006 [US1] In src/gui/mainwindow.h/.cpp add `setRecoveryOfferDecider(std::function<JournalOffer()>)`, map `setRecoveryDecider(bool)` to Restore/Discard (FR-009), default decider `askJournalOffer(this)`; `checkRecovery` handles the three outcomes with the contract's status texts (restore failure keeps the journal; undeletable journal reported); move the restore status message out of `launch`

## Phase 4: User Story 3 - Workspace question (P2)

- [X] T007 [US3] Use `askWorkspaceRecovery` in the MainWindow constructor (src/gui/mainwindow.cpp) instead of the inline lambda
- [X] T008 [US3] Add to tests/gui/test_recovery_journal_kept.cpp: Escape at `askWorkspaceRecovery` returns Open read-only; attaching a crashed workspace with that answer leaves the database bytes unchanged

## Phase 5: Polish

- [X] T009 Build mg_studio_tests and midigenesis_studio (Release, warnings as errors) through the build token
- [X] T010 Run the checks of quickstart.md

## Dependencies

T002, T003 before T006; T006 before T004/T005 can pass; T007 after T002; T001 any time.

## Parallel opportunities

T002 and T003 touch different files. T004/T005/T008 are one file (sequential).

## Implementation strategy

MVP = Phase 3 (the acceptance). Phase 4 guards the workspace question.
