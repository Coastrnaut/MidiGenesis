# Feature Specification: MG-391 History integration

**Feature Branch**: `worktree-agent-aff07b9121ee7c764` (spec directory `391-mg-391-history-integration`)

**Created**: 2026-12-01

**Status**: Draft

**Input**: User description: "MG-391 History integration: Test branch creation, comparison, merge, undo, restart and archive. Acceptance: No history loss, stale approval or lock bypass."

**Design basis**: autocreator.md section 5 (full DAG of immutable revisions, named versions, alternatives, branch heads,
undo/redo, restore as new revision, three-way merge without automatic merging of conflicts, no history rewriting;
archive includes all referenced revision objects) and section 7 (each phase ends with an integration gate on clean
merged main). Integration gate of the "Persistent versions and alternatives" phase: MG-377 graph, MG-378 metadata,
MG-379 undo, MG-380 names, MG-381 branch creation, MG-382 switch with origin guard, MG-383 diff, MG-384/385 merge and
conflicts, MG-386 restore, MG-387 search, MG-388 promotion, MG-389 storage and cleanup, MG-390 portable history.

## Clarifications

### Session 2026-12-01

Autonomous run: documented reversible defaults under the owner's standing instruction, not owner approvals. No owner
blocker.

- Q: What does "no history loss" mean when explicit cleanup exists? → A: Every version ever observed stays loadable with
  the same content identity, except the assistant candidates the person explicitly removed through a confirmed cleanup;
  those are tracked and must be exactly the ones gone.
- Q: What is a "stale approval"? → A: Any commit, merge acceptance, promotion acceptance, undo or restore prepared against a
  version that is no longer the branch head; it must be refused with nothing written.
- Q: What is a "lock bypass"? → A: Any change to locked material (a locked note, track, chord or section) by anything but
  the person's explicit lock change: manual edits, assistant proposals, merges, promotions, restores of unlocked content
  over locked material are all refused or surface as conflicts.
- Q: How is the gate run? → A: Two automated suites: a seeded random-operation run on the in-memory store with
  invariants checked after every step (200 seeds), and an end-to-end run on real database files covering the same
  operations plus closing and reopening the workspace (restart) and an archive export and import.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Everything in the versions phase works together without losing history (Priority: P1)

A musician edits, branches, compares, merges, undoes, restores, promotes candidates, closes and reopens the song and
moves it as an archive; nothing they did disappears and every earlier version is still there.

**Independent Test**: Seeded random sequences of these operations; after every step every observed version (minus
explicitly removed candidates) loads with the same content identity and the graph check is clean.

**Acceptance Scenarios**:

1. **Given** any sequence of the phase's operations, **Then** after each step every previously observed version loads
   with its original content identity and the history check is clean.
2. **Given** the workspace is closed and reopened, **Then** heads, undo state, names and history are identical.
3. **Given** the workspace is archived and imported, **Then** the history description is identical and every version
   loads.

---

### User Story 2 - Stale work is never approved (Priority: P1)

Approvals and other changes prepared against an outdated version are refused and write nothing.

**Acceptance Scenarios**:

1. **Given** a change prepared before another change landed, **When** it is committed, **Then** it is refused as stale
   and the workspace is unchanged (merge, promotion acceptance, undo and restore included).

---

### User Story 3 - Locks hold across every path (Priority: P1)

Locked material changes only by the person's explicit lock change.

**Acceptance Scenarios**:

1. **Given** a locked note on main, **When** an edit, an assistant proposal accepted, a merge, a promotion or a restore
   would change it, **Then** it is refused or shown as a conflict, and the locked note is unchanged.

### Edge Cases

- Merge with conflicts is resolved keeping the current values; merges without a common ancestor are refused.
- Undo/redo after a merge or restore.
- Restart between staging and committing a merge: the staged result is stale or still valid exactly as the head says.
- Cleanup removes only previewed candidates; the graph check accepts their recorded sequences.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: An automated gate MUST exercise branch creation, version comparison, merge (clean and with conflicts),
  undo/redo, restore, promotion, cleanup, restart and archive in combination.
- **FR-002**: After every step the gate MUST check that every observed version (except explicitly removed candidates)
  loads with its original content identity and the history check is clean.
- **FR-003**: The gate MUST attempt stale operations for every commit path and require refusal with nothing written.
- **FR-004**: The gate MUST attempt lock bypasses through every non-lock path and require the locked material unchanged.
- **FR-005**: Restart (reopen) MUST reproduce heads, undo state, names and history; archive roundtrip MUST reproduce the
  history description.
- **FR-006**: Version comparison results MUST agree with the actual content (a diff of a version with itself is empty;
  a diff of a parent and child reflects the recorded change).

### Non-functional Requirements

- **NFR-001**: Deterministic seeds; Qt-free core suite; real-file suite on the database adapter; no network; no
  migration.

### Non-goals

- New product behaviour (this feature tests the phase); human usability study (not applicable by owner decision).

### Error states

- Expected refusals: `ws.service.stale`, `ws.service.locked`, `ws.merge.conflicts`, `ws.merge.no_ancestor`,
  `ws.merge.nothing`, `ws.restore.nothing`.

### Data ownership

Unchanged: the workspace service is the only writer.

### Key Entities

- **Observed version set**: every version id with its content identity seen during a run.
- **Removed set**: candidates removed by confirmed cleanups.

## Success Criteria *(mandatory)*

- **SC-001**: 200 seeded runs with all invariants holding after every step (0 violations).
- **SC-002**: Every stale attempt refused with nothing written (100%).
- **SC-003**: Every lock-bypass attempt refused or reported as a conflict, locked material unchanged (100%).
- **SC-004**: Restart and archive roundtrip reproduce the history exactly in the real-file suite.

## Assumptions

- The phase's features (MG-377..MG-390) are merged in this branch; the gate uses their public operations only.
