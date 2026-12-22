# Feature Specification: Active track kept after an edit (MG-4126)

**Feature Branch**: `fix/mg-4126-active-track` (from integ/w1-batch-p fb54ae3b6d)
**Created**: 2026-12-22
**Status**: Draft
**Input**: Re-check of MG-3061, finding G1 (C:/GIT/MidiGenesis-tmp/rechecks/MG-3061.md): in the Studio 2.0 window every edit, Undo
and Redo makes the first track active again, so the second note a person draws goes into the wrong track. In the code since
e34666fa73 (MG-395).

## Clarifications

### Session 2026-12-22

- Q: Should the Track manager stop handing over layers, or should the hand-over keep the roll's active track? → A: Keep the active track in the hand-over (one place, every caller of it); colours, visibility and order still come from the Track manager (FR-001, FR-002).
- Q: What counts as "the person's active track"? → A: The roll's active track at the moment of the hand-over (set by the Tracks panel, Alt+Down or a restored view) (FR-001).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Notes go into the track the person chose (Priority: P1)

The person makes the second track active, takes the Draw tool and clicks twice. Both notes land in the second track.

**Independent Test**: studio window, second track active, Draw tool, two clicks: the second track has two more notes, the first none.

**Acceptance Scenarios**:

1. **Given** the second track is active, **When** the person draws two notes, **Then** both are in the second track and it stays active.

### User Story 2 - Edit, Undo and Redo keep the active track (Priority: P1)

With the third track active, a note edit, Undo and Redo leave it active: in the layer model, for the next drawn note and in the edit
scope, in a classic song and in a song folder.

**Acceptance Scenarios**:

1. **Given** the third track is active in a classic song, **When** the person edits a note, undoes and redoes it, **Then** the third
   track is active after each step and the next drawn note goes into it.
2. **Given** the same in a song folder, **Then** the same holds.

### User Story 3 - The Track manager still reaches the roll (Priority: P2)

A colour set in the Track manager reaches the roll and the active track is kept. A deleted active track gives another active track; an
active track hidden by a restored view gives another visible one, and an edit keeps that one.

**Acceptance Scenarios**:

1. **Given** the third track is active, **When** a colour is set on the first track in the Track manager, **Then** the roll shows that
   colour and the third track stays active.
2. **Given** the active track is deleted in the Track manager, **Then** another track is active.
3. **Given** a restored view hides the active track, **Then** another visible track is active and stays so after an edit.

### Edge Cases

- A restored view names its own active track; that one is taken (unchanged behaviour).
- When the roll has no active track (deliberately cleared), the hand-over gives the model's own choice (unchanged).
- Editor windows have a layer model of their own and are not affected.

## Requirements *(mandatory)*

- **FR-001**: When the Track manager hands its layers to the roll, the roll's active track MUST stay the person's while that track
  exists and is visible.
- **FR-002**: Colours, visibility and order from the Track manager MUST still reach the roll.
- **FR-003**: A deleted or hidden active track MUST give another active track (never none while a visible track exists).
- **FR-004**: The same MUST hold in a classic song and in a song folder; a restored view keeps working.
- **FR-005**: The check runs in the real studio window and catches a planted fault: today's hand-over (a model whose active track is the
  first).

## Success Criteria *(mandatory)*

- **SC-001**: Two draws on the second track: 2 of 2 notes in the second track, 0 in the first.
- **SC-002**: Third track active after the edit, Undo and Redo: 3 of 3 steps, in both song kinds, and the next note goes into it.
- **SC-003**: A Track manager colour reaches the roll (1 of 1) with the active track kept.
- **SC-004**: Deleted and hidden active track: another active track in 2 of 2 cases.
- **SC-005**: The planted fault is caught.

## Assumptions

- The roll's active track is the person's choice; the shell's model only follows it.
- Built and tested in batch P's tree (no local build: the processor is full); compile correctness is checked by reading.
