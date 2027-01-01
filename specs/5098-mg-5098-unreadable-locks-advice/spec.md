# Feature Specification: Region locks that can't be read are not answered with "Unlock it" before a request to an AI

**Feature Branch**: `feat/mg-5098-unreadable-locks`

**Created**: 2026-12-26

**Status**: Draft

**Input**: MG-5098: "The check of the locks before a request to an AI, and Compose with an AI in the main window, say 'Unlock it and ask again' also when the region locks
stored in the song can't be read. Use the words of MG-4362 US7, one function for all places."

## The fault

- A song can hold region locks that the program can't read, for example after damage. Then nobody can tell what is protected, so no change is allowed and no request to
  an AI is sent (MG-4740, MG-4883). That is right and stays.
- The message then says "Unlock it and ask again". No lock can be named, and nothing on the screen can unlock it. The advice can't be followed.
- MG-4362 US7 gave the AI song and the Composer session a message with ways out that work. The other requests kept the old one.

## Clarifications

### Session 2026-12-26

Nobody could be asked. The writer took these defaults; each can be undone.

- Q: Does the message for a new song still offer "make the new song in a song folder of its own"? → A: No. That would work, but the words of MG-4362 US7 are used unchanged
  (lead).
- Q: Does the message name other locks of the song as well? → A: No. The locks that can't be read stop every change; the next request names what is still in the way.
- Q: Does a message that also stands on the command line or in a record get other words? → A: No. The panel is named by the title that the studio shows.
- Q: Is "Not resumed" covered? → A: No. It can't be reached today, and MG-4362 says so in its own spec.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - The message names a way out that works (Priority: P1)

A person asks an AI for a change of an open song whose region locks can't be read. Nothing is sent. The message says why, and names two things that the person can do: remove
the locks in the Region locks panel, or go back to a version whose locks can be read. Then they ask again.

**Why this priority**: with the old words the person is stuck; the song looks locked for good.

**Independent Test**: damage the stored region locks of a song, ask in each of the ways listed in FR-001, read the message and count the requests.

**Acceptance Scenarios**:

1. **Given** a song whose region locks can't be read, **When** the person asks for a new song or for a change of a part of the song, **Then** nothing is sent, and the message
   gives the reason and both ways out, and nowhere says "unlock".
2. **Given** the same song, **When** the person presses OK in Compose with an AI, with Claude or with a local model, **Then** the same holds.
3. **Given** a Compose job that has not sent its request yet, **When** the locks become unreadable, **Then** nothing is sent, and the message says so with the same words.
4. **Given** the message, **When** the person removes the entry in the Region locks panel and asks again, **Then** the check lets the request go out.

---

### User Story 2 - Locks that can be read are answered as before (Priority: P1)

A person whose song holds an ordinary lock reads which lock is in the way and "Unlock it and ask again", as today.

**Why this priority**: there the old advice is right, and a change would be a new fault.

**Independent Test**: the tests of MG-4740 and MG-4883 pass with their expected words unchanged.

**Acceptance Scenarios**:

1. **Given** a song with a locked track, **When** the person asks for a new song, **Then** the message is word for word the one of today.

### Edge Cases

- The song holds a locked track and region locks that can't be read: the message is about the locks that can't be read, because they stop every change. After they are
  removed, the next request names the track.
- An action on a selection whose tracks are all locked, in a song whose region locks can't be read: today it is refused earlier, with "unlock one to use AI actions". It gets
  the same words as the others (found by analyze, 2026-12-26).
- The request asks for nothing that a lock could refuse: it goes out as today, also when the locks can't be read.
- The song that can't be changed is the draft copy of a one-sentence song: the same words.
- A session that is stopped by such locks before a role's request, "Not resumed": not reachable today (MG-4362 US7, fifth message). It is not part of this feature.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: When the region locks of the song can't be read and stop a request, the message MUST NOT say "unlock". This holds for: a new song, a change of a part of the song
  and a change of chosen fields in the AI panel, an action on a selection, the one-sentence song, and Compose with an AI at the press and right before each request.
- **FR-002**: The message MUST give the reason and both ways out in the words of MG-4362 US7:
  "the region locks of this song cannot be read, so nobody can tell what is protected. Remove them in the Region locks panel, or go back to a version whose locks can be
  read, then ask again."
- **FR-003**: The reason and the ways out MUST each be written once in the program and used by all places, those of MG-4362 US7 included.
- **FR-004**: What is sent and what is refused MUST NOT change.
- **FR-005**: The messages for locks that can be read, and all messages of MG-4362 US7, MUST stay word for word.
- **FR-006**: The new wording in the places of FR-001 is on the owner's list. The owner can change it.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: In all places of FR-001 the message holds both ways out, and none holds "unlock".
- **SC-002**: The first way out works: after the entry is removed, the same check lets the request go out.
- **SC-003**: 0 requests are sent while the locks can't be read, as today.
- **SC-004**: The tests of MG-4740, MG-4883 and MG-4362 US7 pass with unchanged expected words.

## Assumptions

- MG-4740, MG-4883 and MG-4362 US7 are joined first; this branch holds them.
- Messages after an answer or without an AI (a composed song that can't be put in, a MIDI file imported again, a refused save) are not part of this feature. Some of them also
  say "unlock"; they are reported to the lead.
