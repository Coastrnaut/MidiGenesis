# Feature Specification: The album panel plays the selected boundary range

**Feature Branch**: `feat/mg-3940-3946-studio-parts`
**Created**: 2026-12-22
**Status**: Draft
**Input**: User description: "MG-3946 Studio: album panel plays the selected boundary range (core: analysis/boundary_report.h,
cli studio album boundaries; MG-1422 split from passed core work 7ba42a2184). AC-1: selecting a boundary row plays from
its start to its end only | AC-2: the range matches the core boundary report | AC-3: playback with no audio device is
refused with a message; offscreen test."

## Clarifications

### Session 2026-12-22

Autonomous run (lead's standing rule: recommended option taken, recorded here, reversible).

- Q: What does the boundary list show before the person selects a track? → A: One line, "Select an album track to list
  its boundaries."; nothing is chosen for the person and nothing plays. (Lead, 2026-12-23: that also holds when a list gets
  the focus, by Tab or when the window opens. The arrow keys, Home, End, Enter and a click choose and play as below.)
- Q: Does every change of the selected boundary row play, including moving through the rows with the arrow keys? → A:
  Yes: selecting a row (click or keyboard) plays it; Enter on the selected row plays it again from its start.
- Q: Which clock decides the range's end? → A: The core play range's own times: the length is its end time minus its
  start time (the song's tempo map), and the excerpt starts at 0, so the stop comes at that length.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Hear the bars around a section boundary (Priority: P1)

A musician shaping an album wants to hear how one track moves from one section into the next. MG-1422 gives, for one
album track, the list of its section boundaries (declared by the plan, and proposed where the music changes most) and,
for a chosen boundary, the bars played around it: by default two bars before the boundary and two from it on
("the play range"), with the notes that start in those bars. Today only the `studio album boundaries` command shows
this. The album panel now lists the boundaries of the selected track, and selecting one plays exactly its play range
through the studio's player, from the range's first beat to its end, and then stops.

**Why this priority**: the range exists only as numbers on the command line; the musician cannot hear it in the studio.

**Independent Test**: For an album track whose song has sections, the boundary list equals the core report row for
row; selecting row k loads exactly the core's excerpt of play range k, starts playing at its start, and stops at its end.

**Acceptance Scenarios**:

1. **Given** an album whose track "one" has a song with sections, **When** the person selects track "one", **Then** the
   boundary list shows one row per entry of the core boundary report of that song, in its order, each reading
   "<k>. <declared|proposed> boundary at bar <b>" followed, for a declared one, by ": <section before> to <section
   after>", and by ", novelty <value to 2 decimals>" or ", no novelty reading".
2. **Given** that list, **When** the person selects row k, **Then** the panel plays the core play range of boundary k
   (first bar, last bar, start and end time as the core gives them) and the panel's status reads "Playing boundary <k>:
   bars <first> to <last> of track <id>."
3. **Given** a range that is playing, **When** the playhead reaches the range's end, **Then** playback stops; nothing
   after the range's last bar is heard.

---

### User Story 2 - No audio output, no playback (Priority: P1)

Without an audio output device nothing can be heard. The panel says so and loads nothing, so the studio's player and
whatever it holds stay as they were.

**Independent Test**: With the device check reporting no output, selecting a row loads nothing into the player and the
status gives the refusal message.

**Acceptance Scenarios**:

1. **Given** no audio output device, **When** the person selects a boundary row, **Then** the status reads "Not played:
   no audio output device is available. Connect or turn on an audio output, then select the boundary again.", the
   player's owner and loaded material are unchanged, and nothing plays.
2. **Given** a panel with no studio player at all (for example a panel opened outside the studio window), **When** a row
   is selected, **Then** the same refusal is shown.

### Edge Cases

- A track with no music yet, or no album: the boundary list holds one plain line saying why ("Track <id> has no music
  yet" / "No album yet") and no row can be played.
- A song with no section boundary and no proposal: the list reads "No boundaries in track <id>".
- A range clamped at the song's start or end: the core already clamps it; the panel plays the clamped range and the
  status adds " (clamped at the song's edge)".
- A new song version or album change while a range is loaded: the boundary list is rebuilt from the new version and the
  loaded range is released, so a stale range is never resumed.
- Selecting the same row again (Enter) plays the range again from its start.
- Before a track is selected the list reads "Select an album track to list its boundaries."

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The album panel MUST show a named list "Section boundaries of the selected track" for the album track the
  person selects in the track list, built from the core boundary report of that track's song version (the same song
  `studio album boundaries --track ID` reads), one row per report entry in its order, worded as in User Story 1.
- **FR-002**: Selecting row k MUST take the core play range of boundary k with the default range (two bars before the
  boundary, two from it on) and play the core's excerpt of that range (the notes that start inside it, with time 0 at
  the range's first beat) through the studio's one player, from its start.
- **FR-003**: Playback MUST stop when the playhead reaches the range's length (its end time minus its start time, as the
  core gives them); nothing past the range is played. A note that starts inside the range and lasts past its end is cut
  by that stop, and the release tail after it is not played. When the excerpt's sound ends before that point (the last
  bars of the range hold no note), playback has ended there and the panel's watch ends with it.
- **FR-004**: The played range MUST equal the core's: the panel shows first bar, last bar and the clamped note from the
  core play range, and the excerpt it plays is the core's excerpt for that range.
- **FR-005**: Before loading anything the panel MUST check that an audio output exists. With none (or with no studio
  player), it MUST show "Not played: no audio output device is available. Connect or turn on an audio output, then
  select the boundary again." and load nothing. A device failure reported by the player when it starts MUST give the same
  message, and the panel releases what it loaded. The check runs before the panel claims the player, so a refusal
  never replaces what another part of the studio holds.
- **FR-007**: When the song version or the album changes, the boundary list MUST be rebuilt and a range the panel loaded
  MUST be released. When another part of the studio takes the player while the range plays, the panel stops watching
  for the range end and its status reads "Stopped: another part of the studio is using the player."
- **FR-006**: The panel MUST write nothing: the song, its versions and the album are only read. It sends nothing.

### Key Entities

- **Boundary row**: number, declared or proposed, bar, sections before and after (declared only), novelty or none.
- **Play range**: first bar, last bar, start and end time, clamped flag, from the core.
- **Excerpt**: the core's notes of the range with time 0 at its start.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: For a planted album track, the boundary rows equal the core report row for row (count, order, kind and
  bar).
- **SC-002**: Selecting each row plays the core range: the panel's first and last bar equal the core's, the loaded
  material equals the core excerpt, and playback stops once the playhead reaches the range's length.
- **SC-003**: With no audio output, 0 materials are loaded and the refusal message is shown.
- **SC-004**: The existing album panel test passes unchanged.

## Assumptions

- The studio window gives the panel its one player (MG-512); the panel takes it as an audition, so another audition on
  the same player is replaced, as two auditions never share the player.
- The default range (two bars around) is used; choosing another width stays with the command (`--around`).
- The core boundary report, play range and excerpt (MG-1422) are used as they are; no core change.
- Listening checks on real speakers are the owner's; tests use the player's silent logical mode and a device check seam.
