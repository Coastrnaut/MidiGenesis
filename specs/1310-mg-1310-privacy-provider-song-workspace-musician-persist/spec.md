# Feature Specification: Erased request words are gone from the song files (MG-1310)

**Feature Branch**: `feat/spec-ahead-7` (spec-ahead; no new branch)
**Created**: 2026-12-22
**Status**: Draft
**Input**: CAP-0024 (ledger acceptance, no test name; full review "fix_ac"): "Write unique text, erase through ordinary
UI, close/checkpoint. Scan database and WAL with independent bytes comparison. Ensure other notes remain. Plant UI-only
deletion".

## What main already does

MG-450 records each request's words in the song's prompt history and lets the person delete them from the history panel
("Delete words"). The erase overwrites the text in place and clears it. MG-491 turns on secure delete for every song
database, so freed space is zeroed. The MG-450 file test (`test_prompt_history_sqlite`) proves the words are absent from
the database file, but it erases through the program interface, truncates the log first and reads only the main file.
The panel test (`test_prompt_history_panel`) erases through the panel but reads no file bytes. Nothing proves the whole
path from the person's click to the files on disk. Nothing catches a panel that only hides the entry, either.

The MG-450 contract also says earlier copies may remain in checkpoint drafts: the brief panel saves the brief as a draft
before it records the request. Those copies are expected and stay. MG-1311 AC-2 lists them for the person.

## Clarifications

### Session 2026-12-22

- Q: How is the number of draft copies counted when two checkpoints share one stored draft? → A: Stored drafts are kept once per distinct content, so the count is the number of times A occurs inside the distinct stored drafts that the song lists, the same list MG-1311 AC-2 shows.
- Q: How is the no-draft case (scenario 5) built? → A: The request is recorded without a draft, as the MG-450 file test does, and is then deleted through the history panel. Planning through the brief panel always saves a draft first.
- Q: What may the unique words contain? → A: ASCII letters, digits and spaces only, at least 24 bytes, so the stored text and the stored brief hold them byte for byte and need no escaping.

### Session 2026-12-25

Checklist repair (requirements review of 2026-12-25, gate 6), wording only; a reversible lead decision, no one asked.

- Q: How does the spec say that the window's code does not change, without naming a source folder? → A: "the program's
  window does not change"; the folder is named in plan.md. No requirement changes.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Deleting a request's words removes them from the files (Priority: P1)

A musician types a brief with words they later regret and starts planning. Later they open the history panel, select
that request and choose "Delete words". After the song is closed, the words are no longer stored anywhere in the song's
database or its write-ahead log, apart from the drafts the person was told about. Every other request's words remain.

**Why this priority**: this is the privacy promise the delete button makes; until now only part of it was proved.

**Independent Test**: plan two briefs, each with unique words (A, then B), through the brief panel. Delete A's words
through the history panel with the confirmation accepted, then close the song. A byte scan of the database file and any
log file finds A only inside the stored drafts. The number of A copies the files hold equals the number of draft copies
the song lists. B is present in its history entry.

**Acceptance Scenarios**:

1. **Given** request A was planned and then deleted through the panel, **When** the song is closed, **Then** a plain byte
   search of the database and log files finds A exactly as many times as the song's stored drafts hold A, and A's history
   entry holds no words.
2. **Given** request B was never deleted, **When** the files are scanned, **Then** B is still in the history and can
   still be reused.
3. **Given** the person cancels the confirmation, **When** the files are scanned after close, **Then** A is still in
   the history.
4. **Given** a planted fault where the panel only hides the entry and nothing is erased, **When** the files are scanned,
   **Then** the count of A exceeds the draft count and the test fails.
5. **Given** a request recorded without a draft (as in the MG-450 file test), **When** it is deleted and the song closed, **Then** A is found 0 times.

### Edge Cases

- The scan runs only after the song is closed (the log is folded into the database at close). A crash before close is
  out of scope, as the MG-450 notice already says.
- The search is a plain byte comparison, independent of the database engine: no query decides what counts as present.
- Words that differ only in letter case count as different. The test uses ASCII letters, digits and spaces, at least
  24 bytes, so a chance match is impossible and no escaping changes the bytes.
- Backups and exported archives made before the delete keep their copies, as the MG-450 notice says. They are not scanned.
- The song's music and its versions are unchanged by the delete.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: After a delete through the history panel and a close, the database and log files MUST hold no copy of the
  deleted words outside the song's stored drafts.
- **FR-002**: The count of copies in the files MUST be compared, by a plain byte search, with the count of draft copies
  the song itself reports. The two must be equal.
- **FR-003**: Every request that was not deleted MUST keep its words and stay reusable.
- **FR-004**: A cancelled confirmation MUST leave the words in place.
- **FR-005**: A delete that only changes what the panel shows (planted) MUST fail the test.
- **FR-006**: No product behaviour changes. The proof drives the existing panel and store, and stored songs replay
  unchanged.
- **FR-007**: Tests use temporary local folders only, with no network, provider or spend.

### Key Entities

- **Request words**: the brief text recorded in the song's prompt history (MG-450).
- **Draft copy**: a stored checkpoint draft that still holds the words (expected; listed by MG-1311 AC-2).

## Success Criteria *(mandatory)*

- **SC-001**: After the delete and close, the copies of A found in the files equal the drafts that hold A, and A's history
  entry holds 0 bytes of A.
- **SC-002**: B is found at least once, and B's request can be reused.
- **SC-003**: The planted fault (the entry is only hidden) makes the check fail. A second plant, which clears the text
  without the zero overwrite and with secure delete off, is reported with its copy count. It shows how sensitive the scan
  is, but it is not a pass condition, because the engine may reuse that space.
- **SC-004**: For a request with no draft copy, A is found 0 times.

## Assumptions

- The ledger has no test name. The proposed name is `backlog.cap_0024.ac01_erased_words_absent_db_wal`, with AC text as in
  FR-001..005 (the "fix_ac" correction).
- Whether a delete should also remove the draft copies is outside this feature. It would change the MG-450 contract and
  the append-only checkpoints, so it needs an owner ruling.
- The history panel already exists (MG-450), so the program's window does not change. The test lives with the panel's tests.
- No metric registry rows.
