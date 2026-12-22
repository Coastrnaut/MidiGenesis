# Feature Specification: MG-2481 Extends MG-388 Candidate promotion

**Feature Branch**: `feat/r7-g132-roles` (spec folder `2481-mg-2481-extends-mg-388-candidate-promotion`)

**Created**: 2026-12-22

**Status**: Draft

**Input**: User description: "MG-2481 Extends MG-388 Candidate promotion. Rule-8 residual after MG-388 (source R8-208; units CX007-0002, CX015-0184). AC-1: Candidate and target identity checked; separate UI states and actual note delta missing (test backlog.r8_208.ac01). AC-2: Hash validation alone does not expose causal note-level lineage (test backlog.r8_208.ac02)."

**Dependency and data ownership**: Extends MG-388 (pass). MG-388 lets the person keep an assistant's saved candidate
version as a named alternative (one save, promote decision, candidate.promoted record) or stage it as a patch onto a
target branch, and checks that the candidate is an assistant's version with the content hash the person chose. It does
not tell the person, before they promote, which of several situations they are in, nor which notes the promotion
brings; and after promotion only hashes say where the alternative's notes came from. This feature adds a read-only
promotion preview and a read-only note lineage of a promoted alternative. Both read stored versions only, store
nothing and never promote: promotion stays the person's explicit act through MG-388. The CLI and MCP surfaces for
promotion are another group's work and are not part of this feature.

## Clarifications

### Session 2026-12-22

Autonomous run (group agent rules): documented reversible defaults, not owner approvals.

- Q: Is the delta of a stale candidate shown at all? → A: Yes, computed from the stored content but marked not current (the person chose different content); the state stays stale and the sentence says to refresh the candidate list.
- Q: Which later edits count in the lineage? → A: Versions on the alternative's first-parent line from its head back to the promoted candidate (exclusive); the newest version that changed a note is credited.
- Q: Are non-note changes (chords, sections, locks, settings) part of the delta? → A: No: notes only (the residual asks for the note delta); the preview gives a one-line count of other changes from the same comparison.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Know exactly what promoting will do (Priority: P1)

Before promoting an assistant's candidate, the musician sees which candidate it is (version, content, assistant role),
what it is compared with (the version it was proposed against and, for a patch promotion, the target branch's current
head), one clear state - ready, stale (the content changed since it was chosen), not a candidate (a person's own
version), name taken, or already promoted - and the actual notes it adds, removes, changes or moves, each with its
before and after values.

**Why this priority**: AC-1 (separate states and the actual note delta).

**Independent Test**: A fixture with an assistant's candidate that changes two notes, adds one and removes one: the
preview is ready with exactly those four note changes and their values; with a wrong chosen hash it is stale; for a
person's version it is not a candidate; with a taken alternative name it is name taken; after a promotion it is already
promoted; nothing is stored by any preview. Planted fault: MG-388's view (hash check only: ready or refused, no delta)
fails the check.

**Acceptance Scenarios**:

1. **Given** an assistant's candidate and its chosen hash, **When** the preview is made, **Then** the state is ready and the delta lists the added, removed, modified and moved notes with before/after values.
2. **Given** a chosen hash that differs from the stored content, **When** the preview is made, **Then** the state is stale and the delta is marked not current.
3. **Given** a version authored by the person, **When** the preview is made, **Then** the state is not a candidate.
4. **Given** an alternative name already used, **When** the preview is made, **Then** the state is name taken.
5. **Given** a candidate already promoted, **When** the preview is made, **Then** the state is already promoted and names the alternative it became.

### User Story 2 - Where each note of the alternative came from (Priority: P1)

After promoting, the musician opens the alternative and asks which notes the assistant brought and which were already
in the song. The lineage lists every note of the alternative's head with its origin: inherited from the base version,
introduced or changed by the promoted candidate, or changed by a later edit on the alternative; and the notes the
candidate removed.

**Why this priority**: AC-2 (causal note-level lineage beyond hash validation).

**Independent Test**: After promoting the fixture candidate and making one later edit on the alternative, each note's
origin equals the oracle (base / candidate / later edit, with the version that introduced it) and the removed note is
listed. Planted fault: crediting every note to the candidate (what the hash alone can say) fails the check.

**Acceptance Scenarios**:

1. **Given** a promoted alternative, **When** the lineage is read, **Then** unchanged notes are credited to the base version, the candidate's added and changed notes to the candidate version, and its removed notes are listed as removed by the candidate.
2. **Given** a later edit of one note on the alternative, **When** the lineage is read, **Then** that note is credited to the later version.

### Edge Cases

- Unknown candidate version: refused (unknown version), nothing stored.
- A candidate with no parent (first version): its base is itself and the delta is empty.
- A branch that is not a promoted alternative: the lineage is refused (not promoted).
- Read-only workspace: both work.
- A note changed by the candidate and again by a later edit: credited to the later edit, with the candidate also named.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The preview MUST name the candidate (version, current content hash, the chosen hash, author role) and the base version it was proposed against (its first parent) with its content hash, both read verified.
- **FR-002**: When a target branch is named, the preview MUST also name its current head version and hash.
- **FR-003**: The preview MUST give exactly one state, checked in this order: not a candidate, stale, already promoted, name taken, ready.
- **FR-004**: The preview MUST list the note delta from the base version to the candidate: every added, removed, modified and moved note with its before and after values, and a one-line count of non-note changes; for a stale candidate the delta is marked not current.
- **FR-005**: The preview MUST store nothing and never promote; promotion stays MG-388's explicit act of the person.
- **FR-006**: The lineage of a promoted alternative MUST list every note of its head with its origin (base, candidate, later) and the version that introduced it, plus the notes the candidate removed; later edits are versions on the alternative's first-parent line after the candidate, the newest one that changed a note being credited.
- **FR-007**: The lineage MUST be refused for a branch that is not a promoted alternative.

### Non-functional Requirements

- **NFR-001**: Part of the Qt-free core; no network; stores nothing.
- **NFR-002**: MG-388's tests pass unchanged.

### Non-goals

- Promoting, merging, CLI or MCP commands, studio panels, lineage across several promotions.

### Key Entities

- **Promotion preview**: candidate identity, base identity, target head (optional), state, note delta, sentence.
- **Note lineage entry**: note, track, origin, introducing version, changed fields; removed notes.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 5 of 5 fixture states equal the oracle; the ready delta has exactly the 4 fixture note changes with their values.
- **SC-002**: 100% of the alternative's notes have the oracle origin; the removed note is listed.
- **SC-003**: Both planted faults are caught.
- **SC-004**: 0 records or events are created by previews and lineage reads.

## Assumptions

- A candidate is MG-388's: a version authored by an assistant (author agent:<role>).
- The base of a candidate is its first parent, as MG-388's promote decision records.
- "Already promoted" means a candidate.promoted record exists for the version.
