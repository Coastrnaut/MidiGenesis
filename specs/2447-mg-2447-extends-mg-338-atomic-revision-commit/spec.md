# Feature Specification: MG-2447 Extends MG-338 Atomic revision commit

**Feature Branch**: `feat/r7-g027-song` (spec directory `2447-mg-2447-extends-mg-338-atomic-revision-commit`)

**Created**: 2026-12-22

**Status**: Draft

**Input**: User description: "MG-2447 (extends passed MG-338 Atomic revision commit; rule-8 addition, source R8-174).
AC-1 (backlog.r8_174.ac01): resolve a lost save acknowledgement from the persisted revision, at the save status.
AC-2 (backlog.r8_174.ac02): all linked components agree with one accepted head or all roll back; relational invariants
beyond the score hash. AC-3 (backlog.r8_174.ac03): reopened component hashes all equal the pre-commit state with no
partial revision. Out of scope: physical power-loss safety."

**Design basis**: MG-338 (passed; `specs/338-mg-338-atomic-revision-commit`, not edited) commits score, plan, locks,
decision, branch head and event in one transaction and, for a fault injected after the final COMMIT already reached the
file, tells the caller the save failed (`ws.store.io`) - the conservative direction. MG-337's save status
("saved" only from a successful commit; a failure is sticky and pauses billable work) is the surface this feature
extends. MG-338's statement hook is the fault vehicle.

## Clarifications

### Session 2026-12-22

Autonomous run: documented reversible defaults under the owner's standing instruction (decisions 311 and 323), not
owner approvals.

- Q: What starts the resolution of a lost acknowledgement - the workspace on its own, or the caller that saw the
  failure? → A: The caller asks for it explicitly with the save's branch, base token and intended envelope hash; the
  workspace never resolves on its own and no surface triggers it automatically in this feature.
- Q: Is the "confirmed by read-back" mark stored in the workspace? → A: No. It lives only in the in-memory save status;
  nothing is written, so the schema and every stored file stay unchanged.
- Q: Which failures may be resolved - only `ws.store.io`, or any sticky save failure? → A: Any sticky failure; the
  read-back is the proof either way, and a failure before the commit simply resolves to "not persisted".
- Q: Does a persisted resolution count as a commit in the save status counters? → A: Yes, it counts as one commit
  (the version was stored); the failure counter is left as it was.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A save whose confirmation was lost is resolved from what is on disk (Priority: P1)

A musician saves (or approves a proposal). The save actually reached the workspace file, but the confirmation was lost
on the way back, so the studio shows "save failed" and pauses paid AI work. The studio then reads the stored version
back. If the stored head is exactly the version this save meant to write, one step after the version the save started
from, the status turns to "saved" with that version and says it was confirmed by reading it back. If the stored head is
still the old version, the status says the save was not stored and stays failed; nothing is sent again on its own. If
the head moved somewhere else, the status says the history diverged and stays failed.

**Why this priority**: Without it a stored save looks lost forever; the person may redo or resend work that is already
saved, and paid work stays paused for no reason.

**Independent Test**: On a real workspace file, fail the save right after its final commit step, then resolve; check the
status, its token and its "confirmed by read-back" mark. Repeat with a failure before the commit (not stored) and with
another writer moving the head first (diverged).

**Acceptance Scenarios**:

1. **Given** a save whose final commit reached the file but whose caller got `ws.store.io`, **When** the save is
   resolved from the stored head, **Then** the status is saved, its token equals the stored head's token, it is marked
   as confirmed by read-back, and billable work may continue.
2. **Given** a save that failed before its commit, **When** it is resolved, **Then** the outcome is "not stored", the
   status stays failed with its original error, billable work stays paused, and no request is resent.
3. **Given** a lost acknowledgement after which another writer moved the head again, **When** it is resolved, **Then**
   the outcome is "diverged" and the status stays failed.
4. **Given** MG-338 behaviour only (no read-back resolution), **When** the same lost acknowledgement occurs, **Then** the
   status stays failed - the planted failure the test catches.

---

### User Story 2 - Every linked record agrees with one head, or none changed (Priority: P1)

After any storage step of an approval fails, the reopened song is either fully the approved version or fully the
version before, across every linked record, not only the notes.

**Why this priority**: A matching score hash does not prove that the decision, proposal, head, event and the revision's
plan, lock and constraint hashes agree.

**Independent Test**: Fail each storage step of one approval in turn (before and after each step) on fresh identical
files; reopen each file and check the relational invariants.

**Acceptance Scenarios**:

1. **Given** any single failed storage step, **When** the file is reopened, **Then** the branch head names an existing
   revision; an approve decision exists exactly when the head moved and then names the base revision, the resulting
   revision and the proposal; the proposal is approved exactly when that decision exists; the head revision's plan,
   lock and constraint hashes match its stored envelope; the version event exists exactly when the new revision exists.

---

### User Story 3 - A failed save leaves the stored song byte-for-byte as before (Priority: P2)

**Why this priority**: The strongest "no partial revision" proof compares every stored component, not a summary.

**Independent Test**: Read every stored component back through the workspace (the workspace identity and schema
version, each branch with its head, every revision with its score, plan, constraint, lock and envelope hashes and its
parents, the stored blob set, every decision, every proposal with its status, the version events and the session, task
and candidate counts), hash it in a fixed order before the approval and after it, and after each failed step compare the
reopened hashes. MG-338's raw-row oracle stays as it is beside this check.

**Acceptance Scenarios**:

1. **Given** a failed step reported as failed with nothing committed, **When** the file is reopened, **Then** every
   component hash equals the pre-approval state.
2. **Given** the one failure after the final commit step, **When** the file is reopened, **Then** every component hash
   equals the post-approval state of a clean run.

### Edge Cases

- Resolving when the status is not failed (clean, pending, saved): no change, outcome "nothing to resolve".
- Resolving with a base token whose revision no longer exists on the branch: diverged, status unchanged.
- The read-back itself fails (store unreadable): the resolution returns that error and the status stays failed.
- The stored head matches the intended envelope but its first parent is not the base (a concurrent writer committed the
  same content elsewhere): diverged.
- A failure after COMMIT is resolved twice: the second call reports "nothing to resolve".

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The workspace MUST offer a resolution of a failed save that reads the branch's stored head and compares
  it with the save's base version token and its intended envelope hash.
- **FR-002**: The outcome MUST be "persisted" only when the stored head's first parent is the base revision and the
  head's envelope hash equals the intended hash; then the save status becomes saved with the head's token, marked as
  confirmed by read-back, and critical persistence is available again.
- **FR-003**: The outcome MUST be "not persisted" when the stored head still equals the base token; the status stays
  failed with its original error.
- **FR-004**: Any other stored head MUST give "diverged"; the status stays failed.
- **FR-005**: Resolution MUST never resend, retry or write anything; it only reads.
- **FR-006**: A status that is not failed MUST be left unchanged ("nothing to resolve"). Resolution runs only when
  the caller asks for it; the "confirmed by read-back" mark is never stored. A persisted resolution counts one commit
  and leaves the failure count unchanged; any sticky failure may be resolved.
- **FR-007**: After a failure at any one storage step of an approval (before or after it), the reopened workspace MUST
  satisfy the relational invariants of User Story 2.
- **FR-008**: After every failure reported with nothing committed, every reopened component hash MUST equal the
  pre-approval state; after the after-COMMIT failure they MUST equal the post-approval state.
- **FR-009**: Existing workspaces, the schema and all goldens MUST stay byte-identical; old projects open unchanged.
- **FR-010**: The resolution logic MUST be part of the Qt-free core; only the file-level tests use the SQLite adapter.

### Key Entities

- **Lost-save query**: branch name, base version token, intended envelope hash.
- **Resolution**: outcome (persisted, not persisted, diverged, nothing to resolve), the stored head token, and whether
  the status changed.
- **Save status (extended)**: the MG-337 status plus a "confirmed by read-back" mark on a saved status.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 100% of lost acknowledgements whose version reached the file end as "saved, confirmed by read-back" with
  the stored head's token (backlog.r8_174.ac01).
- **SC-002**: 0 cases where a not-stored or diverged save is shown as saved, and 0 automatic resends.
- **SC-003**: For every storage step of an approval, both timings: 0 invariant violations on reopen
  (backlog.r8_174.ac02).
- **SC-004**: For every failed step: 0 component hash differences from the expected (pre or post) state
  (backlog.r8_174.ac03).
- **SC-005**: 0 changed bytes in existing workspace fixtures and goldens.

## Assumptions

- The intended envelope hash is known to the caller from the change it submitted (the service computes it the same
  way on commit).
- "Each statement" uses MG-338's enumeration: a clean observing run counts the N statements after BEGIN IMMEDIATE,
  including COMMIT.
- Power loss and hardware durability stay out of scope (MG-337: process-level guarantee only).
- Component hashes leave out times written by the storage layer and the open-time `durability.verified` events, as
  MG-338's oracle does; the fixture uses a deterministic id generator and clock, so ids and times match across runs.
