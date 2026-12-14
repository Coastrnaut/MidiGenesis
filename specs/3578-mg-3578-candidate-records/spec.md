# Feature Specification: Candidate records

**Feature Branch**: `feat/mg-3575-3579-protect-writes`

**Created**: 2026-12-14

**Status**: Draft

**Input**: Codex steer d40c4f92a, section 1, "Candidate records" row: record parent IDs, tool and version, parameters, seed, the AI's changes and the approval; keep, edit or discard by candidate hash; apply the exact events once; allow one approved child, with exact undo.

## What the code does today

Read from integ/build-1000 1ca4de95a. A staged change (a scoped proposal: base token, base, result, scope) carries no
record of which tool made it, with which settings, from which parent, or whether it was approved. Nothing stops the same
proposal from being applied twice, or two edited versions of one proposal both being applied.

## Clarifications

### Session 2026-12-14

Answered with documented, reversible defaults (BUILD-1000 run).

- Q: What is the candidate hash? → A: The SHA-256 of the record's canonical text: parents, tool, tool version, parameters (sorted by name), seed, base token, base hash, result hash, scope and changes. The approval is not part of it, so approving does not change the id.
- Q: What are "the AI's changes"? → A: The notes the candidate adds and removes in its scope tracks (note ids, ascending), compared with the base.
- Q: What does "one approved child" mean? → A: Of the candidates that share a parent, at most one may be approved. A candidate with no parent is its own family.
- Q: Where do candidates live? → A: In a store owned by the caller (one per open song). It keeps each candidate's base and result, so undo is exact. Saving it in the workspace is not part of this feature.
- Q: How can a record or result be altered, and how is that caught? → A: A candidate can come back into the store from outside (for example read back from a saved file) with its record, base and result as given. Approval recomputes the record's hash and the result's event hash and the base's event hash; any difference from the stored hash, result hash or base hash is `candidate.altered`. Candidates kept through the store are always consistent.
- Q: Who approves? → A: The person, through the existing approval path. The store records the approver label and refuses a second approval; it never writes the song itself, it returns the exact result for the caller to commit.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Know where a proposal came from (Priority: P1)

A writer looks at a staged proposal and sees which tool made it, its version, settings, seed, the version it was made
from and the notes it adds and removes.

**Independent Test**: keep a proposal with its tool details; read the record back by its hash.

**Acceptance Scenarios**:

1. **Given** a kept proposal, **When** its record is read by hash, **Then** every field is as given and the changes list the added and removed notes.
2. **Given** the same proposal and details kept twice, **When** the hashes are compared, **Then** they are equal.

### User Story 2 - Edit or discard a proposal (Priority: P1)

**Acceptance Scenarios**:

1. **Given** a kept candidate, **When** the writer edits its result, **Then** a child candidate is kept with the first one as its parent, and the first is unchanged.
2. **Given** a kept candidate that is not approved, **When** it is discarded, **Then** it is gone; an approved candidate cannot be discarded.

### User Story 3 - Apply exactly once, undo exactly (Priority: P1)

**Acceptance Scenarios**:

1. **Given** a candidate and an unchanged song, **When** it is approved, **Then** the song becomes exactly the candidate's result, and the approval is recorded.
2. **Given** an approved candidate, **When** it is approved again, **Then** it is refused (`candidate.applied`).
3. **Given** two children of one parent, **When** the second is approved after the first, **Then** it is refused (`candidate.sibling_approved`).
4. **Given** a song edited since the candidate was made, **When** it is approved, **Then** it is refused (`candidate.stale`).
5. **Given** a candidate whose stored result or record was altered, **When** it is approved, **Then** it is refused (`candidate.altered`).
6. **Given** an approved candidate and the song still at its result, **When** it is undone, **Then** the song is exactly the base again; if the song moved on, undo is refused (`candidate.stale`).

### Edge Cases

- An unknown hash: `candidate.unknown` for every operation.
- Keeping or bringing in a candidate whose hash is already kept: `candidate.duplicate`.
- After undo the candidate stays approved: approving it again is `candidate.applied`, a second undo is `candidate.stale`.
- A proposal that changes nothing: refused when kept (`candidate.unchanged`).
- Editing an approved candidate is allowed (the child is a new candidate); approving that child is refused as a sibling only if it shares a parent with an approved one.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Every kept candidate MUST record parents, tool, tool version, parameters, seed, base token, base hash, result hash, scope, changes and approval.
- **FR-002**: A candidate MUST be found by its hash, computed as in the Clarifications; equal inputs give equal hashes.
- **FR-003**: Editing MUST keep a child with the parent's hash as its parent and the same base; the parent is unchanged.
- **FR-004**: Discarding MUST remove a candidate that is not approved and refuse an approved one (`candidate.approved`).
- **FR-005**: Approving MUST return the exact stored result once; it MUST refuse `candidate.unknown`, `candidate.altered`, `candidate.stale`, `candidate.applied` and `candidate.sibling_approved`, checked in that order (unknown, altered, applied, sibling approved, stale), and change nothing when it refuses. Stale means the current revision token differs from the base token or the current song's event hash differs from the base hash.
- **FR-006**: Undo of an approved candidate MUST return the exact base when the song is at the candidate's result, and refuse `candidate.stale` otherwise.
- **FR-008**: A candidate brought in from outside MUST be stored as given (not re-hashed), so FR-005's alteration check applies to it.
- **FR-007**: The record MUST hold no credentials, prompts or transcripts; only the fields of FR-001.

### Key Entities

- **Candidate record**: the fields of FR-001; id = candidate hash.
- **Approval**: approved (yes/no), approver label, change label.
- **Candidate store**: records with base and result, keyed by hash.

## Success Criteria *(mandatory)*

- **SC-001**: 100% of approved candidates are applied exactly once (second attempts refused).
- **SC-002**: After approve then undo, the song's event hash equals the base's.
- **SC-003**: 0 families with two approved children.

## Assumptions

- Tests are written and compiled, not run, until the gate after MG-3570..3584.
- Wiring the store into the studio and the MCP candidate tools is later work; this feature provides the record and its rules.
