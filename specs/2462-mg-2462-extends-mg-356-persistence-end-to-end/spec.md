# Feature Specification: MG-2462 Extends MG-356 Persistence end-to-end

**Feature Branch**: `feat/spec-ahead-4` (spec directory `2462-mg-2462-extends-mg-356-persistence-end-to-end`)

**Created**: 2026-12-22

**Status**: Draft (spec-ahead: specify..analyze only)

**Input**: User description: "MG-2462 Extends MG-356 Persistence end-to-end (rule-8; R8-189, CX015-0007). AC-1: a
retried request is deduplicated by its idempotency key in the candidate list (test backlog.r8_189.ac01, fails on planted
MG-356-as-passed). AC-2: head, note sequence and pending queues must match between graceful shutdown and process death
(after recovery); either path alone is inadequate. AC-3: after reopen, the note-event sequence is compared by
independent code; head id or manifest existence alone is not enough."

**Builds on**: MG-356 (persistence end-to-end, pass), MG-363 (candidate storage), MG-340/MG-341 (request journal and
retry decisions), MG-345 (graceful shutdown), MG-346 (startup recovery). Rule 8: MG-356 is not reopened.

## Clarifications

### Session 2026-12-22

Autonomous spec-ahead run: recommended documented defaults under the owner's standing instruction (decisions 311 and
323). No owner blocker.

- Q: Should a second delivery of the same request be refused when it is stored, or stored and folded in the list? →
  A: Stored and folded: every validated result is persisted before display (Studio 2.0 rule), the list folds it.
- Q: Can the person approve a folded delivery? → A: Not from the candidate list (it offers only the listed entry); a
  folded delivery stays loadable by its record hash for audit.
- Q: Which delivery is listed for a key? → A: The first stored (oldest); later ones are folded into it.
- Q: Where do the AC-2 and AC-3 comparisons run? → A: In the MG-356 end-to-end setting on a real workspace file with a
  killed child process, as new tests `backlog.r8_189.ac02` and `backlog.r8_189.ac03`; the MG-356 test stays as it is.

### Session 2026-12-30

Research's sentences of 2026-12-25 (ledger note, group PDD, SPLIT). They replace the answers above that speak of folding.

- Q: Is a retried request listed twice (AC-1)? → A: AC-1 is withdrawn; nothing is built for it. The request journal keeps at most one receipt per
  request: an attempt that was retried is no longer dispatched, so its late answer is refused (`ws.journal.state`) and the
  retry's answer is the only new proposal. The native fallback and the provider's answer of one attempt (MG-2986) stay two entries. No candidate
  list is folded and no product code changes.
- Q: How are the two endings compared (AC-2)? → A: For each of the 8 stages one run ends with the normal close and one is killed. Both files are then
  opened the same way: scan, and the person's Recover wherever the scan offers it or a request is still marked dispatched. Compared are the
  head's sequence and content hash, the note rows, the undo and redo depth, and per queue the count and the (role, scope, status) of each
  entry. Ids and times are never compared. A stage in which the child gave no READY line fails.
- Q: What does stage `dispatched` end with? → A: Both files hold exactly one uncertain request that offers Retry and Abandon, and the request
  log still has one line.
- Q: What is a note row, and what may its reader use (AC-3)? → A: (track id, start, duration, pitch, velocity, note id, locked), sorted by all
  seven, compared as a list with its count. The reader uses SQLite and JSON only.
- Q: The scan lists Recover among its actions for every song. When is it "offered" here? → A: When the scan asks for attention (the song was not
  closed normally, or a request waits for a decision), as the studio shows it. (Builder's default, reversible.)

## User Scenarios & Testing *(mandatory)*

### User Story 1 - withdrawn

AC-1 (one candidate per retried request) is withdrawn, see Clarifications, Session 2026-12-30.

---

### User Story 2 - Closing normally and crashing end in the same song state (Priority: P1)

Whether the studio closes normally or the process dies at the same point, after reopening (and the person's Recover
for the crash) the song has the same head, the same notes in the same order and the same pending queues (proposals
waiting for review, requests waiting for a decision, queued work).

**Why this priority**: Testing each path alone cannot show that a crash loses nothing a normal close would keep.

**Independent Test**: Run the same song life to each stage twice; end one run with a graceful close and kill the
other; reopen both (recover the killed one) and compare head, note sequence and pending queues. Planted fault: a
comparison of one path only is reported inadequate by the test.

**Acceptance Scenarios**:

1. **Given** the same stage reached twice, **When** one run closes normally and the other is killed and recovered,
   **Then** head revision, note sequence and pending queues are equal.
2. **Given** a planted difference (one pending proposal removed in one run), **When** compared, **Then** the test
   reports the mismatch (the comparison is not vacuous).

---

### User Story 3 - The notes themselves are checked after reopen (Priority: P1)

After reopening, the song's notes are read back and compared one by one with the notes the process had acknowledged,
using a reader separate from the code that stored them. A matching head id or an existing manifest alone is not
accepted as proof.

**Why this priority**: An id or manifest can match while the stored notes differ.

**Independent Test**: Before the kill the child writes its acknowledged note list; after reopen the test decodes the
head version with its own reader and compares the lists note by note. Planted fault: one changed pitch in the stored
song with the head id unchanged must be detected.

**Acceptance Scenarios**:

1. **Given** an acknowledged song, **When** reopened, **Then** the independently read note list equals the
   acknowledged one in order (track, start, pitch, duration, velocity).
2. **Given** a stored song whose note differs while the head id is equal, **When** compared, **Then** the test fails.

### Edge Cases

- A request that was sent and has no answer when the song ends: after a normal close the attempt can still be marked dispatched; Recover then marks
  it uncertain, as after a kill. It is never sent again by itself.
- Stages before any request exists: the queues are empty in both endings.
- Undo and an edit after it: the undo and redo depth are compared too.
- Graceful close refused (read-only opener): not part of the comparison.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001** to **FR-004**: withdrawn with AC-1 (Clarifications, Session 2026-12-30).
- **FR-005**: The end-to-end check MUST run every MG-356 stage in both endings (normal close; process death), open both files the same way (scan, then
  the person's Recover where the scan asks for attention or a request is still marked dispatched) and require equal head sequence, content hash,
  note rows, undo and redo depth, and queues (waiting proposals, requests that need a decision, tasks) by count and by role, scope and status.
  Ids, times, session status wording and stored events are not compared.
- **FR-006**: The end-to-end check MUST read the note sequence after reopen with a reader independent of the storing
  code and compare it note by note with the sequence the process acknowledged before it ended.
- **FR-007**: Each check MUST include a planted case that it rejects (one ending only; a waiting proposal gone; a changed
  note under an unchanged head id).
- **FR-008**: Reopening MUST still send nothing (MG-356 kept); tests make no provider call and spend nothing.

### Key Entities

- **Note row**: (track id, start, duration, pitch, velocity, note id, locked) of one note of the head version.
- **Queues**: waiting proposals, requests that need a decision (with the choices they offer) and tasks, each by role, scope and status.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: withdrawn with AC-1.
- **SC-002**: For all 8 stages, both endings give equal head, note rows, undo and redo depth, and queues; a stage without a READY line fails.
- **SC-003**: The independent note comparison detects 100% of planted single-note changes.
- **SC-004**: Every planted case is rejected; the existing MG-356 check passes unchanged.

## Assumptions

- The independent reader decodes the stored version content directly, not through the workspace service's score API.

## Notes

- Size: test work only, about 1.5 h.
