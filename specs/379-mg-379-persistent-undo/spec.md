# Feature Specification: MG-379 Persistent undo

**Feature Branch**: `worktree-agent-a2bcd5c1937cd151c` (spec directory `379-mg-379-persistent-undo`)

**Created**: 2026-12-01

**Status**: Draft

**Input**: User description: "MG-379 Persistent undo: Map undo to durable inverse/new revision or branch history movement with explicit semantics. Define prioritized user journeys, functional and nonfunctional requirements, non-goals, error states, data ownership and acceptance: Undo/redo after restart restores exact score, locks and plan state. Preserve existing functionality and approved Round 3 decisions."

**Design basis**: autocreator.md section 5 (full graph of immutable revisions with undo/redo and restore as a new
revision; no history rewriting; manual edit, lock, MGL compile, undo, agent patch, merge and approval all use the same
compare-and-commit path). Reconciles with MG-327 (DocumentBridge: one version per gesture, undo/redo already append a
version equal to the target, but the undo and redo lists were in memory and per session) instead of adding a second
model. Builds on MG-377 (graph, heads only advance) and MG-378 (per-version metadata recorded with the commit).

## Clarifications

### Session 2026-12-01

Autonomous run: documented reversible defaults under the owner's standing instruction, not owner approvals. No owner
blocker.

- Q: Is undo a new inverse version or a head move? → A: A new version equal to the target (inverse by content); the
  head never moves back (MG-377). Undo and redo stacks are persistent linked lists whose nodes are recorded with the
  version that pushed them, so the state of any head is read with a constant number of lookups.
- Q: Whose changes does undo cover? → A: Every committed change on the branch, in order, whoever made it (the person,
  another window, the command line, an assistant on a draft). Undo itself is a person-only action like restore.
- Q: What happens to an undo/redo submitted through the shared restore command with a different target? → A: Refused
  (`ws.service.undo`); restore with kind restore remains free to target any retained version.
- Q: How is the MG-327 per-session behaviour reconciled? → A: The bridge drops its in-memory lists and reads the
  durable state after attach, every commit and refresh; the MG-327 tests asserting "starts empty after reopen" and
  "refresh clears the lists" are updated to the durable semantics (documented in the MG-379 research note).
- Q: How is "exact score, locks and plan state" demonstrated? → A: Envelope content hashes (which cover score with
  stable ids, plan or detached-plan state, constraints and locks) of each undo/redo result equal the oracle's, after
  dropping every in-memory object and after reopening a real SQLite file.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Undo still works after I close and reopen the song (Priority: P1)

A musician edits a song, closes the studio (or it crashes), reopens the workspace and presses Undo: the last change is
undone exactly as it would have been before closing - same notes, same locks, same plan state - and Redo brings it
back.

**Why this priority**: The acceptance criterion; losing undo on restart breaks the musician's safety net.

**Independent Test**: Make edits, a lock change and an MGL compile; drop every in-memory object; reopen; undo three
times and redo three times; compare each step's content with the versions recorded before closing.

**Acceptance Scenarios**:

1. **Given** edits E1..E3 committed and the workspace reopened, **When** the person undoes, **Then** a new version is
   appended whose content (score, locks, plan state, constraints) is identical to the version before E3.
2. **Given** an undo after reopening, **When** the person redoes, **Then** a new version identical to E3 is appended.
3. **Given** undo and redo performed before closing, **When** the workspace is reopened, **Then** the remaining undo and
   redo steps are exactly those that were available before closing.

---

### User Story 2 - Undo semantics are explicit and never rewrite history (Priority: P1)

Undo and redo always append a version (never move the branch head back); a new change after an undo clears redo, as
in common editors; every committed change on the branch is undoable by the person in order, including changes another
window, the command line or an assistant committed on that branch; undo after a merge returns to the first parent's
content.

**Independent Test**: Table-driven sequence of edits, undos, redos and other writers' commits with an expected undo
target after each step.

**Acceptance Scenarios**:

