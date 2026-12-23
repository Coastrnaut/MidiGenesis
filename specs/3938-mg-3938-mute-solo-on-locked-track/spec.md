# Feature Specification: Mute, solo and group of a locked track stay available in a song folder

**Feature Branch**: `feat/locks-central`

**Created**: 2026-12-22

**Status**: Draft

**Input**: ledger entry MG-3938 (lock and save audit of 2026-12-22, finding 6)

## Context

A lock protects the music of a track. Mute, solo and the group label only decide what the person hears and how the list of tracks is
ordered, so they stay available on a locked track (specs 516 and 438). A classic song (one project file) works that way. A song folder
refuses them, because it compares the whole track. A musician who locks the finished bass can no longer play the other tracks alone.

## Clarifications

### Session 2026-12-22

Answered with documented defaults in an autonomous run; each answer is reversible.

- Q: How does the folder know that a change comes from the person's own hand and not from a result that somebody prepared? → A: The
  studio's edit path says so with each edit. Every other writer keeps the strict comparison without doing anything, so a new writer is strict too.
- Q: One step sets a lock on one track and mutes another, locked one. → A: Allowed. It is still the person's own edit, and a classic song
  accepts it.
- Q: Does Restore of an earlier version bring back mute, solo and group of a locked track? → A: Yes, as Undo and Redo do, when the person
  does it in the studio.
- Q: Is the command line a person's hand? → A: No. It stays strict, for edits and for undo, redo and restore.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Listen past a locked track (Priority: P1)

The musician locks a track in a song folder and mutes it, plays it solo or puts it into a group.

**Why this priority**: without it, locking a track takes away a tool that has nothing to do with its music.

**Independent Test**: a song folder with one locked track; the three changes, each stored; the folder opened again.

**Acceptance Scenarios**:

1. **Given** a song folder with a locked track, **When** the musician mutes it, plays it solo and gives it a group, one after the other,
   **Then** each is shown at once, each is stored as one version, and all three are there when the folder is opened again.
2. **Given** these versions, **When** the musician uses Undo and Redo, **Then** the values go back and return one at a time; Restore of
   one of these versions brings back the three values that it holds.
3. **Given** a classic song, **When** the musician does the same, **Then** it works as before.
4. **Given** several tracks, one of them locked, **When** the musician chooses "solo only this track", **Then** it works, also when the locked
   track loses its solo by it.

---

### User Story 2 - The music of the track stays locked (Priority: P1)

Everything else of the locked track stays protected, also when the same step mutes it.

**Why this priority**: the exception must not become a way around the lock.

**Independent Test**: each protected property changed alone and together with mute, in both kinds of song.

**Acceptance Scenarios**:

1. **Given** a locked track, **When** name, instrument, channel, MIDI volume, MIDI pan, a note or a controller changes, alone or together with
   mute, **Then** the whole step is refused, the track is named, and nothing is stored, in a folder and in a classic song.

---

### User Story 3 - Nobody else may mute a locked track (Priority: P2)

**Why this priority**: a prepared result must not change anything of a locked track without the person seeing it.

**Independent Test**: one attempt for each of the other writers.

**Acceptance Scenarios**:

1. **Given** a locked track, **When** an approved AI proposal, a tool of the external interface (MCP), a merge or a command of the command line would
   mute it, **Then** it is refused as before, with the same code.

### Edge Cases

- The track is unlocked and muted in one step: the rule for lock changes applies as before; the mute is accepted, because the
  exception holds for every locked track.
- Two tracks have the same name: the track is found by its identity, not by its name.
- Bars of the track are locked by a section or region lock, but not the track: mute, solo and group are no part of these locks, as before.
- An edit was made on a version that another program has replaced meanwhile, and the person applies it again: this merges two versions, so
  the strict comparison of merges holds, as before.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: In a song folder, a change of mute, solo or group of a locked track MUST be accepted when it is the person's own edit in the
  studio, and stored as one version for each edit.
- **FR-002**: Undo, Redo and Restore by the person in the studio MUST bring back these values, also on a locked track.
- **FR-003**: Every other change of a locked track MUST be refused as before, naming the track, also when mute, solo or group changes in the
  same step.
- **FR-004**: Approvals, agents, MCP tools, merges, compiled plans and the command line MUST keep the strict comparison. A writer that does not
  declare the person's own edit MUST be treated as strict; the declaration MUST have no effect for these writers.
- **FR-005**: The refusal shown before the edit and the check when it is stored MUST give the same answer, so that no accepted mute is
  taken back later.
- **FR-006**: The panel tests of mixer and track manager MUST run their cases for locked tracks in both kinds of song.

### Key Entities

- **Listening aids**: mute, solo and group of a track.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 3 of 3 listening aids are stored in a folder with a locked track, as 3 versions, and survive reopening; 3 undo and 3 redo
  steps return them, with the usual delay of half a second before storing.
- **SC-002**: 7 of 7 protected properties are refused, alone and together with mute, in both kinds of song.
- **SC-003**: 4 of 4 other writers are refused.
- **SC-004**: Planted faults are caught: the strict comparison put back for the person's edit; the relaxed one used for approvals.

## Assumptions

- The shared rule of MG-3931 already knows the exception and uses it for classic songs.
- The pending MG-3351 asks for assertions for mute, solo, instrument and volume of a locked track; the tests here give them.
