# Feature Specification: MG-365 Conflict resolution

**Feature Branch**: `365-mg-365-conflict-resolution`

**Created**: 2026-11-30

**Status**: Draft

**Input**: User description: "MG-365 Conflict resolution: Extend existing footprint merge to include read dependencies, plan/lock/constraint changes and stable IDs. Acceptance: Conflicting proposals staged for review; nonconflicting rebases revalidated."

**Dependency**: MG-364 (read sets and upstream changes). Extends the MG-206 coordinator footprint merge (write cells, chord bars, whole-track changes; first wins) and reuses MG-362 patch checks and MG-363 candidate storage.

## Clarifications

### Session 2026-11-30

Resolved autonomously with documented, reversible defaults (round 3 agent rules); none is an owner approval.

- Q: Is the proposal's own footprint part of its reads (so a manual edit of a note next to the proposal in the same bar conflicts)? → A: Yes: write/write overlap is cell-level (track and bar), matching the existing coordinator merge; a finer, note-level overlap is not used because two edits in the same bar of the same track are musically coupled.
- Q: Which reads does a proposal have? → A: Its task's MG-364 read set plus its own footprint cells; a proposal without a known task read set uses the default for its role's task kind, or "everything in its scope" when unknown.
- Q: Where does a conflict get recorded? → A: As an append-only `candidate.conflict` event (subject = task) with the record hash, the checked version and all reasons; a rebase as `candidate.rebased` naming old and new record hashes. Both idempotent per (record, version).
- Q: What happens to the MG-364 stale label of a successfully rebased candidate? → A: The original keeps its label and history; the rebased candidate is a new record on the current base and is offered.
- Q: How are additions placed when rebasing? → A: By track name exactly as in the original patch; new notes get fresh stable ids on the current version; if the track no longer exists exactly once, the rebase is a conflict (track).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A proposal that does not collide with later changes is carried forward and rechecked (Priority: P1)

A stored candidate for the chorus bass was prepared against an older version. Meanwhile the accepted song changed somewhere the candidate neither writes nor reads (for example the verse drums). Instead of discarding the candidate, MidiGenesis rebases it: it applies exactly the same note changes, by stable note ids, onto the current version, re-runs every ingestion check (ranges, scope, footprint, locks) against the current version, and stores the result as a new candidate on the current base. The person can approve the rebased candidate; the intervening change is preserved.

**Why this priority**: Acceptance "nonconflicting rebases revalidated".

**Independent Test**: Store a chorus bass candidate, commit a verse drum edit, rebase: the rebased candidate's base is the new head, its patch equals the original, approving it keeps the drum edit and adds the bass notes.

**Acceptance Scenarios**:

1. **Given** a candidate and an intervening change in disjoint tracks and bars that the candidate does not read, **When** rebased, **Then** a new candidate on the current base exists, revalidated, and the original stays as history.
2. **Given** a rebased candidate that now fails a check (for example the target notes were locked meanwhile), **When** rebasing, **Then** it is not stored and is staged for review as a conflict.

---

### User Story 2 - Colliding proposals are staged for review, never merged automatically (Priority: P1)

A conflict exists when the intervening change and the proposal touch the same cells (track and bar) or the same stable note id, when the intervening change alters something the proposal read (harmony, motifs, locks, notes, constraints or plan in its read set), when a note the proposal modifies or removes no longer exists, or when the plan, locks or constraints the proposal depends on changed. Conflicting proposals are never applied or rebased automatically: they are recorded as staged for review with every reason, and the person decides.

**Independent Test**: Intervening changes of each kind (same cell, same id, read harmony, removed note, new lock, constraint, plan) each produce a conflict with the matching reason, and nothing is stored as a new candidate.

**Acceptance Scenarios**:

1. **Given** the person edited a note the proposal also modifies, **When** checked, **Then** the conflict reason names that stable id.
2. **Given** the chords the proposal read were changed, **When** checked, **Then** the conflict reason names harmony and the bars.

---

### User Story 3 - Concurrent proposals on the same base are compared with reads as well as writes (Priority: P2)

When two roles propose changes on the same version, the existing first-wins merge (write overlap) is extended: proposal B also conflicts with an earlier kept proposal A when A writes something B read (for example A changes chords that B's bass line depends on), or when both touch the same stable note id. Non-conflicting proposals are kept.

**Independent Test**: A harmony proposal and a bass proposal reading that harmony on the same base: the later one is marked conflicting with reason "read harmony"; a drum proposal in other bars is kept.

### Edge Cases

- Intervening change is empty (head equals the candidate's base content): nothing to rebase; reported unchanged.
- Candidate already labelled stale by MG-364: rebase is still attempted only when no read dependency changed; otherwise conflict.
- Additions by track name onto a track that was renamed or removed: conflict (track).
- Rebasing twice to the same head is idempotent (same new candidate).
- Read-only workspace: conflicts are computed, nothing stored, outcome reports unsaved.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The system MUST classify a proposal against an intervening change with reasons of kind write (shared cells or chord bars), id (same stable note id touched, or a referenced id missing), read (intervening change intersects the proposal's reads), lock, constraint and plan.
- **FR-002**: The proposal's write footprint MUST be the coordinator footprint of its base and candidate; the intervening footprint MUST be the coordinator footprint of its base and the current version.
- **FR-003**: A proposal with no conflict reason MUST be rebased by applying its exact patch by stable ids onto the current version and re-running all MG-362 checks there; only a passing result is stored (MG-363) as a new candidate on the current base.
- **FR-004**: A conflicting proposal MUST be recorded durably as staged for review with all reasons and the version it was checked against; it MUST NOT be applied, rebased or deleted.
- **FR-005**: The concurrent-proposal merge MUST flag a later proposal that conflicts with an earlier kept one by write overlap, shared stable id or read dependency; non-conflicting ones are kept; order is deterministic.
- **FR-006**: Rebase and conflict records MUST be idempotent per (candidate, current version).
- **FR-007**: Approval stays the person's compare-and-commit; the original candidate's base token is never replaced (the rebased candidate carries the new base token).

### Key Entities

- **Conflict reason**: kind and detail (cells, bars, id, dependency).
- **Rebase outcome**: unchanged, rebased (new candidate), conflict (reasons) or invalid (failed recheck).

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: For each conflict kind in the fixture matrix, 100% of colliding proposals are staged for review with the matching reason and 0 are applied or rebased.
- **SC-002**: 100% of disjoint proposals are rebased, revalidated and approvable, and approving them preserves the intervening change.
- **SC-003**: Re-running rebase for the same candidate and version creates 0 additional records.

## Assumptions

- Conflict and rebase records are append-only events; the original candidate remains as history.
- Three-way merge of conflicting notes is not attempted (autocreator section 5: no automatic merge of conflicting notes/harmony/plan/locks).
