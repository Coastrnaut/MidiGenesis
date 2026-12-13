# Feature Specification: Duplicate a section beside a locked drum track, in a small window

**Feature Branch**: `feat/b1000-studio-edit-1`

**Created**: 2026-12-12

**Status**: Draft

**Input**: MG-2936 (ledger AC-1): "Refuse mutation of locked track and keep preview ephemeral until Apply.; preview/apply
reachable with the small panel collapsed at 1280x720". Addition to MG-437. Test only. The button that applies is called Commit.

## Clarifications

### Session 2026-12-12

Answered with documented, reversible defaults (no owner question needed).

- Q: Which button is "Apply"? → A: Commit; the panel has no other button that applies.
- Q: What does "collapsed" mean? → A: Folded with the right panel area.
- Q: Must both buttons be visible without scrolling? → A: No; scrolling inside the panel is enough.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A locked drum track stops the duplicate (Priority: P1)

A musician has locked the drums and duplicates the chorus. The copy would move every later drum note, so the studio refuses,
names the drum track and changes nothing, although the other tracks are not locked.

**Why this priority**: a lock that holds for a move but not for a duplicate would be worthless; only the move is checked today.

**Independent Test**: a song with a locked drum track and an unlocked track; preview the duplicate; compare song and history.

**Acceptance Scenarios**:

1. **Given** a locked drum track with notes in and after the section, **When** the person previews "Duplicate after itself", **Then**
   there is no preview, the text names the drum track, Commit cannot be used, and song and history are unchanged.
2. **Given** the same song, **When** the person chooses that notes stay in place, **Then** the duplicate is allowed and no note of
   any track changes.
3. **Given** the drums are not locked, **When** the person previews the duplicate, **Then** the song and the history are unchanged
   until Commit; Commit adds one history step.

### User Story 2 - Preview and Commit in a small window (Priority: P1)

A musician works in a window of 1280x720 and has folded the right panels away. Opening the section panel brings Preview and
Commit back within reach.

**Why this priority**: a panel whose buttons lie outside a small window cannot be used at all.

**Independent Test**: 1280x720, open the panel, scroll to both buttons, fold, open again.

**Acceptance Scenarios**:

1. **Given** a window of 1280x720, **When** the person opens the section panel, **Then** Preview and Commit can each be seen in
   full, at most after scrolling inside the panel, and the window keeps its size.
2. **Given** a preview is shown and the right panels are folded away, **When** the person opens the section panel again, **Then** both
   buttons are within reach, the preview is still the same, and nothing was changed by folding.
3. **Given** that preview, **When** the person uses Commit, **Then** the song is exactly the previewed one, one history step later.

### Edge Cases

- A display scale of 150 or 200 percent: the same checks run at each scale the layout test already uses.
- Folding is not an answer to the preview: it neither commits nor discards it.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: A test MUST preview a duplicate beside a locked drum track and MUST check refusal, the named track, the unavailable
  Commit, the unchanged song and the unchanged number of history steps.
- **FR-002**: The test MUST check the same duplicate with notes staying in place, and the duplicate without the lock.
- **FR-003**: A test MUST open the panel in a 1280x720 window, MUST reach Preview and Commit in full, MUST fold the right panels and
  MUST reach both again after opening the panel.
- **FR-004**: The test MUST check that the preview survives folding, changes nothing before Commit, and is what Commit applies.
- **FR-005**: The program itself MUST NOT change, unless a test shows a fault when it is run. A wrong remark in the source may be
  corrected.

### Key Entities

- **Preview**: the result of the duplicate, shown but not part of the song.
- **Small panel**: the section panel in the right panel area of the studio.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: Refused duplicates that change the song or add a history step: 0.
- **SC-002**: Buttons out of reach at 1280x720: 0 of 2, before and after folding, at every scale checked.
- **SC-003**: Differences between the preview and the committed song: 0.

## Assumptions

- "Collapsed" means folded with the panel area, the only way the studio has to collapse this panel.
- "Reachable" allows one command to open the panel and scrolling inside it.

## Dependencies

MG-437 (section panel), MG-402 (folding and small windows).
