# Feature Specification: MG-396 Global transport

**Feature Branch**: `worktree-agent-ae993ddbb57e86810` (spec directory `396-mg-396-global-transport`)

**Created**: 2026-12-01

**Status**: Draft

**Input**: User description: "MG-396 Global transport: Common play/pause/stop, seek, loop, BPM, key, meter and position. Define prioritized user journeys, functional and nonfunctional requirements, non-goals, error states, data ownership and acceptance: Shared across workspaces and survives view changes. Preserve existing functionality and approved Round 3 decisions."

**Context**: The studio has one transport (MG-512) shared by song playback, instrument preview and candidate
audition, reachable today through Transport > Play/Pause (Space) and Stop (period). The Studio 2.0 shell
(`--shell=studio2`, MG-393..MG-395) needs that transport visible in its header in every workspace (MG-309 IA global
header): play/pause, stop, return to start, loop, a position control and the position, tempo, key and meter at the
playhead. Switching workspace or level must never stop, restart or rewind it.

## Clarifications

### Session 2026-12-01

Autonomous run: documented reversible defaults, not owner approvals. No owner blockers identified.

- Q: Are tempo, key and meter editable from the transport bar? → A: No; they are shown (at the playhead) and read-only here. Editing tempo, key and meter belongs to the song editors (section inspector, harmony lane; MG-398 context inspector later) so every change stays one document step with lock checks.
- Q: What does Loop loop? → A: The bar range selected in the classic timeline when there is one, otherwise the whole song rounded up to the end of its last bar; Loop needs the song loaded in the transport (refused with a reason otherwise) and toggles off when pressed again.
- Q: How is "survives view changes" demonstrated without a sound device? → A: With the logical transport (no device): the bar is one widget in the header, never inside a page; tests switch through all workspaces and both levels while playing and check the same bar object, play state, non-decreasing position and readout; actual audio output is owner-pending.
- Q: Which entry points share one command path? → A: Play/Pause and Stop become dispatcher commands (`actionPlay`, `actionStop`) in both shells with keys unchanged (Space, period); the shell adds `actionTransportToStart` and `actionTransportLoop` (Ctrl+L) in the Transport menu; the header buttons dispatch the same commands.
- Q: What does the position show when something other than the song is playing (instrument preview, candidate audition)? → A: The owner in words and the song start position; song-only controls (seek, loop) are disabled.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - One transport in every workspace (Priority: P1)

The musician presses Play in the header, moves between Compose, Edit, Arrange, Analyze and History and between Simple
and Professional; the song keeps playing, the position keeps moving and the same transport controls are visible.

**Why this priority**: The acceptance of this feature.

**Independent Test**: Start playback, switch through all workspaces and both levels; the header bar is the same
object, the transport keeps playing, the position never goes back, and the readout stays current.

**Acceptance Scenarios**:

1. **Given** the song is playing, **When** any workspace or level is shown, **Then** playback continues and the bar
   shows the moving position.
2. **Given** Stop was pressed in one workspace, **When** another workspace is shown, **Then** the transport is stopped
   there too.

---

### User Story 2 - Play, pause, stop, return to start, seek (Priority: P1)

Buttons and keys play, pause, stop and return to the start; the seek control moves the playhead of the loaded song.

**Independent Test**: Each button dispatches the same command as the menu and its key; seek changes the position;
return to start sets it to the beginning.

---

### User Story 3 - Position, tempo, key and meter at the playhead (Priority: P1)

The bar shows the position as bar.beat.tick and the tempo, key and meter in force at the playhead, following tempo,
key and meter changes in the song.

**Independent Test**: For songs with tempo, meter and key changes, the readout at many positions equals an
independent calculation.

---

### User Story 4 - Loop (Priority: P2)

Loop repeats the selected bars, or the whole song, and is shown as on with its range.

**Independent Test**: Turning Loop on sets the transport loop to the expected range; off clears it; refused with a
reason when the song is not loaded.

### Edge Cases

- No song loaded or another owner playing: seek and loop disabled; readout says what is loaded.
- Empty song: Play says there is nothing to play (existing behaviour); Loop refused with a reason.
- The song changes while loaded: the readout says the loaded audio is stale (press Play to hear the current version).
- Playback never starts by itself on workspace or level change, after composing, or on reopen.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The Studio 2.0 header MUST hold one transport bar (outside the workspace pages) with Play/Pause, Stop,
  Return to start, Loop, a seek control, and position, tempo, key, meter and state readouts, each with a spoken name.
- **FR-002**: Play/Pause and Stop MUST run through the shared command dispatcher from menu, keys and buttons (both
  shells), keys unchanged; Return to start and Loop (Ctrl+L) MUST be Transport menu commands in the Studio 2.0 shell.
- **FR-003**: Workspace and level changes MUST NOT change the transport state, owner, loaded material or position.
- **FR-004**: The readout MUST show the playhead position (bar.beat.tick) and the tempo, key (latest key change at or
  before the bar) and meter at that position; for other owners the song start is shown with the owner named.
- **FR-005**: Seek and Loop MUST act only on the loaded song; otherwise they are disabled or refused with a reason.
- **FR-006**: Loop MUST use the selected bar range when present, else the whole song rounded up to whole bars, and
  toggle off when on.
- **FR-007**: Playback MUST start only on an explicit Play.

### Non-Goals

- Editing tempo, key or meter from the bar; count-in, metronome, recording; audio device selection; the project header
  (MG-397).

### Key Entities

- **Transport readout**: state, owner, position, playhead tick, tempo, key, meter, loop text, stale flag (derived).

### Data ownership

The transport state belongs to the single transport service; the readout is derived and never saved. The song is
read, never changed, by the bar.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: Across 10 workspace/level switches during playback, 100% keep the same bar, the playing state and a
  non-decreasing position.
- **SC-002**: The readout equals an independent calculation at 2,000 random positions over 40 random tempo/meter maps.
- **SC-003**: Every transport button produces the same result as its menu command and key (4 commands).
- **SC-004**: All existing transport tests pass unchanged.

## Assumptions

- The rendered song audio starts at tick 0 of the song's tempo map (as used by the MG-513 musical position).
- The bar selection used by Loop is the classic timeline's bar selection (kept in the Edit workspace).
