# Feature Specification: One album id wherever the album shows up (MG-3038)

**Feature Branch**: `feat/g-reports`

**Created**: 2026-12-21

**Status**: Draft

**Input**: Ledger MG-3038: "New capability arrangement-structure: album-record. AC-1: album id consistent across track branches, inspector and run history; planted run where it is not (test must reject)."

## Clarifications

### Session 2026-12-21

Decided with documented defaults under the standing rule for autonomous work.

- Q: What is the album id? â†’ A: The id of the workspace that holds the album, which every stored album revision already names; nothing new is stored (FR-001, FR-007).
- Q: Which branch belongs to a track? â†’ A: The one the current album revision names for the track; earlier attempts do not count (FR-002).
- Q: Where does the inspector show the album? â†’ A: As text rows in the studio's context inspector, for the branch that is open: album title and id, and the track's name and place (FR-003).
- Q: Do commands without an album change? â†’ A: No; the fields are added only when the workspace has an album (FR-006).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Recognise the album from any of its tracks (Priority: P1)

A musician works on an album: each track lives on its own branch of the workspace, and an album run has its own history.
Looking at a branch, at the inspector or at the run history, they want to see that it belongs to the album, and to which
one. All three show the same album id.

**Why this priority**: It is the whole acceptance.

**Independent Test**: Make an album run with two tracks. The branch list shows the album id at both track branches, the
version view and the inspector show the same id for a track, and the run history of the album shows it too; the main
branch, which is not an album track, shows none.

**Acceptance Scenarios**:

1. **Given** an album whose tracks have branches, **When** the musician lists the branches, **Then** every branch that is an album track shows the album id, its track name and its place in the album, and no other branch does.
2. **Given** the studio shows a track of the album, **When** the musician looks at the inspector, **Then** it shows the album title, the track and the same id.
3. **Given** the album was made by an album run, **When** the musician looks at the run history, **Then** it shows the same id.
4. **Given** the album is changed (title, order, a new track), **When** the three places are shown again, **Then** the id has not changed.
5. **Given** a set of places where one shows another id or none, **When** they are checked together, **Then** the difference is reported and the place is named.

### Edge Cases

- No album in the workspace: nothing is added anywhere; the outputs are as before.
- An album whose tracks have no branch yet and that no run made: only the album record shows the id, and it says that no other place does yet.
- A repair attempt's branch that is not the track's current branch belongs to no track and shows no id.
- The workspace is copied by archive export and import: the id is that of the workspace it is in, the same in all places.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001** (AC-1): An album MUST have one id that stays the same for all its revisions.
- **FR-002** (AC-1): The branch list MUST show the album id, the track id and name, and the track's place for every branch that is a track of the current album, and for no other branch.
- **FR-003** (AC-1): The version view (`studio revision show`) and the studio's inspector MUST show the same id for a version on such a branch.
- **FR-004** (AC-1): The history of an album run (`studio auto album-status` and the studio's album loop panel) MUST show the same id.
- **FR-005** (AC-1 oracle): The studio MUST offer one check, `studio album record`, that collects the id from the branches, the version view and the run history and reports "consistent" or names every place that differs or shows none.
- **FR-006**: Without an album in the workspace, the output of the existing commands MUST be byte-identical to before.
- **FR-007**: The feature MUST NOT change what is stored: no new record, no changed record.

### Key Entities

- **Album record**: the album id, title, current revision number, and its places (branch, version, run), each with the id it shows.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: In an album run with 2 tracks, all places (2 branches, 2 version views, 1 run history) show 1 id (test `backlog.mg_3038.ac01_same_album_id`).
- **SC-002**: The planted record with one other id and the one with a missing id are rejected with the place named (test `backlog.mg_3038.ac01_other_album_id_refused`).
- **SC-003**: The inspector in the studio window shows the same id as the command for the same workspace (test `gui.album.inspector_album_id`).
- **SC-004**: The branch list, version view and run history of a workspace without an album are byte-identical to before.

## Assumptions

- A workspace has at most one album, and the stored album revisions already name their workspace as their subject. That workspace id is therefore the album id; nothing new needs to be stored.
- Titles and track names can change, so they are shown beside the id and never used as the id.
