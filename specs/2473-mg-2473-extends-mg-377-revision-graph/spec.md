# Feature Specification: MG-2473 Revision graph residuals: merge-base ambiguity, audition version, restart

**Feature Branch**: `feat/spec-ahead-4`
**Created**: 2026-12-22
**Status**: Draft
**Input**: Rule-8 addition to the passed MG-377 (source R8-200, CX013-0172, R-IDEA-41642; full review adds AC-3 from
R-IDEA-6178). AC-1: the nearest-common-ancestor test has a single expected base and no ambiguity control. AC-2: the
graph is immutable; an audition-triggered version and complete reconstruction remain unproven. AC-3: the task DAG
(MG-358) and the session restart rule (MG-359) are not part of MG-377.

## Context

MG-377 made the song's history a graph of unchangeable versions and chose, for two versions with several equally near
common ancestors (criss-cross merges), the one saved last. Its test only ever had one possible answer, so nothing showed
that the rule decides between real rivals. Nor did any test show that a version made from an auditioned take comp
(MG-1611 take comping: accept only after the exact comp was heard) lands in the graph like any other and that every
version, that one included, can be rebuilt in full. Finally, the plan of tasks and the restart rule of a composing
session refer to versions, but no test ties them to the graph. These are three proofs over passed behaviour.

## Clarifications

### Session 2026-12-22

- Q: What does "rebuilt completely and matches its recorded fingerprints" mean? → A: the MG-377 full check with
  content: every stored version is decoded again with all the content it refers to and each recomputed fingerprint
  equals the one recorded; any difference is a finding naming that version.
- Q: Which running tasks does the restart test hold? → A: two: one with a recorded send intent (expected uncertain) and
  one without (expected interrupted), so both branches of the restart rule are shown.
- Q: How is the comp auditioned in the test? → A: through the shared transport as the MG-1611 take-comp test does, with
  no audio device (the transport plays offline); accept is refused before the audition and allowed after it.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A merge base is chosen the same way every time (Priority: P1)

**Why this priority**: a merge from the wrong base silently drops or duplicates notes.

**Independent Test**: backlog.mg2473.ac01 on hand-built histories.

**Acceptance Scenarios**:

1. **Given** a criss-cross history where two versions are both nearest common ancestors of two branch heads, **When**
   the merge base is asked for, **Then** the answer is the one saved later, both rivals are listed by the test's own
   reading of the history, and asking with the heads swapped gives the same answer.
2. **Given** a history with exactly one nearest common ancestor (the control), **When** asked, **Then** that one.
3. **Given** a planted rule that picks the earlier rival, **When** the test runs, **Then** it reports a failure.

### User Story 2 - An auditioned comp becomes an ordinary, rebuildable version (Priority: P1)

**Why this priority**: the musician's accepted comp must be as safe as any edit.

**Independent Test**: backlog.mg2473.ac02 on an in-memory song.

**Acceptance Scenarios**:

1. **Given** a song with 3 versions on main, draft takes on their own branches, and a take comp onto main that was
   auditioned and accepted, **When** the history is read,
   **Then** there is exactly one new version, its first parent is the head the comp started from, the three earlier
   versions are unchanged, and the full check (structure and content) finds nothing.
2. **Given** that history, **When** every version is rebuilt from what is stored, **Then** each rebuilt version matches
   its recorded fingerprints.
3. **Given** a planted change to the stored content of an earlier version, **When** the full check runs, **Then** it
   names that version.

### User Story 3 - A session's plan and its restart agree with the history (Priority: P2)

**Why this priority**: after a crash the musician resumes from versions that must exist.

**Independent Test**: backlog.mg2473.ac03 on an in-memory workspace.

**Acceptance Scenarios**:

1. **Given** a composing session whose plan has tasks based on versions of the song and two tasks running (one with a
   recorded send intent, one without), **When** the
   session is recovered after a restart, **Then** the restart rule marks the first uncertain and the second interrupted, the history is unchanged, and every task's base version is a version in it.
2. **Given** a planted task whose base version is not in the history, **When** the test reads it, **Then** it reports a
   failure.

### Edge Cases

- Rivals saved in the same order but read with swapped arguments: same answer.
- Two heads with no common ancestor: no merge base (MG-377, unchanged).
- A comp equal to the head it started from: refused (no version), the history unchanged (already proven by the MG-1611
  test, which stays in the regression set).
- Recovery on a read-only workspace: reports what it would record, writes nothing; the history unchanged (already
  proven by the MG-359 test, in the regression set).

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: For two versions with several nearest common ancestors the merge base MUST be the one saved last, the
  same for either argument order.
- **FR-002**: A test MUST include a history with real rivals, a one-answer control and a planted earlier-rival rule.
- **FR-003**: Accepting an auditioned take comp MUST add exactly one version whose first parent is the comp's start
  head and MUST leave every earlier version unchanged.
- **FR-004**: Every version, the comp version included, MUST rebuild completely from storage and match its recorded
  fingerprints; the full check MUST name a version whose stored content was changed.
- **FR-005**: After a session restart, the restart rule MUST mark running tasks, the history MUST be unchanged, and
  each task's base version MUST be in the history.
- **FR-006**: No product behaviour changes; stored projects replay unchanged; no provider calls: the test program builds no
  provider and the session service holds none, so the count of provider calls is 0 by construction.

### Key Entities

- **Version**, **merge base**, **rival** (a common ancestor of the two versions that is not an ancestor of another common ancestor; when
  there are two or more, the merge base is ambiguous and the MG-377 rule decides), **take comp**, **task** (with
  a base version), **session**.

## Success Criteria *(mandatory)*

- **SC-001**: all 8 acceptance scenarios pass (3 + 3 + 2); each planted case caught (3 of 3).
- **SC-002**: The full check reports 0 findings on the honest histories.
- **SC-003**: The MG-377, MG-1611 take-comp and MG-359 tests pass unchanged.

## Assumptions

- The three items are test additions over passed behaviour; if a test exposes a defect, the fix is in scope and
  limited to the function under test.
- No metric rows; no GUI part.