1. **Given** an undo, **When** a new edit is made, **Then** redo is no longer available.
2. **Given** another writer's commit on the same branch, **When** the person refreshes and undoes, **Then** that commit
   is undone first (undo never jumps over a newer change).
3. **Given** any undo or redo, **When** the history is inspected, **Then** the version count grew by one and earlier
   versions are unchanged.

---

### User Story 3 - Stale or invalid undo is refused safely (Priority: P2)

If the head moved since the person last looked, undo is refused as stale; an undo or redo that names a target other
than the current step (for example through the shared restore command) is refused; undo that would alter material
locked since is handled by the same lock rules as any restore; a read-only workspace refuses undo.

**Independent Test**: Each refusal leaves the head token unchanged.

### Edge Cases

- Nothing to undo (new workspace, or history begins before this feature): undo reports nothing to undo.
- Versions saved before this feature carry no undo record: undo history starts at the first version saved with it.
- Undo of a lock change restores the previous locks (restore kinds may change locks, person only).
- Undo of an approval or an agent proposal on a draft is allowed for the person.
- A damaged undo record (for example a duplicated commit record): the undo state reports it, undo/redo are refused,
  the document still opens and saves, and the next ordinary change starts fresh stacks.
- Very long histories: undo depth is unbounded (every version is kept); each undo reads a constant number of records.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Every committed version MUST durably record, in the same save, the branch's undo and redo state after
  that version (the next undo target and the next redo target with their remaining stacks), so the state of any head
  can be read without replaying the history.
- **FR-002**: Undo MUST append a version whose content equals the current undo target; redo MUST append a version whose
  content equals the current redo target; neither moves a head backwards.
- **FR-003**: Semantics: any change other than undo/redo pushes its base version onto the undo stack and clears redo;
  undo pops the undo stack and pushes the undone version onto the redo stack; redo pops redo and pushes onto undo.
- **FR-004**: The undo and redo state MUST be identical before and after a restart (it is read from storage only).
- **FR-005**: An undo or redo request whose target differs from the current step MUST be refused, and the person-only
  and lock rules for restore kinds MUST continue to apply.
- **FR-006**: The studio document bridge MUST use the durable state instead of in-memory lists: after attach or refresh
  it offers exactly the durable undo/redo steps of its branch.
- **FR-007**: Restore (to any retained version) remains a normal change: it is undoable like an edit.

### Non-functional Requirements

- **NFR-001**: Qt-free, network-free core; no schema migration.
- **NFR-002**: Reading the undo state of a branch takes a bounded number of record lookups (not proportional to history).

### Non-goals

- Selective (region) undo, undo trees/branching undo UI, undo of non-musical view settings.
- Undo across branches (each branch has its own history).
- New UI: the studio's existing undo/redo shortcuts and menu actions are unchanged (they call the same document
  functions); keyboard access is therefore unchanged. No network access.

### Error states

- `ws.bridge.empty` / `ws.service.undo` nothing to undo or redo, or a mismatching target; `ws.service.stale`,
  `ws.service.locked`, `ws.service.read_only`, `ws.service.not_permitted` as for any restore.

### Data ownership

The workspace database owns the undo/redo state as part of each version's commit record; the service computes it; the
bridge only reads it.

### Key Entities

- **Undo state of a version**: undo top (target version, depth, link to the rest), redo top (same).

## Success Criteria *(mandatory)*

- **SC-001**: In 100% of scripted sequences, undo/redo after reopening yields content hashes identical to the oracle.
- **SC-002**: The undo/redo availability reported after reopening equals the availability before closing in 100% of
  checked states.
- **SC-003**: 0 history rewrites: every undo/redo increases the version count by exactly one.
- **SC-004**: 100% of mismatching, stale, read-only and locked undo attempts are refused with the head unchanged.

## Assumptions

- The MG-327 behaviour "refresh clears the session lists" is superseded: undo state is durable and shared by every
  front end on the branch, so a refresh shows the branch's actual next undo step (the newer change), which keeps the
  original intent (undo never jumps over another writer's change).
- The MG-327 cap of 200 undo entries no longer applies; depth is reported instead.
