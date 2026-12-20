# Feature Specification: Exclusive solo in the track mixer

**Feature Branch**: `feat/g-studio-window`

**Created**: 2026-12-20

**Status**: Draft

**Input**: MG-1659 (CAP-0237 AC-2; AC-3 merged into AC-2): Exclusive solo on a track makes it the only soloed and
audible track, the state column says why others are silent, and one undo restores the earlier solo set. Test
`backlog.cap_0237.ac02_exclusive_solo_one_undo` [fail: Other solos stay on, or undo needs several steps.]

## Clarifications

### Session 2026-12-20

Resolved by the agent with documented defaults (autonomous run, never asked; reversible).

- Q: Does exclusive solo also clear a preview mute on the chosen track, so it is really heard? → A: No. Preview mute is
  a preview-only value the musician set on purpose; the State column keeps saying "Silent: preview mute" (FR-004).
- Q: Does the action get its own keyboard shortcut? → A: No new global shortcut; the "Solo only this track" button is
  in the mixer's Tab order and the row context menu opens with the Menu key or Shift+F10 (FR-001).
- Q: Which row does the button act on when several rows are selected? → A: The current row (the row with keyboard
  focus); the button is disabled when there is no current row.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Hear only this track, then go back (Priority: P1)

A musician working in the studio's Track mixer has some tracks soloed. They want to hear one track alone right now,
without unticking every other Solo box. They choose "Solo only this track" on that track's row. Now that track is the
only soloed track, it is the only one heard, and every other track's State column says it is silent because another
track is soloed. One Undo puts back exactly the solo set they had before.

**Why this priority**: it is the whole capability; today the musician needs one click and one undo step per track.

**Independent Test**: on a song with three tracks with notes and two of them soloed, run exclusive solo on the third,
check the solo flags and the State column, then undo once and check the solo flags are the earlier ones.

**Acceptance Scenarios**:

1. **Given** a song with tracks A, B and C (all with notes) where A and B are soloed, **When** the musician chooses
   "Solo only this track" on C, **Then** C is the only soloed track, C's State says it is audible and A's and B's
   State says "Silent: another track is soloed".
2. **Given** the result of scenario 1, **When** the musician presses Undo once, **Then** A and B are soloed and C is
   not, exactly as before.
3. **Given** the mixer has keyboard focus on C's row, **When** the musician activates the "Solo only this track"
   button with the keyboard, **Then** the result is the same as scenario 1.

### Edge Cases

- The track is already the only soloed track: nothing changes, no undo step is added and the status line says so.
- The track no longer exists (removed meanwhile): the action is refused with the existing "the track no longer exists"
  reason and the song is unchanged.
- A muted track chosen for exclusive solo stays muted (mute is not touched); its State keeps saying it is muted.
- No row is current: the button is disabled. With several rows selected, the current row (keyboard focus) is used.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The Track mixer MUST offer "Solo only this track" for one track, from a button that acts on the selected
  row and from the row's context menu.
- **FR-002**: The action MUST set Solo on the chosen track and clear Solo on every other track as one change of the
  song, recorded as one undo step named "Solo only this track".
- **FR-003**: One Undo MUST restore the solo flag of every track to its value before the action.
- **FR-004**: The action MUST NOT change Mute, MIDI volume, MIDI pan, notes or any preview-only value.
- **FR-005**: After the action, the State column MUST read "Audible" for the chosen track when it has notes and is not
  muted, and "Silent: another track is soloed" for every other unmuted track with notes.
- **FR-006**: When the chosen track is already the only soloed track, the action MUST change nothing, add no undo step
  and say "the track is already the only soloed track" in the mixer status line.
- **FR-007**: When the chosen track does not exist, the action MUST be refused with the reason "the track no longer
  exists" and leave the song unchanged.
- **FR-008**: The rule that decides the new solo set MUST be part of the Qt-free core (the export mixer helpers), so
  the same result is available outside the studio window.

### Key Entities

- **Solo set**: the set of tracks whose Solo flag is on; saved with the song and undoable.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: Hearing one track alone from any solo state takes one action, whatever the number of tracks.
- **SC-002**: Returning to the earlier solo set takes exactly one Undo in 100% of tested cases.
- **SC-003**: The test `backlog.cap_0237.ac02_exclusive_solo_one_undo` passes: other solos are off after the action and
  one undo restores them.

## Assumptions

- "Track list" in the source item is the studio Track mixer, the only track view with a State column (MG-516).
- Solo is a playback flag; locked tracks behave as for the existing Solo box (no extra lock rule).
- The existing State column wording ("Silent: another track is soloed") is the explanation the acceptance asks for.
