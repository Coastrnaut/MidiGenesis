# Feature Specification: Escape keeps the recovery journal

**Feature Branch**: `feat/g007-workspace`

**Created**: 2026-12-19

**Status**: Draft

**Input**: MG-1632 (ledger AC-3): "Escape keeps the recovery journal, and discarding it asks for confirmation." Test
`backlog.cap_0228.ac03_recovery_journal_kept_until_confirmed`. Fail: Escape deletes the journal.

## Clarifications

### Session 2026-12-19

- Q (lead decision at implementation, 2026-12-19): custom button labels (Restore, Keep for later, Discard...) or the
  standard Yes/No/Discard question? → A: the standard question with Yes, No and Discard and a sentence saying what No
  and Discard do. The studio's UX inventory, usability baseline, capability map and guide checks read the prompt as the
  standard question "Recover" in MainWindow; custom buttons would have renamed that dialog for every one of them.
  Behaviour is unchanged: No, Escape and the close button keep the journal; only a confirmed Discard deletes it.
Answered with documented, reversible defaults (autonomous run, no owner question).

- Q: After Keep for later, where does this window's own autosave go, given that a new autosave into the kept journal
  would hide the kept state behind a newer one? → A: To a separate journal file beside the kept one (the first free name
  with a "-2", "-3", ... suffix); the kept journal is never written by this window, so the next start offers it unchanged.
- Q: Does the second question of Discard name the time of the autosaved state? → A: No; it names what is lost (the
  autosaved, unsaved changes) and that it cannot be undone. The journal holds no reliable wall-clock time.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Escape or close never throws the unsaved work away (Priority: P1)

The studio closed without saving (a crash, a power cut). On the next start it offers to restore the last autosaved
state from the recovery journal. The musician presses Escape, or closes the question with the window's close button,
because they want to look first. Today that counts as "No" and the journal is deleted, so the autosaved work is gone.
After this feature the journal stays exactly as it was, and the offer comes back at the next start.

**Why this priority**: it is the only copy of unsaved work; one stray key press must not destroy it.

**Independent Test**: leave a journal behind, start the studio, press Escape at the offer, check the journal file is
still there byte for byte and offered again at the next start.

**Acceptance Scenarios**:

1. **Given** a recovery journal from an interrupted session, **When** the person presses Escape at the recovery offer,
   **Then** the journal file is unchanged, the song is not restored, and the status line says the journal was kept for
   later.
2. **Given** the same, **When** the person closes the offer with the window's close button, **Then** the same holds.
3. **Given** the journal was kept, **When** the studio starts again, **Then** the offer appears again.
4. **Given** the offer, **When** the person chooses Yes (restore), **Then** the autosaved state is restored as today.

---

### User Story 2 - Discarding asks first (Priority: P1)

The musician really does not want the autosaved state. They choose Discard at the offer; the studio asks once more,
naming what will be lost, and only a confirmed discard deletes the journal.

**Why this priority**: the acceptance asks for it; deletion cannot be undone.

**Independent Test**: choose Discard, then answer the second question with Escape, then with the confirm button.

**Acceptance Scenarios**:

1. **Given** the offer, **When** the person chooses Discard and then presses Escape (or Cancel) at the confirmation,
   **Then** the journal is unchanged and the song is not restored.
2. **Given** the offer, **When** the person chooses Discard and confirms, **Then** the journal is deleted and the
   status line says so.
3. **Given** the confirmation question, **When** the person presses Enter without choosing, **Then** the default button
   keeps the journal.

---

### User Story 3 - The song workspace recovery question is safe too (Priority: P2)

A song kept in a song workspace did not close normally. The startup question offers Recover, Open read-only and
Export. Escape or the close button opens the song read-only and changes nothing.

**Why this priority**: the same key must behave the same in both recovery questions.

**Independent Test**: answer the workspace recovery question with Escape and check nothing in the workspace changed.

**Acceptance Scenarios**:

1. **Given** a workspace whose last session did not close normally, **When** the person presses Escape at the
   recovery question, **Then** the song opens read-only and no stored version, draft or recovery mark is written or
   deleted.

### Edge Cases

- The journal file cannot be deleted after a confirmed discard (read-only file): the person is told it was not deleted;
  nothing else changes.
- Another studio window of the same person is running: as today, only a confirmed discard by the person may remove a
  journal this window did not write.
- No journal exists: no question is asked.
- A session that kept a journal and then crashes leaves its own separate journal beside the kept one; the next start
  offers the kept (main) journal; the separate file stays on disk and is never deleted automatically.
- Restore fails (damaged journal): the existing failure message is shown and the journal is not deleted.
- Automated runs (smoke test, test harnesses) that answer the offer from code keep their current answers; their
  explicit "decline" stays a discard without a second question, because it comes from code, not from a key press.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The recovery offer MUST give three choices: Yes (restore), No (keep the journal for later) and Discard,
  and its text MUST say that No keeps the journal and Discard deletes it after a confirmation. Enter (the default
  button, Yes) MUST restore, which never deletes anything.
- **FR-002**: No, Escape and the dialog's close button MUST keep the journal for later; keeping MUST leave the journal
  file unchanged and MUST NOT restore anything.
- **FR-003**: Discard MUST ask a second question that names what is lost (the autosaved, unsaved changes) and says it
  cannot be undone; its default button, Escape and its close button MUST keep the journal.
- **FR-004**: Only a confirmed discard MUST delete the journal.
- **FR-005**: After the offer the status line MUST say which of the three outcomes happened (restored, kept for later,
  discarded), so keyboard and screen reader users learn it without a dialog.
- **FR-006**: A kept journal MUST be offered again at the next start, unchanged: after Keep for later the window MUST
  write its own autosaves to a separate journal file beside it (first free name with a "-2", "-3", ... suffix) and MUST
  never write, clear or replace the kept journal.
- **FR-007**: Escape and the close button at the song workspace recovery question MUST open the song read-only and write
  nothing (existing Open read-only behaviour).
- **FR-008**: All buttons MUST have keyboard mnemonics.
- **FR-009**: An answer supplied from code (tests, smoke test, harnesses) MUST keep its current meaning: "restore" restores,
  "decline" discards without a second question. This path exists only when code installs an answer; the dialogs the
  person sees never take it.

### Key Entities

- **Recovery journal**: the autosave file the studio writes while a song has unsaved changes.
- **Recovery outcome**: restored, kept for later, or discarded.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: In 4 of 4 non-confirming answers (Escape at the offer, close at the offer, Escape at the confirmation,
  default button at the confirmation) the journal is byte-identical afterwards.
- **SC-002**: 1 of 1 confirmed discard removes the journal.
- **SC-003**: 1 of 1 Escape at the workspace recovery question writes nothing to the workspace.
- **SC-004**: A kept journal is offered again at the next start in 1 of 1 runs.

## Assumptions

- The record's test name `backlog.cap_0228.ac03_recovery_journal_kept_until_confirmed` is used for the new check.
- "Keep for later" changes nothing on disk; the next start simply finds the same journal.
- The workspace question already maps Escape to Open read-only (its reject button); this feature adds the check that
  guards it.

## Dependencies

MG-122 (recovery journal), MG-345 (shared journal path), MG-346 (workspace startup recovery).
