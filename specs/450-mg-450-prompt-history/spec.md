# Feature Specification: MG-450 Prompt history

**Feature Branch**: `450-mg-450-prompt-history`

**Created**: 2026-12-01

**Status**: Draft

**Input**: User description: "MG-450 Prompt history: Persist user-authored musical instructions independently of provider transcript. Define prioritized user journeys, functional and nonfunctional requirements, non-goals, error states, data ownership and acceptance: Search, reuse and optional deletion without erasing derived song. Preserve existing functionality and approved Round 3 decisions."

**Dependency and data ownership**: Depends on MG-449 (templates) and MG-447 (brief and save-before-dispatch). The
history holds the musician's own musical instructions (the brief text and its structured fields) each time they asked
for work. It belongs to the song workspace and the musician. It is separate from optional provider transcripts
(MG-491, off by default, encrypted) and from provider audit rows: the history exists whether or not transcripts are
enabled, and deleting a history entry never touches versions, sessions, tasks, candidates, decisions, audit rows or
transcripts. Existing behaviour that stays unchanged: transcripts, audit, revisions, sessions, backups and archives.

## Clarifications

### Session 2026-12-01

Autonomous run (worktree agent rules): documented reversible defaults, not owner approvals. No owner blocker found.

- Q: Where is an entry recorded relative to the MG-447 brief save? → A: Right after the brief ticket is obtained and before the work is handed on, in its own store transaction; if recording fails, the start is refused with nothing dispatched (the saved brief draft stays).
- Q: Which song version does an entry point to? → A: The head version of the entry's branch when it was recorded (a reference only; the song never depends on the entry).
- Q: Do archives and backups include the history? → A: Yes, like any workspace table (it is user-authored musical data, not a transcript); the deletion message says earlier backups and exports keep the copy they were made with.
- Q: How does search match? → A: Case-insensitive (ASCII letters) substring of the query against the description and the structured fields (genre, mood, instruments, constraints); deleted entries never match; results newest first; query 1..200 bytes without control characters, empty query lists all.
- Q: Is a duplicate brief recorded twice? → A: Yes: each start is a separate entry (the history is a log of requests, not a set).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Every request is remembered with the musician's own words (Priority: P1)

Whenever the musician starts work from a brief (Plan song, Create song with planning), the exact brief is added to the
song's prompt history with the time, the branch and the song version it was given for. The history survives closing
and reopening the song and does not depend on transcripts being enabled.

**Why this priority**: Without durable history the musician cannot see or reuse what they asked for; this is the
foundation for search, reuse and deletion.

**Independent Test**: Start work three times with different briefs, reopen the workspace file, list the history: three
entries, newest first, each with the exact brief, branch and version; transcripts stay off and empty.

**Acceptance Scenarios**:

1. **Given** a saved brief ticket (MG-447), **When** work is started, **Then** one history entry is stored before the
   work is handed on, holding the exact brief, branch and current version.
2. **Given** transcripts are off, **When** history entries are stored, **Then** no transcript exists and the history is
   complete.
3. **Given** the workspace is reopened, **When** the history is listed, **Then** every entry is shown unchanged.

---

### User Story 2 - Search and reuse (Priority: P1)

The musician types words into a search box and sees matching entries (description or musical fields, case-insensitive
for letters A-Z). Choosing an entry and "Reuse" puts that brief back into the brief editor as an unsaved draft
(MG-447) without starting anything.

**Why this priority**: Acceptance gate ("search, reuse").

**Independent Test**: Search table over a fixture history; reuse fills the brief panel exactly and starts nothing.

**Acceptance Scenarios**:

1. **Given** entries mentioning "strings" and "piano", **When** searching "STRINGS", **Then** only matching entries are
   listed, newest first.
2. **Given** an entry, **When** Reuse is chosen, **Then** the brief editor shows that brief and nothing is sent.

---

### User Story 3 - Delete a prompt without losing the song (Priority: P2)

