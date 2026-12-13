# Feature Specification: A drag is refused when the active track changes, and repeated notes of engines are never lost

**Feature**: MG-2161 | **Created**: 2026-12-12 | **Status**: Draft
**Source**: CAP-0529 (full review: AC-1 and AC-2 kept, AC-3 is a duplicate of AC-2). Nearest: MG-379, MG-635, MG-665, MG-845.

## Background

In the piano roll only the active track is edited. When the active track changes while the person is dragging a note, the drag is
dropped today without a word: the note springs back and nobody says why. Separately, an engine can start a pitch again while the
same pitch still sounds on that track. A MIDI file cannot hold two such notes; the export shortens the first one and says so
(MG-830), and the plan text moves the second one to an extra lane (MG-665). No list says which engines do this, and no test
checks every engine from the note list to the file and back.

## Clarifications

### Session 2026-12-12

Answered with documented, reversible defaults (no owner question needed).

- Q: Should an engine that repeats a sounding pitch be corrected? → A: No. Engine output is frozen; the engine is listed and the note is kept through export and plan
- Q: Is a press without a movement also refused with the message? → A: Yes, any gesture that holds the button; the person did not get what the press would have done
- Q: What happens on the release after the refusal? → A: Nothing; the gesture is over
- Q: Where is the list kept? → A: In a small text file beside the test fixtures, one engine per line with a reason

## User Scenarios & Testing

### User Story 1 - A drag that lost its track is refused with a reason (Priority: P1)

The person drags a note. The active track changes before the button is released: by Alt+Down, by a click elsewhere in the
program, or because the track was removed.

**Why this priority**: the gesture ends without its result, so the person must be told.

**Independent Test**: start a drag, change the active track, release; compare the song and read the message.

**Acceptance Scenarios**:

1. **Given** a note of track "A" is being dragged, **When** track "B" becomes active, **Then** the drag is given up, the song is the
   one from before the press with no undo step, the selection is the one from before the press, and the status line and the refusal
   signal say that the active track changed from track 1 A to track 2 B and that nothing was changed.
2. **Given** the same, **When** the person then releases the button over any place, **Then** nothing changes, and the message is
   still shown while the button is held and moved.
3. **Given** the active track changes while no button is held, **Then** no refusal is shown.

### User Story 2 - Every engine's notes survive export and the plan text (Priority: P1)

A musician uses any engine, exports the part to MIDI and later turns the file back into a plan. Every note is still there.

**Why this priority**: a merged note is a lost note.

**Independent Test**: run every engine, look for a pitch that starts again while it sounds, export, import, turn into a plan, build the
plan and compare.

**Acceptance Scenarios**:

1. **Given** every built-in engine with its default settings on the test song and three seeds, **When** its part is searched for a pitch
   that starts again before it ended, **Then** each engine that does this is named in the engine list with the reason, and an
   engine that is not in the list fails the check with the line to add.
2. **Given** an engine in the list that no longer does this, **Then** the check fails and names the line to remove.
3. **Given** any of these parts, **When** it is exported and read back, **Then** it has the same number of notes per pitch; a note whose
   start or length differs is one that the export reported.
4. **Given** the exported file, **When** it is turned into a plan and the plan is built again, **Then** every note of the file is
   there with its start, length, pitch and velocity.

### Edge Cases

- The earlier active track no longer exists: the message says "a track that was removed".
- A click without a drag, a lasso or a new note being drawn while the track changes: handled like a drag.
- The song changes during a drag but the active track stays: as before, the drag is dropped.
- A refusal of the roll for any other reason, such as a locked note: its text appears in the Studio window's status bar too.
- An engine that makes no notes on the test song: it passes, and the check prints its name.
- An engine that refuses every seed of the test song: the check fails and names it, because nothing was checked.

## Requirements

### Functional Requirements

- **FR-001**: When the active track changes while a mouse button holds a gesture in the piano roll, the gesture MUST be given up with
  no change to the song and the selection from before the press.
- **FR-002**: The refusal MUST carry the code `pianoroll.active_track_changed` and a message naming both tracks by number and name.
- **FR-003**: The message MUST stay in the status line until the button is released or another status replaces it; pointer hints
  MUST NOT replace it while the button is held. With Alt+Up or Alt+Down, the new active track is named after it as today.
- **FR-004**: FR-001 MUST hold for every way the active track changes in the layered roll: its keys, the track list, another view,
  and removal of the track.
- **FR-005**: A check over all built-in engines MUST find every same-pitch overlap on the test song and compare the engines with a
  kept list, in both directions.
- **FR-006**: The same check MUST prove scenarios 3 and 4 of story 2 for every part.
- **FR-007**: No engine's notes, no export rule and no plan rule may change in this feature.
- **FR-008**: In the Studio window every refusal of the layered roll MUST also be shown as text in the window's status bar, with the
  same words. Until now only screen readers got it.

### Key Entities

- **Engine list**: one line per engine that repeats a sounding pitch by design, with a short reason.

## Success Criteria

- **SC-001**: In 100% of the tested track changes during a drag the song is unchanged and the message names both tracks.
- **SC-002**: 100% of the built-in engines are checked; 0 notes are lost between the engine, the file and the rebuilt plan.

## Assumptions

- "No engine emits overlaps" cannot be met by changing engines, because engine output is frozen; the acceptance text allows
  "remaining cases listed per engine", which is what is done.
- The list starts empty. The check can only be measured by running it, and no test runs in this build round; the first run prints the
  lines to add, if any. This is reported as open, not as done.
- Default settings, an eight-bar song in C major and 4/4 and seeds 1 to 3 are the sample; other settings can behave differently.
