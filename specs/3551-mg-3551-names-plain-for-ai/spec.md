# Feature Specification: names from files are plain names for the AI

**Feature**: MG-3551 | **Created**: 2026-12-13 | **Status**: Draft
**Source**: second reading of the import group (lead, 2026-12-12). Nearest: MG-1657 (title from the file), MG-179 and MG-488 (what is sent).

## Background

Track and section names can come from a MIDI file that somebody else made. The overview of the song that the AI reads has one line per
section and per track. A name with a line break in it can add lines that look like the program's own, for example a made-up track or an
instruction. The title is already cleaned when a file is opened; the other names are not.

The first version cleaned three overviews that the running program does not send today (reader's finding, 2026-12-13). What is really sent is: the
request for a chosen region, the default instruction of a right-click action, the task of an AI role with its summary of the song, and the answers
of the musical tools. There the names still went out raw and at any length.

## Clarifications

### Session 2026-12-13

Answered with documented, reversible defaults (no owner question needed).

- Q: Is a control character left out or replaced? → A: Replaced by a blank, so that a private word next to it is still found (FR-002)
- Q: Are names cleaned in the song itself? → A: No, only where they enter the text for the AI (FR-004)
- Q: Does this hold for the title too? → A: Yes; a title can also come from a project file (FR-001)
- Q: How does the AI name a track whose name was cleaned? → A: By the cleaned name with the track's number behind it ("Lead #12"); the number makes
  it unique, and the answer is matched by that name with its number (FR-008)
- Q: Do plain names get a number too? → A: No. A request for a song with plain names stays letter for letter the same, so no new prompt version is
  needed (FR-009)
- Q: How long may a track name be in a request? → A: 64 bytes with its number, because an answer may name a track with at most 64 bytes (FR-007)
- Q: Does the default instruction name the track? → A: No; it has the action, the bars and the roles of the tracks (FR-006)
- Q: Which number does a cleaned name carry? → A: The track's lasting number in the song, the one the musical tools already give as its id; it stays the same
  when tracks are added or moved (FR-008)
- Q: May an answer still use the name as it is in the song? → A: Yes; stored answers and the offline engine do, and it is looked for first (FR-008)
- Q: Is a name cut that is plain but longer than 64 bytes? → A: Yes, with its number. Until now an answer for such a track was always refused (FR-007)

## User Scenarios & Testing

### User Story 1 - A name cannot pose as something else (Priority: P1)

A musician opens a file from the internet and asks the AI about the song.

**Why this priority**: a stranger's file must not be able to speak to the AI in the program's voice.

**Independent Test**: compare the overview of a song with tricky names with that of the same song with plain names.

**Acceptance Scenarios**:

1. **Given** a track name with line breaks and control characters, **When** the AI gets the overview, **Then** the overview has as many lines as with
   a plain name, and the name stands on its own line.
2. **Given** a name of 5000 letters, **When** the AI gets the overview, **Then** at most 200 bytes of it are there.

### User Story 2 - The AI still sees the song (Priority: P1)

**Why this priority**: the AI must see the notes and the names to be of use.

**Independent Test**: look for the notes and the names in what is sent.

**Acceptance Scenarios**:

1. **Given** plain names, **When** the AI gets the overview, **Then** it is the same as before, with the notes.
2. **Given** tricky names, **When** the AI gets the overview, **Then** the song on the disk keeps its names unchanged.

### User Story 3 - What is really sent is plain (Priority: P1)

A musician opens a file from the internet, marks some bars and asks the AI to change them, or lets an AI role or an outside assistant work on it.

**Why this priority**: these are the requests that leave the program today.

**Independent Test**: build each request for a song with tricky names and look at the exact text that would be sent.

**Acceptance Scenarios**:

1. **Given** a track name with line breaks and 5000 letters, **When** a region, a role task or a musical tool answer is made, **Then** no text in it has a
   line break or control character from the file, and the track has at most 64 bytes with its number.
2. **Given** two tracks whose names are the same once they are cleaned, **When** the AI answers for one of them, **Then** exactly that track is changed.
3. **Given** a right-click action without words of the person, **When** it is sent, **Then** the instruction names the action, the bars and the roles, and
   holds no name from the file.
4. **Given** a track name with a control character, **When** the person uses a right-click action on it, **Then** the action works.
5. **Given** a song with plain names, **When** any of these requests is made, **Then** it is the same as before, letter for letter, except for the default
   instruction of scenario 3.

### Edge Cases

- A track without a name, or with control characters only, in a request of User Story 3: it is "track #<number>".
- A track is renamed while the AI works: the song has moved on, so the answer meets the existing check for an outdated song and is not applied blindly.
- A plain name that looks like a cleaned one ("Lead #12"): the plain one keeps it, the cleaned one gets one more number.
- Two tracks with the same plain name: as before, the names are equal and an answer for them is refused as unclear.
- A key, a roman numeral or a chord name with a line break from a project file: one line, at most 64 bytes.
- The person does not share track names: the cleaned name is replaced by the role name like the raw one.
- A name of control characters only in the overview: a track is named by its role and number; a section name is empty.
- A secret or private word at the place of the cut: it is replaced before the name is cut.
- A name that is not valid UTF-8: it is read as Latin-1.

## Requirements

### Functional Requirements

- **FR-001**: In the overview, the chosen part of a song and the critic's summary, each title, track name, section name and section kind MUST be one
  line without control characters or line breaks, at most 200 bytes long and not cut inside a letter.
- **FR-002**: A control character or line break MUST become a blank, so that two words do not become one.
- **FR-003**: Private words and secrets MUST be replaced before a name is cut.
- **FR-004**: The notes MUST NOT be taken away, and the names in the song MUST NOT change.
- **FR-005**: A track whose name is withheld by the person's choice MUST stay withheld.
- **FR-006**: The default instruction of a right-click action MUST be made of the action, the bars and the roles of the tracks only.
- **FR-007**: In the request for a region, the task of an AI role with its summary, and the answers of the musical tools inside the program and for
  outside assistants, each name, key, roman numeral and chord name of the song MUST be one line without control characters. A track name has at most
  64 bytes, a key, roman numeral or chord name at most 64 bytes, every other name at most 200 bytes.
- **FR-008**: A track name that is not sent as it is in the song MUST carry the track's number, MUST be different from every other sent name, and MUST
  lead back to exactly that track when the AI names it. The name as it is in the song MUST work as well.
- **FR-009**: A song with plain names (one line, at most 64 bytes, nothing private) MUST give the same requests as before, letter for letter, except the
  default instruction of FR-006. No registered prompt text changes.
- **FR-010**: A name the person withholds MUST NOT leave in its cleaned form either.

### Key Entities

- **Sent track name**: the name under which a request names a track: the name itself when it is plain, else the cleaned name with the number.
- **Name for the AI**: the cleaned form of a name, made when the text for the AI is made.

## Success Criteria

- **SC-001**: A tricky name adds 0 lines to the overview and to the critic's summary.
- **SC-002**: A song with plain names gives the same overview as before, letter for letter.
- **SC-003**: In the text of each of the four requests (region, right-click action, role task, musical tools) for a song with tricky names: 0 line breaks and 0
  control characters from the file, 0 track names over 64 bytes.
- **SC-004**: An answer for one of two tracks with equal cleaned names changes that track and no other.

## Assumptions

- The text of the song plan (MGL) is sent as the plan writes it; names in it follow the rules of the plan language and are not changed here.
- The words a person types, also a track name typed by the person, are sent as typed.
- A proposal of an AI role names its track in the stored findings by the sent name; the stored notes use the track of the song.
- A cleaned name still holds its words. That the AI may take words in a name for a wish is not solved here.
