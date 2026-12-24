# Feature Specification: MG-2432 Extends MG-311 Wireframes (Solo at the compact size, a held drag survives an unrelated song change)

**Feature Branch**: `spec/mg-2432-wireframes` (spec ahead; built later)
**Created**: 2026-12-23
**Status**: Draft
**Input**: Ledger MG-2432, Rule-8 addition to the passed MG-311 (source R8-159; units CX014-0149, CX014-0150). AC-1: show solo control compact width @ track-header [test-addition], test backlog.r8_159.ac01. AC-2: keep gesture state across view update @ piano-roll-screen [extension], test backlog.r8_159.ac02. Planted fault of each: MG-311 behaviour reverted to its passed state, so the ask fails.

## What is there at 5a4c65af3e

- MG-311 drew the five workspaces at a compact (1280x720) and a wide (1920x1080) size; its wireframes are drawings, and nothing checks the built studio against them at the compact size.
- The track header is the Tracks dock (lead ruling 2026-12-22): one row per track with the columns Track, Role, Mute, Solo, Lock, Program, Channel. The dock sits in a scroll area. MG-534's clip scan skips controls inside item views, so no check sees whether the Solo control of a row can be seen and used at the compact size without scrolling sideways.
- Every song change, also one on a track the person is not editing, redraws the piano roll and ends a held drag (MG-421). MG-2161 already refuses a drag that would land on another track.

## Clarifications

### Session 2026-12-23

