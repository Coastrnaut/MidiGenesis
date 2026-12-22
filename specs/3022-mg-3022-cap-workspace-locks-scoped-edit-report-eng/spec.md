# Feature Specification: Report of a scoped edit: intended and actual changed notes (MG-3022)

**Feature Branch**: `feat/spec-ahead-2`

**Created**: 2026-12-22

**Status**: Draft

**Input**: Ledger MG-3022: "New capability workspace-locks: scoped-edit-report. Report shows intended and actual changed notes; prior score kept on refusal; planted run where it does not hold (test must reject)." One acceptance sentence (AC-1, source row CX012-0061).

## Clarifications

### Session 2026-12-22

Decided with documented defaults under the standing rule for autonomous work (no owner question).

- Q: From what are the intended notes taken? → A: From the edit itself: the notes that differ between the version it was made on and the version it proposes, inside its declared scope; the notes that differ outside the scope are the outside-scope notes (FR-001, FR-003).
- Q: What does "agree" compare? → A: The two sets of note ids; a note in both lists agrees even if a field differs from what was proposed (the commit stores exactly the proposed content, so this cannot differ on success) (FR-001).
- Q: Is the report stored with the version? → A: No. It is returned to the caller with the commit result and is never stored, so stored projects and records are unchanged (FR-004).
- Q: Do the existing acceptance functions change their results? → A: No. Reporting variants sit beside them and call them; callers that do not ask for a report see no change (FR-004, FR-005).
- Q: When are "before" and "after" read? → A: In the same call, right before and right after the one commit attempt, through the same workspace service (FR-002, FR-003).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - See what a scoped edit meant to change and what it did change (Priority: P1)

The musician asks for bars 5 to 8 of the bass to be written again and accepts one of the offered versions. A scoped edit says
which notes it touches (some tracks, a bar range). After accepting, the musician gets a report: the notes the edit intended to
change (removed, added and altered inside its scope) and the notes that actually changed in the song. When the two lists agree,
the edit did what it said.

**Why this priority**: The first half of the acceptance sentence.

**Independent Test**: Accept a planted scoped proposal that rewrites the bass in bars 5 to 8; the report lists the same note ids
as intended and as actual. A planted report whose actual list leaves out one changed note is rejected by the oracle.

**Acceptance Scenarios**:

1. **Given** a scoped edit that is committed, **When** its report is read, **Then** it lists the intended notes (by id, split into added, removed and altered) and the actual changed notes of the song, and says whether they agree.
2. **Given** a committed scoped edit, **When** the song's version before and after are compared, **Then** the actual list equals exactly the notes that differ between them.

---

### User Story 2 - Know the song was left as it was when the edit is refused (Priority: P1)

The song moved on, or the edit would have touched a locked note or a note outside its scope, and the edit is refused. The report
says why (the refusal), names the notes outside the scope it tried to change (when that was the reason), lists no actual changes,
and shows that the song is exactly as before: the same head version and the same content hash.

**Why this priority**: The second half of the acceptance sentence.

**Independent Test**: A planted scoped edit that also changes one pad note outside its bars: refused, the pad note named, the
head version and content hash before and after equal, actual list empty. A planted report that claims the prior score was kept
while the head moved is rejected.

**Acceptance Scenarios**:

1. **Given** a scoped edit refused because a note outside its scope would change, **When** its report is read, **Then** it names the refusal and those notes, its actual list is empty, and head version and content hash are unchanged.
2. **Given** a scoped edit refused as stale (the song moved) or because of a lock, **When** its report is read, **Then** the refusal is named, the actual list is empty and the prior score is shown kept.

### Edge Cases

- An edit whose scope holds no change (it would change nothing): committed or refused exactly as today; the report says intended 0, actual 0.
- More than 20 notes in a list: the first 20 by id and the count of the rest, as the existing refusal messages.
- The report itself stores nothing and never retries, rebases or merges the edit.
- A refusal before the head could be read (the song cannot be opened): the report carries the error and says the prior score could not be checked; it never claims it was kept.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001** (AC-1): Every scoped edit accepted through the workspace's commit path MUST yield a report with the intended changed notes (inside its declared scope, by id, split into added, removed and altered), the actual changed notes of the song, and whether they agree. Every note list is in ascending note id order.
- **FR-002** (AC-1): The actual changed notes MUST be measured from the stored head before the edit and the stored head after it; on refusal the list is empty.
- **FR-003** (AC-1): On any refusal (outside scope, stale, lock, or a proposal that is unknown, rejected or no longer pending) the report MUST give the refusal code and message, the notes outside the scope the edit tried to change (when that is the reason), and the head version and content hash read before and after the attempt, with "prior score kept" true only when both are equal.
- **FR-004**: The commit path, its refusal codes and its rules (stale revision, locks, declared scope) MUST stay exactly as they are; the report only describes what happened.
- **FR-005**: The report MUST be available to every caller of scoped acceptance through reporting variants of the acceptance calls, which leave the existing calls and their results unchanged and store nothing; the develop-idea panel of the studio window shows it (a split for the studio window slot).

### Key Entities

- **Scoped edit report**: committed or refused, refusal, intended notes (added, removed, altered), actual notes, outside-scope notes, head before and after (version and hash), prior score kept.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: For a planted committed scoped edit, intended and actual lists are equal and equal the notes that differ between the two stored versions (test `backlog.mg_3022.ac01_intended_and_actual`).
- **SC-002**: For three planted refusals (outside scope, stale, locked), the actual list is empty and the head version and hash are unchanged in 3 of 3 (test `backlog.mg_3022.ac01_prior_score_kept_on_refusal`).
- **SC-003**: Planted false reports (an actual list missing a changed note; "prior score kept" with a moved head) are rejected by the oracle in 2 of 2 (test `backlog.mg_3022.ac01_planted_report_rejected`).

## Assumptions

- A scoped edit is one whose change declares its scope (tracks and a bar range); scoped regeneration proposals are the current source of them.
- "Altered" means the same note id with any field changed, including a move.
