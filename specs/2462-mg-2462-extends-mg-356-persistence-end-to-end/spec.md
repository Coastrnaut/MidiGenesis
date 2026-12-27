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

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A retried request shows one candidate, not two (Priority: P1)

A request to a role was left uncertain (the program stopped after sending). The musician chooses Retry. If both the
original attempt and the retry deliver a result for the same request, the candidate list for that task shows the
result once, so the musician never reviews or pays attention to the same request twice. The second delivery is kept
on record but marked as a repeat of the first.

**Why this priority**: Without it a retry after an uncertain send can show duplicate candidates and invite a second
approval of the same request.

**Independent Test**: Store a candidate from attempt A, then from attempt B that retries A (same request), with a
different result; the list for the task shows one entry, names the repeat, and the stored records of both remain.
Planted fault: the MG-356-as-passed list (one entry per stored result) shows two and fails the test.

**Acceptance Scenarios**:

1. **Given** attempt B retries attempt A of the same request, **When** both deliver results, **Then** the candidate
   list shows exactly one entry for that request and reports one repeat.
2. **Given** two different requests of the same task, **When** both deliver, **Then** both are listed (no false merge).
3. **Given** candidates stored before this feature (no request key), **When** listed, **Then** they are listed exactly
   as before.

---

### User Story 2 - Closing normally and crashing end in the same song state (Priority: P1)

Whether the studio closes normally or the process dies at the same point, after reopening (and the person's Recover
for the crash) the song has the same head, the same notes in the same order and the same pending queues (proposals
waiting for review, requests waiting for a decision, queued work).

**Why this priority**: Testing each path alone cannot show that a crash loses nothing a normal close would keep.

**Independent Test**: Run the same song life to each stage twice; end one run with a graceful close and kill the
other; reopen both (recover the killed one) and compare head, note sequence and pending queues. Planted fault: a
comparison of one path only (MG-356 as passed) is reported inadequate by the test.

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

- A retry chain of more than two attempts: all share the first attempt's key; one entry is listed.
- A retry that delivers the identical result: already deduplicated by MG-363 (same base and result); still one entry.
- A candidate with a request key whose journal entry is missing: listed on its own, never merged by guess.
- Stages before any candidate exists: the candidate list is empty in both paths.
- Graceful close refused (read-only opener): not part of the comparison; reported as not comparable.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The idempotency key of a delivered result MUST be the first attempt of its retry chain, found by following
  the retry links the request journal already stores; nothing new is stored. The walk stops after 64 links; a longer or broken chain makes the
  result its own key (never merged by guess).
- **FR-002**: The candidate list (the request journal's list of results waiting for review) MUST show one entry per
  idempotency key (the first stored), and report how many later deliveries of the same key were folded into it.
- **FR-003**: Folded deliveries MUST stay stored and loadable by record hash; nothing is deleted; the candidate list
  offers only the listed (first stored) entry for review and approval.
- **FR-004**: Results whose attempt has no journal entry (stored before the journal, or not from a request) MUST be listed
  one entry each, as before; stored records keep their exact bytes and hashes and no stored field is added.
- **FR-005**: The end-to-end check MUST run every MG-356 stage in both endings (graceful close; process death followed by
  the person's Recover) and require equal head revision, note sequence and pending queues (pending proposals, pending
  request decisions, queued tasks). Session status wording and stored events are not compared: a graceful close and a Recover may
  record the session's end differently, and opening a store may append events (as MG-356 already excludes them).
- **FR-006**: The end-to-end check MUST read the note sequence after reopen with a reader independent of the storing
  code and compare it note by note with the sequence the process acknowledged before it ended.
- **FR-007**: Each check MUST include a planted case that it rejects (two-key fold missing; one ending only; a changed
  note under an unchanged head id).
- **FR-008**: Reopening MUST still send nothing (MG-356 kept); tests make no provider call and spend nothing.

### Key Entities

- **Idempotency key**: the id of the first attempt of a retry chain (each retry's stored link to the attempt it retries, followed to the first).
- **Folded delivery**: a stored candidate whose key already has a listed candidate.
- **Note sequence**: the ordered list of (track, start, pitch, duration, velocity) of the head version.
- **Pending queues**: pending proposals, pending request decisions and queued tasks.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: For every retry chain in the test, the candidate list holds exactly one entry; for distinct requests,
  one entry each (0 false merges).
- **SC-002**: For all 8 stages, both endings give equal head, note sequence and pending queues.
- **SC-003**: The independent note comparison detects 100% of planted single-note changes.
- **SC-004**: Every planted case is rejected; existing MG-356 and MG-363 checks pass unchanged.

## Assumptions

- The retry chain is read from the request journal (MG-340/341): each retry names the attempt it retries. Results land
  through the journal's receipt (MG-339), which links each stored result to its attempt; that link gives the key.
- The independent reader decodes the stored version content directly, not through the workspace service's score API.

## Notes

- Size: about 3 h (AC-1 ~1.5 h, AC-2/AC-3 test work ~1.5 h). Proposed split if it runs over: MG-2462 part 1 (AC-1
  candidate dedup) and part 2 (AC-2/AC-3 end-to-end comparisons).
