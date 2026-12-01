# Feature Specification: MG-339 Durable proposal receipt

**Feature Branch**: `worktree-agent-a1c82768e324ac8e8` (spec directory `339-mg-339-durable-proposal-receipt`)

**Created**: 2026-11-30

**Status**: Draft

**Input**: User description: "MG-339 Durable proposal receipt: Persist validated structured candidate and provenance before marking result available. Define prioritized user journeys, functional and nonfunctional requirements, non-goals, error states, data ownership and acceptance: Crash immediately after receipt and after commit restores exact candidate or marks uncommitted response uncertain. Preserve existing functionality and approved Round 3 decisions."

**Design basis**: autocreator.md section 5 "Commit protocol and recovery" item 2 (validate the complete response and
musical patch, compute candidate, provenance and evaluation; commit candidate, task outcome, usage and event atomically
before showing it available; musical result mandatory, raw response optional; incomplete or uncommitted results are
never claimed saved but exposed as uncertain); MG-338 storage records; lead direction: child process killed with
TerminateProcess at precise points.

## Clarifications

### Session 2026-11-30

Autonomous run: documented reversible defaults under the owner's standing instruction, not owner approvals. No owner
blocker identified.

- Q: What exactly is the stored "structured candidate"? → A: The complete proposed version of the song (the MG-320
  revision envelope: score, plan state, constraints, locks) plus a small candidate document naming its envelope hash
  and base version; the candidate's result hash is the candidate document's hash. Restoring "exactly" means the
  envelope hash and provenance read back are identical.
- Q: When does recovery run and what may it change? → A: When the caller opens the journal on a workspace (once per
  session, explicit call); it only moves dispatched attempts that have no candidate to uncertain (task uncertain) and
  appends one event per attempt; it never dispatches, retries or deletes.
- Q: What does a failed validation store? → A: Nothing by default; the caller may record the attempt as failed with a
  short diagnostic code (no response body) through a separate journal call, which is the "safe diagnostic" of
  section 5 item 2.
- Q: How are the crash points made precise? → A: The child process prints a marker line (with the hashes it computed)
  at the point and then blocks reading standard input; the parent waits for the marker and calls QProcess::kill, which
  is TerminateProcess on Windows, so the child cannot run any further code (no destructors, no flush).
- Q: Is usage mandatory in a receipt? → A: No; unknown usage is stored as unknown (usage_known = 0), never guessed.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - An AI result is kept before it is shown (Priority: P1)

A musician asks a role (Claude, local Qwen or a native algorithm) for a proposal. When the result arrives it is checked,
and the complete proposed version of the song, its provenance (which role, provider profile, model label, seed) and its
evaluation are stored as one unit before the musician is told a proposal is ready. If the app is killed right after
that point, reopening the song shows the very same proposal, ready to audition and approve.

**Why this priority**: Costly AI work must not be lost to a crash, and the musician must never be shown a proposal that
is not saved.

**Independent Test**: In a separate process, record a result and kill the process immediately after the store reported
success; reopen and compare the stored proposal with the one the killed process reported, bit for bit.

**Acceptance Scenarios**:

1. **Given** a dispatched request whose response passed validation, **When** the receipt is committed, **Then** the
   candidate (complete proposed version), provenance, metrics, a pending proposal, the attempt outcome (completed,
   usage), the task status (waiting for review) and an event are all stored together, and only then is the proposal
   reported available.
2. **Given** a process killed immediately after the receipt commit returned, **When** the workspace is reopened,
   **Then** the proposal is listed as available and its content hash equals the one reported before the kill.
3. **Given** a receipt that fails to commit, **When** the failure is reported, **Then** no candidate or proposal exists
   and the result is not reported available.

---

### User Story 2 - A result lost in a crash is marked uncertain, not invented (Priority: P1)

If the app is killed after the response arrived but before it was stored, reopening the song shows that request as
"uncertain": the response may have been produced (and billed) but nothing was saved. Nothing is resent automatically.

**Why this priority**: Honest state after a crash; prevents duplicate charges and phantom proposals.

**Independent Test**: Kill the child process after the response was validated in memory but before the commit; reopen
and run recovery.

**Acceptance Scenarios**:

1. **Given** a request that was dispatched and whose process was killed before the receipt commit, **When** recovery
   runs on reopen, **Then** the attempt and its task are marked uncertain with an event, no candidate exists, and no
   request is sent.
2. **Given** recovery has already marked an attempt uncertain, **When** recovery runs again, **Then** nothing changes
   (idempotent).

### Edge Cases

- Receipt for an attempt that is not dispatched (never sent, already completed, uncertain, failed, cancelled): refused.
- Receipt whose proposed version fails validation (invalid envelope, lock violation against its base): refused before
  any write (`ws.journal.invalid`); the caller may record the attempt as failed with a diagnostic code, never as a
  candidate.
- Provenance longer than 4000 bytes or metrics longer than 64 KiB: refused before any write.
- Raw provider response: not stored by default; stored only as a blob when the caller explicitly passes it (opted-in
  encrypted transcripts are MG-37x/MG-49x and out of scope).
- Duplicate receipt for the same attempt: refused (the attempt is no longer dispatched).

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Recording a receipt MUST validate the proposed version (envelope invariants and lock rules against the
  task's base version) and bounded provenance/metrics before opening a write transaction.
- **FR-002**: In ONE storage transaction the receipt MUST store: all component blobs of the proposed version, a candidate
  document blob (schema, envelope hash, base version), an optional patch blob, the candidate row (task, attempt, base
  version, result hash, validation, metrics, provenance), a pending proposal, the attempt outcome (state completed,
  usage known or unknown, optional response hash) and the task status waiting_review, plus a `candidate.received` event.
- **FR-003**: The receipt result (candidate id, proposal id, candidate hash) MUST be returned only after the commit
  succeeded; any failure returns an error and leaves nothing visible.
- **FR-004**: Only attempts in state dispatched MAY receive a receipt; others are refused with `ws.journal.state`.
- **FR-005**: Recovery MUST mark every dispatched attempt without a candidate as uncertain (and its task uncertain) in
  one transaction with an `attempt.uncertain` event; it MUST be idempotent and MUST NOT send anything.
- **FR-006**: The stored candidate MUST be restorable exactly: reading it back yields the same proposed version (same
  envelope hash) and the same provenance text.
- **FR-007**: The storage port MUST provide attempt records (insert, read, list by task or state, compare-and-set state
  transition with outcome) in both the memory and the SQLite store.
- **FR-008**: The journal MUST be Qt-free and network-free; dispatching requests is outside this feature.
- **FR-010**: The journal MUST offer a failure outcome for a dispatched attempt (state failed, diagnostic code of at
  most 64 characters in the event, no response body, usage known or unknown) in one transaction with its task status
  failed.
- **FR-009**: Records MUST NOT contain credentials, keys, account e-mail or local paths; provenance holds opaque
  profile ids and labels only.

### Key Entities

- **Attempt**: id, task, dispatch state (intent, dispatched, completed, failed, uncertain, cancelled), reserved budget,
  usage (known flag, input/output tokens, cost), optional response hash, times.
- **Candidate document**: `mg.candidate/1` JSON naming the envelope hash and base version.
- **Receipt**: candidate id, proposal id, candidate hash, envelope hash, event id.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: In 100% of kill-after-commit runs the reopened workspace holds the proposal with exactly the reported
  hash.
- **SC-002**: In 100% of kill-before-commit runs the reopened workspace holds no candidate and recovery marks the
  attempt uncertain; 0 requests are sent by recovery.
- **SC-003**: 0 receipts are reported available without a committed candidate (fault before COMMIT leaves none).
- **SC-004**: Existing workspace tests pass.

## Assumptions

- Crash simulation: a child process prints a marker at the exact point and waits; the parent kills it with
  `TerminateProcess` (QProcess::kill on Windows). This is a process kill, not a power cut (S551, S552).
- No migration: attempts, candidates and proposals exist in schema 0001.
- Provider dispatch, request intent and budget reservation are MG-340; the user-facing retry choice is MG-341. Tests
  create dispatched attempts directly through the storage port.
- No user interface in this feature; the composer workspace (MG-447 onward) lists available proposals from the store.

## Non-goals

- Network calls, provider adapters, transcripts.
- Approval of a candidate (MG-338 commit path) and comparison/audition (MG-497 onward).
