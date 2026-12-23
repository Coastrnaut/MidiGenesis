# Feature Specification: MG-1563 Proposal bar from the keyboard, double-click a ghost note to switch track, key audition while busy

**Feature Branch**: `spec/mg-1563-roll-interact` (spec ahead; built later)
**Created**: 2026-12-23
**Status**: Draft
**Input**: Ledger MG-1563 (CAP-0196, R7-G119). AC-1 test backlog.cap_0196.ac01_proposal_bar_keyboard_activation; AC-2 (AC-3 merged) backlog.cap_0196.ac02_double_click_ghost_activates_track; AC-4 (AC-5 merged) backlog.cap_0196.ac04_key_audition_while_busy.

## What is there at 5a4c65af3e (refute first)

- None of the three tests is registered.
- AC-1: while a selection proposal waits, the studio shows a proposal bar in the status bar with "Accept proposal" and "Discard proposal" buttons (MG-3575, src/gui/mainwindow.cpp:2427-2452). The comment there says they are buttons, not menu actions; no key reaches them except by tabbing into the status bar, which the studio does not document or test. Open.
- AC-2: the roll handles a double-click only with Shift (seek, src/gui/pianoroll_raster.cpp:444-454). A plain double-click falls through to the base class: the first click of it can add a note on the active track in draw mode. Ghost (non-active) notes are never hit targets for activation. Open.
- AC-4: key audition (src/gui/key_audition.h, MG-520) claims the studio's single playback owner and renders a one-note song before it sounds. Pressing a key while the song plays takes the transport, so the song stops, and a key pressed while a render runs waits for it. Open.

## Clarifications

### Session 2026-12-23

- Q: Which "bar of a proposal" is meant? → A: Our reading (reversible default; the source rows are not in the repository): the proposal bar the studio shows while a proposal waits (the MG-3575 Accept/Discard bar). "Each bar" = each control on it. Keyboard activation = a key for each (Accept: Alt+Shift+A, Discard: Alt+Shift+D, shown in the buttons' tooltips and the key reference) that works while the roll has focus, plus normal focus and Space/Enter on the buttons.
- Q: Why not Ctrl+Enter and Ctrl+Backspace? → A: The roll already uses them: Ctrl+Enter adds a note after the cursor (pianoroll_raster.cpp:1675) and Backspace with any modifier deletes the selection (1643). Alt+Shift+A and Alt+Shift+D are unused in src/gui at 5a4c65af3e; the MG-527 conflict test must still pass with them.
- Q: Which double-click activates? → A: A plain left double-click on a note of a visible, editable, non-active track. It makes that track active, the mode text names it, the song revision is unchanged, and the next click edits that track. The first click of the double-click must not add or change a note. A double-click on a locked or hidden track's note does nothing but show a status line naming the reason.
- Q: How can the first click of a double-click on a ghost note avoid adding a note in draw mode? → A: In draw mode a press on a note of another visible track adds nothing (that spot counts as taken for drawing); no click is delayed. Outside draw mode a single click on a ghost note keeps today's behaviour.
- Q: How is "within one audio buffer" proven? → A: With a test audio sink: the key's sound starts in the first buffer the sink pulls after the press, while a render is pending and while a song plays; the song's buffers keep coming (no stop); after release the next buffer has no key sound. No real speaker claim (owner-pending, as for every audio check).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Accept or discard a proposal without the mouse (Priority: P1)

**Independent Test**: cap_0196.ac01 in the studio test program, on a real proposal through the main window.

1. **Given** a waiting proposal and focus in the roll, **When** the musician presses Alt+Shift+A, **Then** the proposal is accepted exactly as the Accept button does (same status line, same revision step).
2. **Given** a waiting proposal, **When** Alt+Shift+D, **Then** it is discarded and the song is unchanged.
3. **Given** no proposal, **When** either key, **Then** nothing changes and the status line says there is no proposal.
4. **Given** focus on a button of the bar, **When** Space or Enter, **Then** it acts as a click.
5. **Given** a planted bar whose key route is removed, **Then** scenario 1 fails.

### User Story 2 - Double-click a ghost note to work on its track (Priority: P1)

**Independent Test**: cap_0196.ac02 on the layered roll with two tracks.

1. **Given** track A active and a ghost note of track B, **When** double-click it, **Then** B is active, the mode text names B, the revision is unchanged and the note count is unchanged.
2. **Then** the next click in draw mode adds the note on B.
3. **Given** B locked or hidden, **Then** A stays active and a status line names the reason.
4. **Given** a planted handler that lets the first click add a note, **Then** scenario 1 fails on the note count.

### User Story 3 - Hear a key while the song plays or renders (Priority: P2)

**Independent Test**: cap_0196.ac04 with a test audio sink.

1. **Given** a playing song, **When** a key is pressed, **Then** its sound is in the next pulled buffer and the song's playback continues (position advances, not stopped).
2. **Given** a render pending, **When** a key is pressed, **Then** the sound starts in the next buffer without waiting for the render.
3. **When** the key is released (or focus is lost, Escape, hide), **Then** the next buffer has no key sound and no note is left on.
4. **Given** a planted audition that takes the playback owner (today's path), **Then** scenario 1 fails.

### Edge Cases

- Two keys pressed quickly: one key sounds at a time (unchanged MG-520 rule).
- The song stops while a key is held: the key keeps sounding until released.
- Double-click on empty space: unchanged behaviour (no activation).
- Draw mode, single click on a ghost note: no note is added (see Clarifications).

## Requirements *(mandatory)*

- **FR-001**: Accept and Discard of a waiting proposal MUST each have a key that works from the roll, with the same effect and status lines as the buttons.
- **FR-002**: A plain double-click on a visible, editable, non-active track's note MUST make that track active without any song change.
- **FR-003**: Key audition MUST start within one buffer of the press, without claiming the playback owner and without a render, while the song plays or a render is pending, and MUST stop on every existing stop path.
- **FR-004**: Each AC MUST have a test on the user's way (main window, roll, keyboard strip) with a planted fault in the test.

## Success Criteria *(mandatory)*

- **SC-001**: the three ledger tests pass; each planted fault is caught (3 plants).
- **SC-002**: the existing proposal, roll and key-audition tests (tests/gui/test_key_audition.cpp, test_layered_roll_audition_bridge.cpp and the MG-3575 tests) pass unchanged.

## Assumptions

- AC-1 reading is ours (see Clarifications); the lead may name another bar.
- AC-4 needs a live, owner-free audition voice beside playback. That is the largest part; proposed split: part A = AC-1 and AC-2 (about 2.5 h), part B = AC-4 (about 3.5 h, over the 3-hour rule on its own if the transport needs a mixing path).
- Offline, no provider, no song or file change from auditioning.
