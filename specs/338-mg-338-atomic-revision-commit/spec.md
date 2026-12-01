# Feature Specification: MG-338 Atomic revision commit

**Feature Branch**: `worktree-agent-a1c82768e324ac8e8` (spec directory `338-mg-338-atomic-revision-commit`)

**Created**: 2026-11-30

**Status**: Draft

**Input**: User description: "MG-338 Atomic revision commit: Write score, plan, locks, decision, branch head and event atomically. Define prioritized user journeys, functional and nonfunctional requirements, non-goals, error states, data ownership and acceptance: Fault injection at each statement yields all-or-nothing state. Preserve existing functionality and approved Round 3 decisions."

**Design basis**: autocreator.md section 5 "Commit protocol and recovery" item 3 (commit score, plan/detachment, revision
graph node, decision, branch head and event in one transaction; publish after commit); ADR R3-0001 "Commit path";
MG-322 compare-and-commit service; MG-323 adapter; MG-337 statement hook. Lead direction: an injectable fault point in
the store adapter and a test that fails each statement in turn, verified by an independent Python sqlite3 oracle.

## Clarifications

### Session 2026-11-30

Autonomous run: documented reversible defaults under the owner's standing instruction, not owner approvals. No owner
blocker identified.

- Q: Which decisions can accompany a version commit, and which may name a proposal? → A: Any of approve, revise,
  promote, restore, merge, lock and detach_plan may accompany a commit; only approve may name a proposal (it moves the
  proposal from pending to approved). A rejection creates no version, so it is not part of this commit path (recorded by
  the later review features).
- Q: Is a decision mandatory for an approval-kind commit? → A: No; existing approval commits without a decision keep
  working (FR-009). A decision naming a proposal requires kind approval or merge.
- Q: How is "each statement" enumerated? → A: A clean run with an observing hook counts the N statements of the
  approval transaction (after BEGIN IMMEDIATE, including the final COMMIT); the matrix then runs k = 1..N for both
  timings, each on a fresh identical workspace.
- Q: How are "before" and "after" states compared independently? → A: The oracle hashes, per table, every row in a
  canonical order excluding adapter-written timestamps (`*_at`) and `durability.verified` events (random ids, written
  at open, identical modes); the fixture uses a deterministic id generator and clock so all workspaces are comparable.
- Q: What does the caller see for an after-timed fault at COMMIT? → A: An error (`ws.store.io`), so the save status is
  failed although the file holds the new version; recovery (MG-34x) re-reads the head. This is the conservative
  direction: never "saved" without proof, never a partial state.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Approving a proposal is all or nothing (Priority: P1)

A musician approves an agent's proposed change. The new version of the song (notes, attached plan, lock state,
constraints), the record of the musician's decision, the proposal's status, the branch head and the history event
appear together, or - if anything goes wrong while saving - none of them do and the song is exactly as before.

**Why this priority**: A half-saved approval (decision recorded but no new version, or new version without the decision,
or a head pointing at a missing version) corrupts the history the musician relies on.

**Independent Test**: Fail each storage step of one approval in turn and inspect every resulting file with an
independent reader: each must equal either the state before the approval or the state after it.

**Acceptance Scenarios**:

1. **Given** a pending proposal and the current version token, **When** the musician approves it, **Then** one new
   version, one approval decision linking the base and resulting version and the proposal, the proposal marked approved,
   the moved branch head and one event are all visible together.
2. **Given** the same approval, **When** any single storage step fails (before or after the step runs), **Then** the
   stored workspace equals the pre-approval state byte-for-byte in content, the caller receives the error, and nothing
   is reported as saved.
3. **Given** a failure injected after the final commit step already reached the file, **When** the result is reported,
   **Then** the file equals the post-approval state and the caller is told the outcome failed (conservative), never a
   partial state.

---

### User Story 2 - Decisions travel with every recorded choice (Priority: P1)

Every approval, merge, lock change, restore or plan detachment that the person commits can carry a decision record
(kind, rationale, optional proposal) that is stored in the same atomic unit as the version it produced.

**Why this priority**: The decision trail is part of the durable history (section 5 "decisions"), not a log written
afterwards.

**Independent Test**: Commit with and without a decision; verify the decision exists only with its version and that
an approval of a proposal that is not pending is refused with nothing stored.

**Acceptance Scenarios**:

1. **Given** a commit carrying a decision, **When** it succeeds, **Then** the decision names the base version, the
   resulting version and the actor.
2. **Given** an approval of a proposal that is already approved, rejected, stale or superseded, **When** committed,
   **Then** it is refused (`ws.service.proposal`) and nothing changes.
3. **Given** an agent caller, **When** it tries to attach an approve decision, **Then** it is refused (only the person
   approves).

### Edge Cases

- Proposal does not exist: refused, nothing stored.
- Decision rationale longer than 2000 bytes: refused before any write.
- Stale base token: refused as today (compare-and-commit), nothing stored.
- Blob already present (deduplicated content): the step list differs, but the all-or-nothing rule still holds.
- Fault at the very first statement after the transaction began and at the final commit statement.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: A commit MUST write, in one storage transaction: all new content blobs of the version (score, plan when
  attached or detached, constraints, locks, envelope), the version record with its parents, the branch head move, the
  optional decision record, the optional proposal status change and the commit event.
- **FR-002**: A change request MAY carry a decision (kind approve, revise, promote, restore, merge, lock or detach_plan;
  optional proposal id; rationale up to 2000 bytes; reject is refused on this path with `ws.service.decision`). The decision MUST record the base version, the
  resulting version and the caller label.
- **FR-003**: Only an approve decision may name a proposal, and only on an approval or merge commit
  (`ws.service.decision` otherwise). The proposal MUST be pending inside the same transaction and MUST move to approved
  in that transaction; otherwise the commit is refused with `ws.service.proposal` and nothing is stored.
- **FR-004**: Only the person may commit approve, promote or lock decisions; agents are refused with
  `ws.service.not_permitted`.
- **FR-005**: The commit result MUST name the decision id when a decision was stored; the commit event payload MUST
  name it as well.
- **FR-006**: The storage port MUST provide sessions, tasks, candidates, proposals and decisions records (insert and
  read; conditional proposal status change), in the reference memory store and the database adapter, with identical
  semantics.
- **FR-007**: The adapter's test-only fault point MUST be able to fail any statement of a write transaction either
  before it executes or after it executed (the statement's effect is then inside the transaction but the caller sees an
  error).
- **FR-008**: For every statement k of an approval commit and both fault timings, the resulting stored workspace MUST
  equal either the complete pre-commit or the complete post-commit state, as judged by an independent reader; only an
  after-timed fault at the final commit statement may leave the post-commit state, and then the caller MUST receive an
  error.
- **FR-009**: Existing commits without a decision MUST behave exactly as before (MG-322 tests unchanged).
- **FR-010**: Compare-and-commit, lock checks and agent restrictions of MG-322 MUST run before any write of the same
  transaction; a decision never bypasses a stale token or a lock violation.
- **FR-011**: Decision records MUST hold only ids, kinds, the actor label and the person's rationale text (no
  credentials, paths or provider payloads); this feature performs no network access.

### Key Entities

- **Decision**: id, kind, optional proposal, base version, resulting version, actor label, rationale, time.
- **Proposal**: id, candidate, status (pending, approved, rejected, stale, superseded), times.
- **Candidate / Task / Session**: existing schema rows that a proposal depends on (no schema change).
- **Fault plan (test)**: statement index k, timing (before/after), simulated error.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: For an approval of N storage steps, 2N fault cases plus one clean case are run; 100% of resulting files
  equal the before or the after state; 0 partial states.
- **SC-002**: 100% of before-timed faults leave the before state and report failure; 100% of runs that report success
  are in the after state.
- **SC-003**: Integrity and referential checks pass on 100% of the resulting files.
- **SC-004**: All existing workspace tests pass.

## Assumptions

- No schema migration is needed: sessions, tasks, candidates, proposals and decisions tables exist (MG-319).
- Process-level evidence only (statement faults inside one process); power-cut behaviour is not claimed (S551, S552).
- The fault matrix uses deterministic identifiers and clock so that independent files can be compared by content;
  timestamps written by the adapter itself and the random-id durability rows are excluded from the comparison.
- The independent oracle is Python's own sqlite3 module (a different SQLite build than Qt's), test-time only.
- No user interface surface; the approval UI is later work (MG-447 onward) and calls this commit path.

## Non-goals

- Creating candidates from provider responses (MG-339), request intents (MG-340), uncertainty handling (MG-341).
- Rebase or conflict preview for overlapping approvals (later features).
