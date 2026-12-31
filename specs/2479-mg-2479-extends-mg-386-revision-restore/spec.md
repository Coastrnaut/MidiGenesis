# Feature Specification: Browse and audition history without disturbing playback (MG-2479, extends MG-386)

**Feature Branch**: `feat/spec-ahead-2`

**Created**: 2026-12-22

**Status**: Draft

**Input**: Ledger MG-2479 (rule-8 addition to the passed MG-386 revision restore; source R8-206, units CX013-0308, CX014-0153). AC-1: browse history while playback continues @ revision-history, test backlog.r8_206.ac01. AC-2: preview a prior revision through the transport @ revision-history, test backlog.r8_206.ac02. Each fails on a planted copy where MG-386 behaviour is reverted to its passed state.

## Clarifications

### Session 2026-12-22

Decided with documented defaults under the standing rule for autonomous work (no owner question).

- Q: What is "the playback position" that must survive browsing? → A: The transport's song tick and play/stop state as the studio holds them; the library part receives and returns it as a plain value (tick, playing), so the check is a comparison of that value before and after (FR-001, FR-003).
- Q: Does an audition count as an undo step or a version? → A: No: it is neither a version, an undo step nor a draft; the song's undo depth is part of the unchanged check (FR-002).
- Q (2026-12-31): Which number does the label give? → A: The version's own number in the song, as the other version messages
  do. It counts over all branches, so numbers on one branch may have gaps.
- Q (2026-12-31): Which branch does the label name when the version lies on another one? → A: The version's own branch.
- Q (2026-12-31): Can an old version be heard when the current one is damaged? → A: Yes; only the version heard has to be
  readable. Ending the audition then gives the existing error for the current version.
- Q (2026-12-31): Which versions does the before/after check count? → A: Those of every branch, which includes the branch's own
  (FR-001) and also catches a version stored elsewhere. Events, decisions and drafts are compared by the test itself.
- Q: Can the person edit while auditioning? → A: Edits apply to the current song, never to the auditioned version; the audition keeps playing the old version until it ends (Edge Cases).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Browse history while the song keeps playing (Priority: P1)

The song is playing. The musician opens the version history to look for an earlier take. Browsing the list and reading each
version's summary (MG-386 preview) must not stop, restart or move the playback of the current song, and must not change the
song, its branch head or the active branch.

**Why this priority**: AC-1; looking back must not interrupt listening.

**Independent Test**: A planted workspace with 4 versions. While a playback position is recorded, the history list and the
preview of each earlier version are read. Afterwards the document's song, branch head, active branch and the recorded
playback position are unchanged, and nothing was written. A planted browse that restores (writes a version) or resets the
position is rejected by the check.

**Acceptance Scenarios**:

1. **Given** a playing song and its history, **When** the musician browses and previews earlier versions, **Then** playback position, song, head and branch are unchanged and nothing is written.

---

### User Story 2 - Listen to an earlier version through the transport (Priority: P1)

The musician chooses "Listen" on an earlier version. The transport plays that version's music, clearly labelled ("Listening to
version 2 of main, saved ..."), while the song itself stays at its current version. Stopping the audition returns the transport to
the current song at the position it had. Restoring stays a separate, explicit choice (MG-386).

**Why this priority**: AC-2; hearing a version before restoring it is the point of browsing.

**Independent Test**: An audition of version 2 yields exactly version 2's music and a label naming it; the document's song is
still the head; ending the audition yields the head's music and the saved position. A planted audition that loads the old version
into the document is rejected.

**Acceptance Scenarios**:

1. **Given** a song at version 4, **When** the musician auditions version 2, **Then** the transport receives version 2's music with its label, and the song, head and undo history are unchanged.
2. **Given** an audition, **When** it ends, **Then** the transport receives the current song and the position saved when the audition began.

### Edge Cases

- Auditioning the current head: allowed; the label says it is the current version.
- An unknown or unreadable version: the audition is refused with the existing restore errors; the transport keeps playing the song.
- A new commit (from the person or another front end) during an audition: the audition continues; ending it returns to the new head.
- A read-only window: browsing and auditioning are allowed (they write nothing).
- An edit during an audition: it applies to the current song only; the audition keeps playing the old version until it ends.
- Stored projects replay unchanged: nothing is stored by browsing or auditioning.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001** (AC-1): Browsing the history and previewing a version MUST NOT change the song, the branch head, the active branch, the undo history or the playback position, and MUST write nothing: the branch's version count, every branch head, the checkpoints and the decisions are the same before and after.
- **FR-002** (AC-2): An audition of a version MUST give the transport exactly that version's music and a label naming the version (branch, number, save time), without changing the song or its history.
- **FR-003** (AC-2): Ending an audition MUST give the transport the head's music as read at the end (a commit during the audition is included) and the playback position saved when the audition began.
- **FR-004**: An audition MUST be refused for an unknown or unreadable version with the existing restore error codes (ws.restore.unknown, ws.blob.*, ws.envelope.*, ws.version.content, ws.service.branch), leaving playback as it was.
- **FR-005** (AC-1, AC-2): The tests MUST include planted copies the oracle rejects: a browse that writes or resets the position, and an audition that loads the old version into the song. Both are rejected by the same before/after comparison of the FR-001 state (song head token, branch, undo depth, position, version count).
- **FR-006**: The history window controls and the transport wiring are delivered by the split MG-2479-gui.

### Key Entities

- **Audition**: a read-only playback source for one version: its music, its label and the position to return to.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: After browsing 4 versions and previewing 3, 0 versions are written and song, head, branch, undo depth and position are unchanged (test `backlog.r8_206.ac01_browse_keeps_playback_and_song`).
- **SC-002**: Auditioning version 2 of 4 yields version 2's music with its label; ending it yields the head's music at the saved position; the song is unchanged throughout (test `backlog.r8_206.ac02_audition_prior_version`).
- **SC-003**: 2 of 2 planted copies are rejected (tests `backlog.r8_206.ac01_planted_browse_rejected`, `backlog.r8_206.ac02_planted_audition_rejected`).

## Assumptions

- MG-386's preview and restore stay as they are; restore remains the only path from an old version into the song.
- The library part (audition source and checks) is Qt-free; the history window and transport are the studio window slot (split MG-2479-gui).