- Q: What is "the track header"? → A: The Tracks dock rows (lead ruling 2026-12-22). The Arrange timeline's lane header is not part of this feature.
- Q: What is "compact width"? → A: MG-311's laptop size: the main window at 1280x720 logical pixels with the default layout. The wide size 1920x1080 is checked too, since a fix for one must not hide Solo at the other.
- Q: What does "shown" mean for a Solo control? → A: For every track row, once the list is scrolled up or down to that row, the whole Solo control lies inside the visible part of the Tracks dock with its horizontal scroll at the start, it is enabled, and pressing it (pointer or keyboard) solos that track.
- Q: Which song changes keep a held drag? → A: Lead ruling 2026-12-22: a change that leaves the edit scope's identity (focus or multi-track, and its tracks), the notes and lock state of every track in scope unchanged keeps the drag. Our addition, not the source's (kept by the lead 2026-12-23): a change of the tempo or metre map also ends the drag, since it moves where the notes are drawn. Every other change ends it as MG-421 says.
- Q: Does a change of an in-scope track's other settings (mute, solo, name, program, channel) end the drag? → A: No. Only its notes and its lock state count, with the scope and the tempo and metre map; hiding the track or making it not editable changes the scope and so ends the drag.
- Q: Which values of a note count as "its notes changed"? → A: Those the roll draws and the drag uses: start, length, pitch, velocity and lock, and which notes there are. A change of articulation only keeps the drag. (Builder's choice 2026-12-23, open to the lead.)
- Q: And the folded drum view (MG-1503)? → A: When another track brings a new drum row or removes one, the notes move under the pointer, so the drag ends, like a tempo change. (Builder's choice 2026-12-23, open to the lead.)
- Q: What happens when a kept drag is released? → A: It is applied to the song as it is then, as one edit and one undo step, exactly as a drag without the change in between.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Solo is at hand on a laptop screen (Priority: P1)

On a 1280x720 window a musician solos a track straight from the Tracks dock, without scrolling the dock sideways.

**Why this priority**: Solo is the first thing a musician uses to check a part, and a laptop is the usual screen.

**Independent Test**: the studio started offscreen at 1280x720 with a song of 13 tracks; each row's Solo control is inside the dock's visible area and soloing works by pointer and by keyboard.

**Acceptance Scenarios**:

1. **Given** the studio at 1280x720 with the default layout and a song of 13 tracks, **When** the Tracks dock is shown with its horizontal scroll at the start, **Then** every row's Solo control lies wholly inside the visible area and is enabled.
2. **Given** the same window, **When** the musician presses a row's Solo control or moves to it with the keyboard and presses Space, **Then** that track is soloed and the song changes by one revision.
3. **Given** the studio at 1920x1080, **When** the same checks run, **Then** they hold too.
4. **Given** a planted fault that puts the Solo column out of the visible area, **When** the test runs, **Then** it fails naming the row.

### User Story 2 - A drag is not lost to someone else's change (Priority: P1)

A musician holds a note drag on the active track while another track changes (for example an approved proposal for the drums). The drag goes on and lands where the musician releases it.

**Why this priority**: the work of the hand is lost through a change the person did not make.

**Independent Test**: the studio offscreen; a drag held on track A while track B (outside the scope) changes; then while track A changes.

**Acceptance Scenarios**:

1. **Given** a held drag of a note on track A in focus mode, **When** a note on track B (not in scope) is changed, **Then** the drag is still held, its preview stays where it was, and releasing it moves the note as one edit and one undo step.
2. **Given** a held drag on track A, **When** a note on track A changes, or track A is locked, or the scope changes (another active track, multi-track mode), **Then** the drag ends, the selection from before the press is restored and nothing is applied (MG-421).
3. **Given** a held drag on track A, **When** the tempo or metre map, the set of isolated bars (MG-1562) or the rows of the folded drum view
   (MG-1503) change, **Then** the drag ends as in scenario 2.
4. **Given** a planted fault where every song change ends the drag (MG-421 behaviour as passed), **When** the test runs, **Then** scenario 1 fails.

### Edge Cases

- A change that removes track B or adds a track outside the scope keeps the drag, since the scope and its tracks are unchanged.
- A drag held in multi-track mode keeps going only if every track in the scope is unchanged.
- Muting, soloing, renaming or changing the program or channel of the dragged track keeps the drag; hiding it or making it not editable ends it.
- Undo or redo pressed during a drag is a song change like any other: it keeps or ends the drag by the same rule.
- Isolated bars (MG-1562): a change of the isolated bars ends the drag, since it changes which notes are drawn; a song change that leaves them as they are is judged by the rule above.
- Storing the song (autosave) replaces the song object with an equal one: the drag is kept.
- A lasso or a note being drawn is no held drag: it ends with every song change, as before.
- A song with a duplicate note id, where the scene cannot be rebuilt, ends the drag.
- At the compact size, the Track column may shorten its names (with the full name in the tooltip and the spoken description), but Solo, Mute and Lock are never cut.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: At 1280x720 and 1920x1080 with the default layout, every Tracks dock row MUST show its Solo control wholly inside the dock's visible area without sideways scrolling, enabled, and usable by pointer and keyboard.
- **FR-002**: A test on the user's way (studio offscreen) MUST check FR-001 for a song of 13 tracks and fail, naming the row, when a Solo control is outside the visible area.
- **FR-003**: A song change that leaves the scope's identity and the notes and lock state of every track in scope unchanged, and leaves the tempo and metre map, the isolated bars and the rows of the folded drum view unchanged, MUST keep a held piano-roll drag, its preview and its selection.
- **FR-004**: Every other song change MUST end a held drag as MG-421 says (selection from before the press restored, nothing applied).
- **FR-005**: Releasing a kept drag MUST apply it to the current song as one edit and one undo step.
- **FR-006**: Tests on the user's way MUST cover FR-003 to FR-005 (kept case, each ending case of US2 scenarios 2 and 3) and fail under the planted fault of US2 scenario 4. Planted faults are patch files outside the repository, never a switch in the code.

### Key Entities

- **Held drag**: a pressed, not yet released note move or resize in the piano roll, with its preview and the selection from before the press.
- **Edit scope**: the tracks an edit may change and the mode (focus or multi-track); its identity is the mode and the ascending track list.

## Success Criteria *(mandatory)*

- **SC-001**: 13 of 13 rows show a usable Solo control at each of the two sizes.
- **SC-002**: 1 of 1 kept-drag case lands as one undo step; 7 of 7 ending cases (track A note, track A locked, other active track, multi-track mode, tempo change, isolated bars, new drum row) end the drag with nothing applied.
- **SC-003**: each of the two planted faults fails its test.

## Assumptions

- If the Solo control is already visible at both sizes, AC-1 adds the test only ([test-addition]); the layout is changed only if the test fails on the current build. The result is recorded in converge.md at implement.
- The MG-311 wireframe drawings and their check are not changed.
- No provider, no network, no holdout path, no Music folder. Size: about 3 h (AC-1 about 1 h, AC-2 about 2 h); AC-1 and AC-2 can be built apart.
