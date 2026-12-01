# Feature Specification: MG-525 Playback accessibility

**Feature Branch**: `525-mg-525-playback-accessibility`

**Created**: 2026-11-30

**Status**: Draft

**Input**: User description: "MG-525 Playback accessibility: Keyboard transport and accessible time/track status. Acceptance: Screen-reader labels, no moving focus on playback updates."

**Dependency and seams**: This feature depends on MG-524 and on the existing transport:

- MG-512: one shared transport.
- MG-513: musical position as bar.beat.tick.
- MG-527: keyboard action map.
- MG-528: focus regions.
- MG-529: accessible naming.

Space (Play/Pause) and period (Stop) already exist. This feature fills the remaining gaps: moving the playhead from the keyboard, and a status that announces time and track without taking focus.

## Clarifications

### Session 2026-11-30

These were resolved autonomously as documented, reversible defaults under the worktree agent rules. None of them is an owner approval.

- Q: Which keys move the playhead? → A: Ctrl+Home returns to the start, and `[` / `]` move to the previous or next bar. These keys are free in the action map and do not clash with editing. Text fields still type `[` and `]`, because a text field takes printable keys before window shortcuts. Alt+Left and Alt+Right were rejected because Windows reserves them for back and forward navigation.
- Q: What is the exact status text? → A: "<State> · bar <b>, beat <n> of <total> · track <name>", for example "Playing · bar 3, beat 1 of 8 · track Keys". When an audition holds the transport, the owner's name replaces the bar text. With no song it reads "Stopped · nothing to play". Plain words are used because a screen reader reads "3.1.0" badly.
- Q: How are announcements throttled? → A: The text refreshes every 250 ms while playing. An announcement goes out when the text changed and either the state changed or at least 1,000 ms have passed since the last announcement. An announcement is an accessibility NameChanged event on the field; on Announce position it is also a status-bar message.
- Q: What does a bar step do when the song is not loaded? → A: It loads the song paused at the target bar, which is logical playback, so nothing sounds. The status says "Paused · bar 2 ...".
- Q: Which track is "active"? → A: The piano roll's active track. When no track is active, the status reads "no track".

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Control playback from the keyboard (Priority: P1)

The musician plays, pauses and stops the song with Space and period. They return to the start with Ctrl+Home. They step the playhead back and forward by one bar with `[` and `]`, and the song keeps playing if it was playing. All of these are Transport menu commands with access keys, and the keyboard reference lists them.

**Why this priority**: Without these commands, a keyboard-only musician cannot move around the song.

**Independent Test**:
1. Load a song of 8 bars at 120 BPM in 4/4, so one bar lasts 2 s.
2. Play it, then pause. Press `]` twice: the position is bar 3.
3. Press `[` once: bar 2.
4. Press Ctrl+Home: bar 1.
5. Press `[` at bar 1: the position stays at bar 1.

**Acceptance Scenarios**:

1. **Given** the song is paused at bar 2, **When** `]` is pressed, **Then** the position is the start of bar 3.
2. **Given** the song is playing, **When** `]` is pressed, **Then** it is still playing, from the start of the next bar.
3. **Given** nothing has been played yet, **When** `]` is pressed, **Then** the song is loaded paused at the start of bar 2 and the status says so. Nothing starts sounding.

---

### User Story 2 - Accessible time and track status (Priority: P1)

A status field in the status bar always shows the transport state, the position as bar.beat, the total number of bars, and the active track, for example "Playing · bar 3, beat 1 of 8 · track Keys". A screen reader can reach it. It never takes keyboard focus.

**Why this priority**: The acceptance criteria name screen-reader labels.

**Independent Test**: The field has an accessible name that equals its text, and a description "Transport status". Its focus policy is none. Its text follows play, pause, stop and moves of the playhead, and it follows a change of the active track.

---

### User Story 3 - Updates never move focus or chatter (Priority: P1)

While the song plays, the status field updates its text at least once per second. These updates never move keyboard focus, whether focus is in the track list, the piano roll, the keyboard strip or a dialog. Assistive technology is notified only when the text changes, and while playing at most once per second. A change of state (play, pause or stop) is announced at once.

**Why this priority**: The acceptance criteria state "no moving focus on playback updates".

**Independent Test**:
1. Put focus on the track panel.
2. Play and run 3 s of updates.
3. The focused widget is unchanged throughout.
4. The number of announcements is at most 1 per second of play time, plus 1 for each change of state.

---

### User Story 4 - Ask where you are (Priority: P2)

Transport > Announce position (Ctrl+Shift+Space) announces the current status once, on demand, without moving focus. This helps a screen-reader user who has turned off live updates.

### Edge Cases

- **Empty song**: the status reads "Stopped · nothing to play". The bar-step commands report that there is nothing to play.
- **An audition or candidate holds the transport**: the status names that owner ("Playing · instrument preview"). The bar steps act only on the song.
- **The song changes length while paused**: the total number of bars updates the next time the status refreshes.
- **Reduced motion is on (MG-528 view option)**: no effect. The status is text.
- **The window is minimised**: updates continue but announce nothing new until the text changes.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Transport MUST offer these commands, each with an access key, listed in the keyboard reference:
  - Return to start (Ctrl+Home)
  - Previous bar (`[`)
  - Next bar (`]`)
  - Announce position (Ctrl+Shift+Space)
- **FR-002**: The bar steps MUST move the song playhead to a bar boundary, clamped to the song, and keep playing if the song was playing.
- **FR-003**: A transport status field MUST show the state, the bar.beat position, the total number of bars and the active track. It MUST expose its text as its accessible name and "Transport status" as its description.
- **FR-004**: The status field MUST NOT accept focus. No playback update MUST change the focused widget.
- **FR-005**: While playing, the status text MUST refresh at least once per second. Announcements MUST happen only when the text changes, at most once per second while playing, and immediately on a change of state. When idle, the refresh only recomputes the text and announces nothing unless it changed.
- **FR-006**: Announce position MUST send one announcement of the current status on demand.
- **FR-007**: None of this MUST change the song or its history.

### Key Entities

- **Transport status**: the owner, state (playing, paused or stopped), position (bar, beat), total bars and active track name.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 100% of the playback updates in a 3-second run leave the focused widget unchanged.
- **SC-002**: The number of announcements is at most (play seconds + state changes + 1).
- **SC-003**: The status text matches the transport position to the beat after every keyboard transport command.
- **SC-004**: The new commands have 0 key conflicts in the action map, and every one of them is listed in the keyboard reference.

## Assumptions

- Announcements use the platform accessibility events that Qt exposes. No particular screen reader's speech is claimed or measured; listening with NVDA or Narrator is owner-pending.
- `[` and `]` are window shortcuts. Text fields keep these characters for typing, because a text field takes printable keys before window shortcuts.
- A bar step while the song is not loaded loads it paused (logical playback). It does not start sound.
