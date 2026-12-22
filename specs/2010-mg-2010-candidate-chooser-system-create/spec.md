# Feature Specification: Re-preview waiting work after an equivalent head move (MG-2010, CAP-0435)

**Feature Branch**: `feat/spec-ahead-7`
**Created**: 2026-12-22
**Status**: Draft
**Input**: Ledger MG-2010 "candidate chooser, system: create". AC-1: re-preview safe work after an equivalent head move; both paths trigger re-preview. Test `backlog.cap_0435.ac01_re_preview_safe_work_after_equivalen`; planted fault: an approvals inbox where the re-preview step is skipped.

## Clarifications

### Session 2026-12-22

Autonomous run: each answer is a reversible lead default, not an owner approval.

- Q: What are "both paths"? → A: The two ways the head returns to the candidate's base content: an undo (or redo) and a restore of that version from history.
- Q: Does building the inbox store anything? → A: No. Building the inbox stays a pure read; it only marks such candidates as "equivalent head". The re-preview is a separate system action that stores; the studio calls it after each inbox refresh (wiring in the studio window split).
- Q: Which content must be identical? → A: The whole stored version content (score, plan or detached plan, constraints and locks), compared by its content hash.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - An undo or restore back to the same song does not strand waiting candidates (Priority: P1)

A candidate waits in the approval inbox, prepared on version V of the song. The person makes an edit and then undoes it, or restores version V from history. The song's content is now exactly what the candidate was prepared on, but its head is a new version, so today the candidate is marked stale and approving it is refused. With this feature, the system sees that the new head is equivalent (same content as the candidate's base) and re-previews the candidate on the new head: it is checked again against the head and offered as an approvable candidate there, with the original kept as history.

**Why this priority**: it is the whole capability.

**Independent Test**: prepare a waiting candidate on V; path 1: edit then undo; path 2: edit then restore V; after each, run the re-preview; in both, the inbox shows an approvable candidate on the current head with the same notes, the original is listed as replaced, and approving works; main changes only by that approval.

**Acceptance Scenarios**:

1. **Given** a waiting candidate on V and a head moved by undo to content equal to V, **When** the re-preview runs, **Then** the candidate is re-checked on the head and an approvable candidate with the same notes waits in its place.
2. **Given** the same with a restore of V, **When** the re-preview runs, **Then** the same result.
3. **Given** a head moved to different content, **When** the re-preview runs, **Then** nothing is re-previewed for that candidate; it stays stale as today (the person may ask for a replacement preview, MG-1454).
4. **Given** a re-preview already done for this candidate and head, **When** it runs again, **Then** nothing new is stored (idempotent).
5. **Given** the planted fault that skips the re-preview, **When** the test runs, **Then** the candidate stays stale on at least one path and the test fails.

### Edge Cases

- Equal score but different constraints or locks: not equivalent; no re-preview (the check covers the whole stored content).
- The re-check finds a problem (for example a lock was added and removed with different ids): the candidate is not offered; the conflict is recorded as today's rebase conflict.
- The workspace is read-only: nothing is stored; the inbox reports that the re-preview could not be saved.
- Candidates of a mock provider stay labelled mock.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: A head is equivalent to a candidate's base when the full stored content of the two versions is identical.
- **FR-002**: For every waiting, undecided, stale candidate whose base is equivalent to its branch head, the re-preview MUST re-check it on the head and store the result as a new candidate of the same task on the head; the original stays as history and is shown as replaced.
- **FR-003**: Both head moves (undo or redo, and restore) MUST lead to the re-preview; building the inbox marks such candidates and stores nothing; the re-preview is a separate system action (see Clarifications).
- **FR-004**: Heads that are not equivalent MUST be left as today (stale, refused on approval).
- **FR-005**: The re-preview is a system action: it makes no decision, approves nothing, calls no provider and never resends a request; only the person approves.
- **FR-006**: Running it twice for the same candidate and head MUST store nothing new.

### Key Entities

- **Re-preview outcome**: original candidate, head version, new candidate or conflict reasons, whether it was stored.

## Success Criteria *(mandatory)*

- **SC-001**: On both paths, 1 approvable candidate on the head per waiting equivalent candidate, with byte-identical notes.
- **SC-002**: 0 re-previews for a non-equivalent head; 0 new records on a repeat run.
- **SC-003**: Main is unchanged until the person approves.

## Assumptions

- Re-preview reuses the existing candidate rebase check (the one that keeps the original as history).
- The studio's inbox refresh calling it is wiring in the studio window slot (split MG-2010 part 2, src/gui).
- About 2 hours. No metric registry rows and nothing the CHART reads.
