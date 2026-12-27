# Feature Specification: The brief part says where it saved a reply that was not used

**Feature Branch**: `feat/locks-follow-up`

**Created**: 2026-12-22

**Status**: Draft

**Input**: ledger entry MG-4046 (found while building MG-3939)

## Context

In the brief part a person asks an AI for a brief, then for the song, and sometimes for a repair. Each reply is paid for. When a reply cannot be
used, the message gives the reason and the text is gone from the window. It is on the disk, because both ways to reach Claude save it (MG-3588,
MG-3939, MG-4067), but nobody is told. This feature makes the message name the file and adds a button that opens its folder.

## Clarifications

### Session 2026-12-22

Answered with documented defaults in an autonomous run; each answer is reversible.

- Q: Which replies count as not used? → A: Every reply that arrived in a send after which nothing can be applied: the brief cannot be read, the chart
  has errors and the repair is refused or declined, the call failed or was stopped after text had arrived.
- Q: What is named when one press on "Send once" brought more than one reply (the song and its repairs)? → A: The message names the last one. The
  result text lists all of them in their order. They are in one folder.
- Q: What does the button open? → A: The folder, in the file manager of the system, not the file. The text of a reply is not opened by a program that
  the person did not choose.
- Q: What if private parts were removed from the saved text? → A: The message says that they were removed (MG-3939 does this for the Claude API).
- Q: How long do the message and the button hold? → A: The button stays until the next send starts. Other messages may take the place of the text;
  the button's own text says what it opens.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - The message shows where the reply is (Priority: P1)

A person sends the request for a brief. The reply is not a brief. The message says why, names the file with the reply, and a button opens the folder.

**Why this priority**: it is the whole feature.

**Independent Test**: a stand-in for the AI answers with a text that cannot be used, over the Claude API and over Claude Code.

**Acceptance Scenarios**:

1. **Given** a reply to the request for a brief that cannot be read, **When** it arrives, **Then** the message gives the reason and the full path of
   the file, and that file holds the reply.
2. **Given** a reply with a chart that has errors, **When** the repair is declined or refused, **Then** the message names the last reply, and the
   result text lists every reply of this send.
3. **Given** scenario 1 or 2, **When** the person uses the button, **Then** the folder of that file opens, and nothing is sent or changed.
4. **Given** a call that failed or was stopped after text had arrived and was saved, **When** the message is shown, **Then** it names the file too.
5. **Given** a reply that was used, **When** the message is shown, **Then** it names no file and there is no button.

---

### User Story 2 - No path to a file that is not there (Priority: P1)

The disk is full. The reply arrives but cannot be saved. The message says that, and gives no path.

**Why this priority**: a path that leads nowhere costs the person more time than no path.

**Independent Test**: the folder for the replies cannot be written; and a file that is deleted before the message or before the button is used.

**Acceptance Scenarios**:

1. **Given** a reply that could not be saved, **When** the message is shown, **Then** it says "The reply could not be saved.", names no path, and
   there is no button.
2. **Given** a send that brought no text at all, **When** the message is shown, **Then** it says nothing about a reply.
3. **Given** the button, **When** the folder is gone or cannot be opened, **Then** the message says so.

### Edge Cases

- The backend names a file, but it is not there when the message is made: treated as not saved.
- Text in the file was changed by the removal of private parts: the message says so.
- The window closes during the send: nothing is shown, and the file stays.
- The repair is refused after the song's reply could not be saved: the result text says for each reply where it is, or that it could not be saved.
- The path is long and has no blank: the message wraps it between two folders, and the window does not get wider.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: After a send whose replies were not used, the message MUST name the full path of the last reply after the reason.
- **FR-002**: When one press brought more than one reply, the result text MUST list for each one its path, or that it could not be saved.
- **FR-003**: A button MUST open the folder of the last reply that has a file. It MUST NOT open the file, send anything, or change the song. The path MUST NOT be
  written into the song or the record of the run.
- **FR-004**: A path MUST be shown only when the file is there at that moment. Otherwise the message MUST say that the reply could not be saved. There
  MUST be no button when no reply of the send has a file.
- **FR-005**: When the saved text differs from the reply because private parts were removed, the message MUST say so.
- **FR-006**: When no text arrived, or the reply was used, neither path nor button MUST be shown.
- **FR-007**: A reply of Claude Code that was complete when the person stopped the send, and that was saved, MUST be named as well.
- **FR-008**: The button MUST work by keyboard and have a spoken name; when the folder cannot be opened, the message MUST say so.
- **FR-009**: The rules MUST be the same in the window for a new song and beside an open song folder, and for the Claude API and Claude Code.
- **FR-010**: A long path MUST wrap within the width that the brief part has without it.

### Key Entities

- **Saved reply**: the path of a reply of this send, and whether private parts were removed from it. It is kept in the window only.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: In 2 of 2 ways to reach Claude, a reply that cannot be used is found with 1 action, and the named file holds it.
- **SC-002**: In 3 of 3 cases without a file (not saved, deleted before the message, no text) the message has no path and there is no button.
- **SC-003**: The number of requests, the song and the record of the run are the same as before this feature.
- **SC-004**: When the location is left out of the message, the test of SC-001 fails.

## Assumptions

- Both ways to reach Claude save a reply before anything checks it (MG-3588 and MG-3939). This feature adds no saving of its own.
- A song that is stored as one file has no brief part of its own; there the brief part is in the window for a new song.

## Out of Scope

- The text of the reply in the brief part, with copy and delete, as the AI verbs have it (MG-3939).
- A list of older saved replies.
