# Feature Specification: Undo, redo and reject say which notes changed (MG-5376)

**Feature Branch**: `feat/night-group-2-ways`

**Created**: 2026-12-31

**Status**: Draft

**Input**: User description: "MG-5376: the way in for MG-3494. `studio revision show` of a version made by undo or redo and
`studio proposals reject` say which notes were added, removed and changed."

**Builds on**: MG-3494 (the comparison itself, a library part). Recorded together with it (ruling 581).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - See what an undo or redo did (Priority: P1)

The musician undid a step in the studio and wants to know which notes that touched. They ask for that version with
`studio revision show`. The answer they get today has one more field, `note_difference`, with the ids of the notes that
were added, removed and changed against the version just before.

**Why this priority**: The comparison exists, and nobody can get at it.

**Independent Test**: A song with an edit that adds, removes and changes notes, then an undo and a redo; the shown lists
are compared with a comparison of the two stored versions by separate code.

**Acceptance Scenarios**:

1. **Given** a version made by an undo, **When** the person asks for it, **Then** the answer lists exactly the ids that were added, removed and changed since the version just before, with action `undo` and applied true.
2. **Given** a redo of the same step, **When** the person asks for its version, **Then** added and removed are exchanged and the changed ids are the same.
3. **Given** a version made in any other way, **When** the person asks for it, **Then** the answer has no such field and is as before.

---

### User Story 2 - See what a rejected proposal would have changed (Priority: P1)

The musician turns a proposal down with `studio proposals reject`. The answer lists the notes the proposal would have added,
removed and changed, and says that they were not (applied false).

**Why this priority**: Without it a person can't tell what they turned down.

**Independent Test**: A staged proposal; the program is ended, main gets a new version, the song is opened again and the
proposal rejected. The lists equal a separate comparison of the proposal's own base with its candidate.

**Acceptance Scenarios**:

1. **Given** a waiting proposal, **When** it is rejected, **Then** the answer lists its changes against the version it was made on, with applied false, and the song has no new version.
2. **Given** that main moved on or the program was closed since the proposal was made, **When** it is rejected, **Then** the lists are the same.
3. **Given** a proposal that changes no note, **When** it is rejected, **Then** there are three empty lists.
4. **Given** a proposal whose base or candidate can't be read, **When** it is rejected, **Then** the rejection is stored and the field says why there is no list.

### Edge Cases

- A dry run of the rejection gives the same field; nothing is stored.
- The version just before an undo can't be read: the other facts of the version are shown, and the field says why there is no list.
- An undo that changed only locks or song settings: three empty lists.
- An undo on the first version of a branch compares with the version it was made on, also when that belongs to another branch.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001** (AC-1): `studio revision show` MUST give `note_difference` for a version whose stored operation is undo or redo: action, the two versions, applied true and the ids of the added, removed and changed notes, each list ascending. The base is the version just before it.
- **FR-002** (AC-2): `studio proposals reject` MUST give `note_difference` with action reject and applied false, from the version the proposal was made on to its candidate, both read from the stored song.
- **FR-003** (AC-3): No changed note MUST give three empty lists, never a missing field.
- **FR-004** (AC-3): When a version can't be read, the field MUST hold an error with code and message in place of the lists. The rejection MUST be stored all the same; the exit code stays 0.
- **FR-005** (AC-4): Every other version MUST have no such field. Every other field, exit code and refusal of the two commands MUST stay as it is, and the command catalogue MUST name the field.
- **FR-006**: The comparison MUST write nothing and send nothing.

### Key Entities

- **Note difference**: action (undo, redo, reject), before, after, applied, the three lists of note ids; or action and error.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: For an undo, a redo and a rejected proposal, 3 of 3 answers equal the comparison by separate code, note for note.
- **SC-002**: After a close, a reopen and a new version of main the answer to a rejection is the same.
- **SC-003**: A rejection with an unreadable candidate is stored in 1 of 1 cases, and its answer names the reason.
- **SC-004**: Planted faults are found in 3 of 3 cases: the version before last as the base of an undo, today's head as the base of a proposal, and an empty list for a version that can't be read. (Changes to product code; they are run only with the owner's approval.)

## Assumptions

- Known limit: an undo on the first version of a branch and an undo that changed only locks have no test through the command; the comparison itself is MG-3494's.
- The command line has no undo; a version made by undo comes from the studio.
- A text beside Undo and Reject in the studio window is not part of this feature.
- Which note fields count as a change is MG-3494's rule: track, start, pitch, length and velocity.

## Clarifications

### Session 2026-12-31

- Q: Does a dry run of the rejection give the lists? → A: Yes. It is the way to look before deciding (documented default).
- Q: What does a person see when a version can't be read? → A: The field with the error in place of the lists; the command itself doesn't fail (AC-3).
- Q: Does `studio proposals show` give the lists too? → A: No. It has `change` (MG-3014), which tells the kind of the change; this id names two commands only.