The musician can delete the text of one entry (after confirming). The entry remains as a marker ("deleted on ...") so
the history stays truthful, but its words and fields are erased from the song workspace file. The song itself (every
version, branch, session, candidate and decision) is unchanged. The musician is told plainly that earlier copies may
remain in backups, exported archives and earlier saved drafts.

**Why this priority**: Acceptance gate ("optional deletion without erasing derived song") and privacy control over
user-authored text (autocreator.md section 5).

**Independent Test**: Record entries, commit song versions, delete one entry: the entry text is empty and marked
deleted, every version and record is byte-identical, a search no longer finds the deleted words.

**Acceptance Scenarios**:

1. **Given** an entry and a derived song version, **When** the entry is deleted, **Then** its text and fields are gone,
   the entry shows it was deleted, and all song versions and records are unchanged.
2. **Given** a deleted entry, **When** searching for its former words, **Then** it is not found and Reuse is unavailable.
3. **Given** a read-only workspace, **When** deletion is attempted, **Then** it is refused and nothing changes.

### Edge Cases

- The history reaches its size bound (5,000 entries): recording a new entry is refused with a clear message and the
  requested work is not started (no silent deletion of older entries).
- An entry text that is not a readable brief (corrupted) is shown as unreadable and cannot be reused; other entries are
  unaffected.
- Deleting an already-deleted or unknown entry is refused.
- A search query longer than 200 characters or with control characters is refused.
- Empty search lists everything.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The song workspace MUST keep a durable prompt history: per entry the exact brief text and fields, source,
  branch, the version current when it was recorded, the time, and a deletion marker.
- **FR-002**: Starting work from a brief MUST record the history entry before the work is handed on; failure to record
  MUST stop the start (nothing dispatched).
- **FR-003**: The history MUST be independent of provider transcripts and audit: present with transcripts off; deleting
  history never touches them, and deleting transcripts never touches history.
- **FR-004**: The history MUST be listable newest first and searchable by case-insensitive substring over the
  description and the structured fields.
- **FR-005**: Reuse MUST return the stored brief exactly and MUST NOT start any work.
- **FR-006**: Deletion MUST erase the entry's text and fields from the workspace, keep a dated marker, refuse unknown or
  already-deleted entries, and leave every version, branch, session, task, candidate, proposal, decision, audit row and
  transcript unchanged.
- **FR-007**: The deletion message MUST say that backups, exported archives and earlier checkpoint drafts may still hold
  copies.
- **FR-008**: Entries MUST contain no credentials (briefs are validated by MG-447 rules before recording).
- **FR-009**: The history panel's controls MUST have accessible names and keyboard access; deletion asks for
  confirmation.
- **FR-010**: Recording, listing, searching, reusing and deleting MUST NOT contact any provider or the network.

### Key Entities

- **Prompt history entry**: sequence number, source, branch, version, created time, brief text (canonical), erased time.
- **History search**: query text, matching entries.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 100% of started requests in tests have a history entry stored before hand-off.
- **SC-002**: After reopening, the listed history equals what was recorded (count and content).
- **SC-003**: After deleting an entry, 0 bytes of its brief text remain in the workspace's history table, and the song
  fingerprint (all versions and records) is identical to before.
- **SC-004**: Search returns exactly the oracle's matches for every query in the test table.

## Assumptions

- Storage is an additive workspace schema migration (a new table); older workspaces are upgraded in place without
  changing existing rows.
- The source is one of `plan` (Plan song), `quick_start` (new song wizard) or `reuse` (a reused entry started again).
- Deleted text is overwritten in the database file (the store already enables secure deletion, MG-491); copies in
  checkpoint drafts, backups and archives are not rewritten (immutable history), and the message says so.
- The history panel is undocked; docking belongs to MG-402..406.

## Non-goals

- No provider transcripts, responses or tool calls in the history.
- No cross-song or global history; no cloud sync.
- No editing of past entries (reuse creates a new draft instead).
