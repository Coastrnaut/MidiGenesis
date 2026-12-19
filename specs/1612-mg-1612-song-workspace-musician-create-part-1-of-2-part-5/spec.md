# Feature Specification: Branch from a favourite without stopping playback

**Feature Branch**: `feat/w1-g006-workspace`

**Created**: 2026-12-18

**Status**: Draft

**Input**: MG-1612 (ledger AC-5): "Creating an alternate branch from a favourite version shows the new branch as active and
does not change the take that is playing. Test backlog.cap_0223.ac05_branch_create_keeps_playing_take [fail: Playback
switches to the new branch, or the active branch is not shown.]"

A "favourite version" is a version the person named (a named version bookmark). The "take that is playing" is the material
loaded in the studio's single playback (song, candidate audition or instrument preview).

## Clarifications

### Session 2026-12-18

Answered with documented, reversible defaults (no owner question needed).

- Q: What is a favourite version? → A: A named version (MG-380 bookmark).
- Q: Is the active branch stored in the song? → A: No; it is session view state (as MG-382 branch switch).
- Q: Does the new song load into the playback when nothing plays? → A: No; playback is never touched by this action, playing or not.
- Q: Which branch kind is created? → A: An alternative (MG-381), head at the named version.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Branch while listening (Priority: P1)

A musician is listening to take 2 of a chorus. They remember their favourite version "Chorus v2 good" and create an
alternative branch "chorus-alt" from it. The studio shows "chorus-alt" as the active branch at once, and take 2 keeps
playing from where it was: same material, same position, still playing.

**Why this priority**: stopping or swapping the music the person is judging breaks the comparison they are making.

**Independent Test**: start playback of a take, create a branch from a named version, read the active branch and the
playback state.

**Acceptance Scenarios**:

1. **Given** a named version and playback of some take, **When** the person creates an alternative from that version,
   **Then** the new branch exists with its head at the named version, and the session's active branch is the new branch
   (name and id shown).
2. **Given** the same, **When** the branch is created, **Then** the playback owner, material, position, loop and play state
   are unchanged and no playback event is logged.
3. **Given** the same, **When** the branch is created, **Then** the song's other branches, heads and versions are unchanged
   (only a branch record and its event are written).

### User Story 2 - Refusals keep everything as it was (Priority: P2)

**Acceptance Scenarios**:

1. **Given** an unknown version name, a name already used by a branch, an empty name or a read-only song, **When** the person
   creates the branch, **Then** it is refused with a reason, the active branch stays the same and playback is unchanged.

### Edge Cases

- Nothing is playing: the branch is created and shown active; playback stays stopped.
- The playing material is the song of the branch that was active: it keeps playing; it is not reloaded from the new branch.
- The favourite's stored content no longer matches its recorded identity: refused (as for any named version), nothing
  written.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The person MUST be able to create an alternative branch from a named version by giving the version name and a
  new branch name.
- **FR-002**: On success the session's active branch MUST become the new branch, and its name and id MUST be available to
  show.
- **FR-003**: Creating the branch MUST NOT change the playback: owner, material key, position, loop, play state and event
  log stay the same.
- **FR-004**: Only the branch record and its creation event MUST be written.
- **FR-005**: On any refusal the active branch and playback MUST be unchanged and nothing is written.

### Key Entities

- **Session view**: active branch name and id (view state, never stored in the song history).
- **Playback state**: owner, material key, position, loop, play state.

## Success Criteria *(mandatory)*

- **SC-001**: In the acceptance test the active branch is the new branch after creation in 100% of cases.
- **SC-002**: The playback state before and after creation is equal in 100% of cases, playing or not.
- **SC-003**: Each refusal leaves the active branch, playback and song unchanged.

## Assumptions

- Favourites are named versions (MG-380); creating a branch from one is MG-381.
- Showing the active branch in the window uses the existing branch indicator; this feature defines the session state it
  reads.
