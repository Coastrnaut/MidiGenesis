# Feature Specification: MG-356 Persistence end-to-end

**Feature Branch**: `worktree-agent-a603427acd7d46769` (spec directory `356-mg-356-persistence-end-to-end`)

**Created**: 2026-12-01

**Status**: Draft

**Input**: User description: "MG-356 Persistence end-to-end: Test crash/restart across prompts, tasks, candidates, approvals, undo and archive roundtrip. Define prioritized user journeys, functional and nonfunctional requirements, non-goals, error states, data ownership and acceptance: Canonical revision and pending queue identical after restart; zero automatic network and no acknowledged lost results in matrix. Preserve existing functionality and approved Round 3 decisions."

**Design basis**: autocreator.md section 5 commit protocol (brief, assignment and intent committed before a request;
validated results committed before display; approvals in one transaction; resume from the committed boundary, no
automatic network on reopen) and the saving/recovery phase MG-337..MG-355 whose pieces this feature exercises together:
request journal (MG-340), crash tests (MG-339), candidates (MG-361), approvals and undo (MG-379), backups (MG-347),
archive export/import (MG-353/354).

## Clarifications

### Session 2026-12-01

Autonomous run: documented reversible defaults under the owner's standing instruction, not owner approvals. No owner
blocker identified.

- Q: What exactly is "the canonical revision"? → A: The main branch head's revision id and its revision token (the
  token used for compare-and-commit), plus every other branch head.
- Q: What is "the pending queue"? → A: Proposals with their status, attempts with their dispatch state and the role
  candidates stored per task; a queue entry that survives must keep its status, nothing may appear or disappear.
- Q: How is "zero automatic network" demonstrated offline? → A: The only request path in the matrix is a stand-in sender
  that appends one line to a log next to the song; reopening, exporting and importing must not add a line, and the
  dispatched attempt must stay `dispatched` (never resent automatically). mg_core has no network code at all.
- Q: How is "acknowledged" determined? → A: The child computes the fingerprint from its own store after every write of
  the stage returned success and prints it before it is killed; nothing after the print can change the file.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Nothing acknowledged is lost when the program dies (Priority: P1)

At any point of a song's life - after writing the brief, after a role request was prepared, after it was sent, after a
result arrived, after a role candidate was stored, after the musician approved it, after an undo, after a manual edit -
the program may be killed. When it starts again, the song shows exactly what had been acknowledged: the same current
version, the same history and undo steps, the same sessions, tasks, requests, proposals, decisions and candidates
waiting for review.

**Why this priority**: This is the promise of the whole saving phase.

**Independent Test**: For each stage, run the song's life in a separate process up to that stage, record what it had
acknowledged, kill it, reopen the song and compare.

**Acceptance Scenarios**:

1. **Given** a process killed right after stage S acknowledged its write, **When** the song is reopened, **Then** the
   canonical revision (id and token), every branch head, the undo/redo depth, sessions (with brief), tasks, attempts,
   proposals, decision count and stored candidates are identical to what the process had acknowledged.

---

### User Story 2 - Reopening never contacts anyone (Priority: P1)

Reopening a song after a crash sends nothing: a request that was in flight stays recorded as dispatched (uncertain) and
is not resent, and no other request is made.

**Independent Test**: Count stand-in requests before the kill, after reopening and after the archive round trip.

**Acceptance Scenarios**:

1. **Given** a request was sent once before the kill, **When** the song is reopened (and exported and imported),
   **Then** exactly one request exists and its attempt is still `dispatched`.

---

### User Story 3 - The restarted song travels intact (Priority: P2)

After every restart the song is exported as a portable archive and imported into a new folder; the imported song has
the same canonical state and pending queue.

### Edge Cases

- Kill before any request: intent recorded, nothing sent.
- Kill after receipt: the candidate and pending proposal survive; no duplicate is created on reopen.
- Undo after approval: the undo step itself survives as a new version.
- Opening a store appends a durability event; import appends restore events: events are outside the comparison by
  design (they are audit, not canonical state).

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: A persistence fingerprint MUST cover: every branch head, the main revision id and token, undo and redo
  depth, sessions (id, status, brief reference), tasks (id, status), attempts (id, dispatch state), proposals (id,
  status), decision count and the stored role candidates of every task.
- **FR-002**: The matrix MUST include at least the stages brief, intent, dispatched, receipt, candidate, approved, undone
  and edited, each killed by process termination after its write was acknowledged.
- **FR-003**: After every kill the reopened fingerprint MUST equal the acknowledged one.
- **FR-004**: Reopening and the archive round trip MUST NOT send any request (stand-in request log unchanged) and MUST
  leave a dispatched attempt dispatched.
- **FR-005**: After every restart, export and import (MG-353/354) MUST reproduce the same fingerprint.
- **FR-007**: The comparison MUST NOT be vacuous: each stage's fingerprint MUST hold the expected counts of sessions,
  tasks, attempts, proposals, candidates and undo depth, and a deliberately changed proposal status MUST change it.
- **FR-006**: The matrix MUST run offline with no provider; the "request" is a stand-in that appends a line to a log.

### Non-goals

- Power-cut or disk-cache validation (MG-351 reports it separately).
- Real providers, real DPAPI, the studio user interface (covered by the studio recovery tests).

### Key Entities

- **Persistence fingerprint**: canonical state and pending queue, as listed in FR-001.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 8 of 8 stages: reopened fingerprint equal to the acknowledged one (0 lost acknowledged results).
- **SC-002**: 0 additional requests after reopening or round trip in all 8 stages.
- **SC-003**: 8 of 8 stages: imported fingerprint equal to the acknowledged one.

## Assumptions

- Process termination (TerminateProcess) stands for a crash; no power cut is simulated.
- "Pending queue" means the proposals awaiting a decision, the attempts not yet finished and the stored role candidates
  awaiting review.
- Data ownership: everything stays in local files created by the test.
