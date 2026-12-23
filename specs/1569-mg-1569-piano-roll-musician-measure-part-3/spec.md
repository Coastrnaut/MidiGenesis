# Feature Specification: MG-1569 Listening notes keep their links

**Feature Branch**: `spec/mg-1569-listening-notes` (spec ahead, from 5a4c65af3e)
**Created**: 2026-12-23
**Status**: Draft (spec ahead; not built)
**Input**: Ledger MG-1569 ("piano roll, musician: measure (part 3: listening notes store)"), AC-3: a listening note is linked to the request it prompted, the edit that answered it and the preference recorded, and it reopens the source revision and comparison. Test backlog.cap_0200.ac03_listening_note_links [fail: the note is saved alone with no links, or reopens the head revision].

## What is there at 5a4c65af3e (refute first)

- There is no listening-note record. The nearest thing is the candidate annotation (MG-503): one note per candidate, versioned, that never links to anything. A revision request (MG-505) can copy the annotation's text into its payload (`includeAnnotation`), and records only that the text was included, not which annotation version.
- A preference choice (MG-504) names two candidates, a choice and a reason, and no note.
- A candidate record knows the revision it was made from and its own revision, and the compare dock (View > Compare candidates) opens a pair of candidates from the browser.
- The factory's notes.txt (MG-3663) is a per-song text file of a different feature and is not touched.
- So the ledger's fail case holds today: a note saved in the Notes tab stands alone, and reopening the song shows the head revision, not the one the person listened to.

## Clarifications

### Session 2026-12-23

- Q: What is a listening note? → A: (our reading) A note the person writes while comparing two stored candidates in the compare dock. It records the pair compared, the candidate it is about, that candidate's stored revision (the source revision), an optional bar range and the text. It is separate from the MG-503 annotation, which stays as it is.
- Q: How do the links come about? → A: When the person starts a revision request or records a preference from a listening note, the new request or preference records the note it came from, and the note gains that link. The answering edit is the candidate the request produced; it is read from the request, never stored twice.
- Q: Who may write a listening note, and can it be changed once it has links? → A: Only the person (an agent or role is refused, as for MG-503 annotations). Editing the text saves a new version; links stay with the note, and earlier versions stay in the song's history.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - My notes lead me back to what I heard (Priority: P1)

A musician compares two candidates, writes "the bass is too busy in bars 9-12" on candidate B, asks for a revision from that note and later prefers the answer over B. Days later they open the note and see the request, the answer and the preference, and one action takes them back to candidate B's revision and the same comparison.

**Why this priority**: it is the whole of AC-3.

**Independent Test**: backlog.cap_0200.ac03_listening_note_links drives the compare dock on a stored song.

**Acceptance Scenarios**:

1. **Given** a comparison of candidates A and B, **When** the person saves a listening note on B, **Then** the note records A and B, B's revision and the text.
2. **Given** that note, **When** the person starts a revision request from it, **Then** the request records the note and the note lists the request.
3. **Given** the request has produced candidate C, **When** the note is shown, **Then** it lists C as the answering edit.
4. **Given** the person prefers C over B from the note, **Then** the preference records the note and the note lists the preference.
5. **Given** the song was closed and reopened and the head has moved on, **When** the person reopens the note, **Then** B's revision (not the head) and the A/B comparison are shown.
6. **Plant**: a note saved with no links, or a reopen that shows the head revision, fails scenarios 2-5.

### Edge Cases

- A request that was refused or failed has no answering edit: the note says "no answer yet" with the request's state.
- A candidate whose revision is missing (an orphan): the reopen says so and opens nothing.
- Several requests or preferences from one note: all are listed, oldest first.
- An agent or role tries to save a note: refused, nothing stored.
- There is no delete in this feature: a note stays in the song's history, and nothing done to a note removes the request, the candidate or the preference.

## Requirements *(mandatory)*

- **FR-001**: A listening note stores the compared pair, its candidate, that candidate's revision, an optional bar range and the text (1-2000 bytes, the person-text rule of MG-503), as a new stored record in the song.
- **FR-002**: A revision request or preference started from a note records the note's id; the note lists them; the answering edit is read from the request.
- **FR-003**: Reopening a note shows its candidate's stored revision and loads the same pair into the compare dock; it never shows the head instead.
- **FR-004**: Notes survive closing and reopening the song, are never sent to a provider (a request started from a note records only the note's id; the person may still type the request text as today), and never change the music.
- **FR-005**: Only the person may save or edit a note; an edit saves a new version and keeps the note's links.

## Success Criteria *(mandatory)*

- **SC-001**: All six scenarios pass in backlog.cap_0200.ac03_listening_note_links, and the plant fails it.
- **SC-002**: The MG-503 annotation, MG-504 preference and MG-505 request tests stay unchanged.

## Assumptions

- "Request it prompted" is a revision request (MG-505); "edit that answered it" is the candidate that request produced; "preference recorded" is an MG-504 choice. This is our reading.
- No MGL schema or grammar change is needed: the note is a workspace record, like annotations.
