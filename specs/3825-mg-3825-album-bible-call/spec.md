# Feature Specification: Album bible call

**Feature Branch**: `feat/g-album-stage`

**Created**: 2026-12-21

**Status**: Draft

**Input**: MG-3825: "one announced and approved call returns an album bible that the album schema accepts; a second model's opinion is
stored beside it and changes nothing; a refused, invalid or cancelled reply leaves the album unchanged; tests use a mock provider."

An album bible is the part of an album that all its songs share: motifs, harmonic signature, sounds, tempo band and keys.

## Clarifications

### Session 2026-12-21

Documented defaults (autonomous run; each can be changed later).

- Q: Where is the second opinion stored? → A: Beside the album in the same project, as its own record. It is never part of an album revision.
- Q: What does the reply have to be? → A: One object with the single field `bible`, whose content is the bible as the album stores it. Any other field makes the reply invalid.
- Q: What does an opinion have to be? → A: One object with the single field `opinion`, a text of 1 to 8000 characters. Any other field, a bible included, makes the reply invalid, and then nothing is stored.
- Q: What does the text to be sent contain? → A: The album's title, concept and present bible and the person's own request. No notes, no file names and no song names.
- Q: How often can one approval be used? → A: For one stored result: storing a bible or an opinion uses it up. After a failed call the person may approve the same announcement again; the program never does it alone.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Ask a model for the album bible (Priority: P1)

A musician has an album with a title and wants a proposal for its bible. The program first shows exactly what it would send and to
whom, and sends nothing. The musician approves exactly this. The program makes one call, checks the reply and stores the bible as a new
album revision.

**Why this priority**: this is the feature.

**Independent Test**: with a scripted stand-in for the model: announce, approve, read the album.

**Acceptance Scenarios**:

1. **Given** an album and a request, **When** no approval is given, **Then** the full text to be sent, the receiver, the limits and an
   approval code are shown, and nothing is sent or stored.
2. **Given** the approval code of this announcement, **When** the request is made again with it, **Then** exactly one call is made and
   the album gets a new revision with the bible of the reply. Title, concept, songs and all other parts stay.
3. **Given** an approval code and a request whose text or receiver differs by anything, **When** it is made, **Then** it is refused and
   nothing is sent.

---

### User Story 2 - A bad reply costs nothing but the call (Priority: P1)

The model refuses, answers with something that is no valid bible, or the call is cancelled or fails. The album stays as it is.

**Why this priority**: the album is the musician's work.

**Independent Test**: one scripted reply per way to fail; compare all album revisions before and after.

**Acceptance Scenarios**:

1. **Given** a refusal, a cancelled call, a failed call, text that is no bible, or a bible that breaks a rule of the album, **When** the
   approved call returns, **Then** the album has the same revisions as before, the reason is shown, and nothing is sent again.

---

### User Story 3 - Hear a second opinion (Priority: P2)

The musician asks another model what it thinks of the bible. The opinion is stored beside the bible, and the bible stays.

**Why this priority**: useful only after there is a bible.

**Independent Test**: store an opinion that contains another bible; the album stays the same.

**Acceptance Scenarios**:

1. **Given** an album with a bible, **When** an announced and approved opinion call returns, **Then** the opinion is stored with the
   receiver's name and the code of the bible it is about, and the album revisions are the same as before.
2. **Given** an opinion whose text contains a complete other bible, **When** it is stored, **Then** the album's bible is unchanged.
3. **Given** a bible that changed after the opinion, **When** the opinions are listed, **Then** this one is marked as being about an
   earlier bible.

### Edge Cases

- No album: refused before anything is announced.
- The album changes between the announcement and the approval: the code no longer fits.
- The album changes while the call runs: the reply is not stored, and this is said.
- The reply is the bible the album already has: nothing is stored, and this is said.
- The new bible lacks a motif that a song slot states: the album rule refuses it, the album stays.
- No receiver is chosen: the opinions stored so far are shown; nothing is sent.
- A real model is chosen: refused. This feature has the stand-in and the replay of a recorded session only.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Before any call the program MUST show the complete text to be sent, the receiver, the reply limit and the approval code,
  and MUST send and store nothing.
- **FR-002**: A call MUST be made only with the approval code of exactly this text, receiver and limit for the album as it is now.
  Storing a bible or an opinion MUST use the code up.
- **FR-003**: An approved request MUST make at most one call. It MUST NOT be repeated, sent to another receiver or replaced by another
  way without a new request.
- **FR-004**: The usual consent and budget rules of the program's model calls MUST hold for both calls.
- **FR-005**: A reply MUST be stored only when the album's own rules accept it. Only the bible may change.
- **FR-006**: After a refused, invalid, failed or cancelled reply the album MUST have the same revisions as before, and the reason MUST
  be shown.
- **FR-007**: An opinion MUST be stored with the receiver, whether it is a stand-in, the bible it is about, and the time. It MUST NOT
  change the album.
- **FR-010**: The text to be sent MUST hold only the album's title, concept and present bible and the person's request.
- **FR-008**: Stored opinions MUST be readable later, oldest first, each marked as about the current or an earlier bible.
- **FR-009**: Only stand-in and replay receivers MUST be possible. Their answers MUST be marked as not from a real model.

### Key Entities

- **Announcement**: text to be sent, receiver, limit, approval code.
- **Opinion**: text, receiver, stand-in or not, code of the bible, time.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: One approved request gives one call and one new album revision whose bible equals the reply.
- **SC-002**: 100% of the listed ways to fail leave the album's revisions the same, byte for byte.
- **SC-003**: An opinion that contains another bible leaves the album's revisions the same, byte for byte.
- **SC-004**: A program in which the opinion changes the bible, or a refused reply changes the album, is noticed by the test.
- **SC-005**: No request leaves the machine.

## Assumptions

- A call to a real model needs the owner's approval and is a later step; nothing here enables it.
- The person chooses who gives the opinion. The program records the receiver and does not demand that it differs from the bible's.
- The album exists already (`studio album create`); this feature does not create one.
- Depends on MG-2599 and on the program's existing consent, budget, stand-in and replay parts.
