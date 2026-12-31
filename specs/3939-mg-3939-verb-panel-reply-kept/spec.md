# Feature Specification: A paid AI reply that cannot be used is kept and shown

**Feature Branch**: `feat/locks-central`

**Created**: 2026-12-22

**Status**: Draft

**Input**: ledger entry MG-3939 (lock and save audit of 2026-12-22, finding 7)

## Context

In the AI verbs panel the person sends one request and pays for one reply. When that reply fails the check, cannot be kept, or cannot be
applied, the panel says so and forgets the text. With the Claude API the text is then gone. With Claude Code it lies in a file that nobody
mentions. The person pays again to see the same answer.

## Clarifications

### Session 2026-12-31

Amendment 001 is written into this text, with what MG-5231 changed since (owner decision 474 of 2026-12-28: a paid answer may be kept as a plain-text file).

- Q: Is the answer of the Claude API written to a file? → A: Yes, by MG-5231, as it came and before anything checks it. Amendment 001 had said no; that part is out of
  date. When the file can't be written, the answer is only in the window, and the person can save it as a file.

### Session 2026-12-22

Answered with documented defaults in an autonomous run; each answer is reversible.

- Q: Is the saved text of a Claude API reply the raw text or the redacted one? → A (changed 2026-12-31): the text as it came. The program adds no key and no request to
  it. Before the person saves a reply as a file of their own, the panel says which private parts were found in it.
- Q: Does the reply of a deliberate discard stay in the panel? → A: No. Only a reply that the program could not use is kept there. The saved
  file stays in both cases.
- Q: What happens to a kept reply when the next one arrives? → A: It is replaced. If no file holds its full text, the person is asked before
  the next request is sent.
- Q: Does a failure after Apply in the window for a new song count, when the song's folder cannot be created? → A: Yes, it is the case "cannot be
  stored". The window says so already but has no way to reach the text.
- Q: Does deleting the kept reply also delete the call record? → A: No. Records hold names, hashes and costs, and the budget needs them.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - The text of a refused reply is still there (Priority: P1)

A musician sends an edit of the chorus. The reply breaks a rule of the check and is refused. The panel names the reason, says where the full
reply is, and shows it on request. The musician copies the useful half and goes on.

**Why this priority**: the reply was paid for, and nothing else brings it back.

**Independent Test**: a reply that fails the check, through each of the two connections, with stand-ins for the AI.

**Acceptance Scenarios**:

1. **Given** a sent request, **When** the check refuses the reply, **Then** the message names the reason and the place of the saved text, and
   the full reply can be shown and copied.
2. **Given** a reply that passed the check, **When** the result cannot be stored (as a candidate, or as the folder of a new song), **Then** the
   same holds.
3. **Given** a result on screen, **When** Apply is refused because a lock or a newer version stands in the way, **Then** the same holds.
4. **Given** any of these, **When** the message is shown, **Then** no second request has been sent, and the song and its locks are unchanged.

---

### User Story 2 - A reply that could not be saved is not lost by closing (Priority: P1)

The disk is full. The reply arrives, is refused, and cannot be written to a file. The panel says that the text exists only in this window. When
the musician closes the window, it asks first.

**Why this priority**: without the question one click destroys the only copy.

**Independent Test**: the folder for replies cannot be written; close the window.

**Acceptance Scenarios**:

1. **Given** a reply that could not be used or saved, **When** the message appears, **Then** it says that the text is only in this window and is
   lost when the window closes.
2. **Given** that state, **When** the person closes the window or sends the next request, **Then** they are asked first, and "No" keeps the window,
   the text and the song as they are.
3. **Given** a reply that is saved in full, **When** the window closes, **Then** there is no question about it.

---

### User Story 3 - The saved text stays private (Priority: P2)

The musician shares the song as a portable archive. The archive holds the song and none of the AI's replies. A saved reply that is no longer
wanted can be deleted from the panel.

**Why this priority**: a new file with text of the person's work must follow the rules that exist.

**Independent Test**: save a reply, look at the folder of the song and at its archive, delete the reply.

**Acceptance Scenarios**:

1. **Given** a kept reply that holds a key, an e-mail address or a file path, **When** the panel shows it, **Then** the panel says so and that a file
   the person saves will hold them too.
2. **Given** saved replies, **When** the song is exported as a portable archive, **Then** the archive holds none of them.
3. **Given** a kept reply, **When** the person deletes it and confirms, **Then** the file and the text in the panel are gone and the song is
   unchanged.

### Edge Cases

- The call ended with a failure but text arrived (cut off at the length limit): the text was paid for and is kept in the same way.
- The person cancelled the call, or a setting stopped it (Offline, Local only, a host taken off the list): what came before is shown, is never applied, and is
  treated like any reply that was not used. With no text, nothing is shown.
- The person discards a result, or prepares the next request over it: their own decision, no message. A file that was saved stays.
- The reply cannot be read as a chart: it is a refused reply, also when the panel still shows a preview without Apply.
- The next reply arrives: it replaces the shown one. An earlier unsaved one was asked about before the send.
- A very long reply, or one with characters outside English: shown, copied and saved without change.
- The program ends by itself: a reply that was saved is on the disk; one that only the window held is lost.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The text of every reply that arrives MUST be saved to a file before anything checks it, on the Claude API connection as on the
  Claude Code connection. When the file can't be written, the panel MUST say that the reply is only in this window, and the person can save it as a file.
- **FR-002**: When a reply is refused by the check, cannot be stored, or cannot be applied, the panel MUST keep its full text, show it at once, and offer
  to hide, show and copy it.
- **FR-003**: The message MUST name the reason and the place of the text: the file, or "only in this window" when no file holds the full text.
  A file holds the full text only when it equals the reply byte for byte.
- **FR-004**: While a kept reply has no file with its full text, closing the window that holds it, closing the studio, and sending the next request MUST ask first.
  The default answer keeps the text.
- **FR-005**: None of this may send a request, change the song or its locks, or apply a result that was refused.
- **FR-006**: The file of a Claude API reply MUST hold the reply as it came and lie beside the call records of the song, outside the song folder (MG-5231). Files of
  Claude Code replies stay as MG-3588 defines them. A portable archive MUST hold neither. The panel MUST say whether private parts were found in a kept reply.
- **FR-007**: The person MUST be able to delete the kept reply and its file from the panel, after a question. The call record stays. If the
  file cannot be deleted, the panel says so and keeps both. Without a file, the question says that the answer was paid for and is only in this window.
- **FR-008**: All new controls MUST work by keyboard and have spoken names.

### Key Entities

- **Kept reply**: the full text, the reason why it was not used, and the file that holds it, if there is one.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: In all 6 cases (3 failures, 2 connections) the text that can be copied afterwards equals the reply, character for character, and
  the message holds the reason and the place.
- **SC-002**: In all these cases the AI was asked exactly once, and the song with its locks is byte for byte the one before.
- **SC-003**: With a folder that cannot be written, closing asks once, and "No" loses nothing.
- **SC-004**: A portable archive of a song with saved replies holds 0 of them.
- **SC-005**: A panel that forgets the text makes the tests of SC-001 fail.

## Assumptions

- The verbs of the panel (create, ask, edit bars, change the song) are meant here. The brief part in the same panel keeps, shows and asks about its replies in the same
  way; MG-4260 says how.
- The rule against sending again by itself is unchanged.
- One window holds one song, so the panel lives as long as its window.
- Saved replies have no automatic end date, as the Claude Code files have none today.
