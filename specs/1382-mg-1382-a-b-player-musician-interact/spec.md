# Feature Specification: Compare and accept with the keyboard alone

**Feature Branch**: `feat/b1000-studio-1`

**Created**: 2026-12-12

**Status**: Draft

**Input**: MG-1382: with the A/B panel focused, the musician can switch sides, start and stop playback, and accept the
candidate using only the keyboard; each action has a listed shortcut and an accessible name, and accept asks for
confirmation before anything changes.

## Clarifications

### Session 2026-12-12

Answered with documented, reversible defaults (no owner question needed).

- Q: Does accept take the whole candidate or a part? → A: The whole candidate; a part stays in the decisions window.
- Q: Which version is accepted when side A is another candidate? → A: Always side B, and the question names it.
- Q: Is the question asked when the result is already known to be unsafe? → A: No; the reasons are shown instead (Edge Cases).
- Q: May the four keys work in the whole window? → A: No; only with the focus in the A/B panel, so Space and the other
  studio keys keep their meaning (FR-008).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Listen and switch from the keyboard (Priority: P1)

A musician who works without a mouse opens the A/B panel, plays, switches between the two versions and stops, with one
key combination for each action.

**Why this priority**: listening is the panel's main work, and only the switch had a listed shortcut.

**Independent Test**: focus the panel and press each shortcut once.

**Acceptance Scenarios**:

1. **Given** a loaded pair and the focus anywhere in the A/B panel, **When** the musician presses the play shortcut,
   **Then** the side they hear plays, and the same shortcut pauses it.
2. **Given** a playing side, **When** the musician presses the switch shortcut, **Then** the other side continues.
3. **Given** a playing side, **When** the musician presses the stop shortcut, **Then** the sound ends and the position
   returns to the start bar.

### User Story 2 - Accept the candidate from the keyboard (Priority: P1)

After listening, the musician accepts side B into the song they are working on, after one question that says what will
change.

**Why this priority**: accepting meant leaving the panel and finding the candidate again in another window.

**Independent Test**: press the accept shortcut, answer No, see that nothing changed; press it again and answer Yes.

**Acceptance Scenarios**:

1. **Given** an opened candidate, **When** the musician presses the accept shortcut, **Then** a question names the
   candidate, the branch that gets the new version and the number of changes, and "No" is the answer chosen at first.
2. **Given** that question, **When** the musician answers No or presses Escape, **Then** no version is added and the panel
   says that nothing changed.
3. **Given** that question, **When** the musician answers Yes, **Then** the branch gets exactly one new version that holds
   the candidate's changes, the candidate itself stays, and the panel names the new version.

### User Story 3 - Find the shortcuts (Priority: P2)

The musician looks up the four actions in the list of shortcuts and in the panel itself.

**Why this priority**: a shortcut that nobody can find doesn't help.

**Independent Test**: open the shortcut list and read the panel's line of shortcuts.

**Acceptance Scenarios**:

1. **Given** the studio, **When** the musician opens the list of shortcuts, **Then** switch, play or pause, stop and accept
   are each listed with their key.
2. **Given** a musician who set another key for one of the actions, **When** the panel is shown, **Then** it names that key.

### Edge Cases

- Nothing is loaded, or no candidate is opened: the accept action says what to do first and changes nothing.
- The candidate can't be accepted safely (a newer edit touched the same notes, a locked track): the reasons are listed, no
  question is asked and nothing changes.
- The candidate holds no change against the branch: the panel says so and nothing changes.
- The song has another version when the musician answers Yes: the acceptance is refused and the reason is shown.
- The musician has edits that could not be saved: the acceptance is refused before the question and says so, because a new
  version on top of them could cost those edits.
- The window or the panel is closed while the question is open: nothing changes and nothing more is shown.
- Another song or branch is opened while the question is open: the acceptance is refused and the reason is shown.
- The question is closed with Escape: that is the answer No.
- The song is open for reading only: the accept action is unavailable and says why.
- The question closes: the focus returns to where it was in the A/B panel, so the next shortcut works at once.
- The focus is outside the A/B panel: the four shortcuts do nothing there, and the studio's own keys keep their meaning.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: While the focus is in the A/B panel, one shortcut each MUST switch sides, play or pause, stop, and accept
  side B.
- **FR-002**: Each of the four shortcuts MUST appear in the studio's list of shortcuts with its own name, can be changed
  there like any other, and MUST be named in the panel in words.
- **FR-003**: Each of the four actions MUST also have a button with a spoken name and a description that names the key.
- **FR-004**: Accept MUST first work out the exact result without changing anything, and MUST then ask one question that
  names the candidate, the branch and the changes. "No" MUST be the answer chosen at first.
- **FR-005**: Only the answer Yes MAY change the song. It MUST add exactly one version, through the same checks for locks,
  newer edits and conflicts as the existing decisions window.
- **FR-006**: A refusal or the answer No MUST leave the song, the candidate and the playback pair unchanged, and the panel
  MUST state the outcome in words that assistive technology can read.
- **FR-007**: After an acceptance, the studio MUST show the new version without a further step.
- **FR-008**: None of the new shortcuts MAY take over a key that the studio window already uses.

### Key Entities

- **Candidate**: the stored version on side B.
- **Acceptance**: one new version on the musician's branch with the candidate's changes.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: The whole path (play, switch, stop, accept, confirm) is done with five key presses and no mouse.
- **SC-002**: Four of four actions are in the list of shortcuts, each with a spoken name.
- **SC-003**: After No, the number of versions is the same as before; after Yes it is one higher.
- **SC-004**: The existing checks of the A/B player and the list of shortcuts hold with the new rows added.

## Assumptions

- Accepting a part of a candidate stays in the decisions window; here the whole candidate is accepted.
- "The branch" is the one the musician is working on.

## Dependencies

The existing acceptance of stored candidates. Offline; no provider call.
