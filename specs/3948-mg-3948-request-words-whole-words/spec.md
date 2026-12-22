# Feature Specification: Request words are read as whole words (MG-3948)

**Feature Branch**: `feat/mg-3948-3953-prompt-words`

**Created**: 2026-12-22

**Status**: Draft

**Input**: "C sharp minor" holds the letters "arp", so a request for jazz in that key gets an arpeggio part that nobody asked for, and the
preset's own parts can drop out. Source: research ledger review of 2026-12-22 (RP-733), handoff row 1.

## Clarifications

### Session 2026-12-22

Nobody was asked; each answer is the recommended default and can be changed later.

- Q: Are joined words such as "bassline" still read, although they are not whole words of the list? → A: Yes, from a short published list
  (FR-002). Any other joined word is not read.
- Q: Are other forms of mood and creativity words read ("darker", "sadly", "simpler")? → A: No. They need the exact word. They are listed as
  unused, so the person sees it.
- Q: What does a brief without the mark mean? → A: It was stored before the change and keeps the earlier reading, also when a person wrote the
  file by hand. A note says so when the readings differ (FR-007).
- Q: When does the studio mark a brief? → A: When its text is new or changed and the two readings differ. All other briefs keep their bytes.
- Q: Is the plan request to a model changed? → A: No. The list of engines offered to a model depends on the genre only, which is read as before.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A key does not ask for an instrument (Priority: P1)

A musician types "jazz in C sharp minor". The song has the parts of the jazz preset, as it has for "jazz in D minor".

**Why this priority**: every request in a sharp key is affected, and the person is told that they asked for an "arp".

**Independent Test**: compare the parts and the read-back of the two requests.

**Acceptance Scenarios**:

1. **Given** the requests "jazz in C sharp minor" and "jazz in D minor", **When** both are planned, **Then** their lists of parts are equal.
2. **Given** either request, **When** it is read back, **Then** the instruments come from the preset and no stated instrument is named.
   (Planted: letters inside a word are read again; the first request gets an arpeggio and the test fails.)

### User Story 2 - Whole words and their plurals still count (Priority: P1)

The musician names instruments and a mood in ordinary words and gets them.

**Why this priority**: the correction must not lose what people really ask for.

**Independent Test**: read a table of short requests.

**Acceptance Scenarios**:

1. **Given** "arp in C sharp minor", "guitars" and "two horns", **When** read, **Then** they ask for an arpeggio, a guitar and brass.
2. **Given** "a bassline and an arpeggiated synth", **When** read, **Then** they ask for bass and an arpeggio.
3. **Given** "leading", "turkeys", "thorn", "intense" and "wilderness", **When** read, **Then** none gives a part, a mood or a creativity
   value. (Planted: plurals dropped, or only the instrument words corrected.)

### User Story 3 - The read-back tells the truth (Priority: P1)

The read-back names exactly the instruments that the planner used.

**Why this priority**: the person checks the read-back before generating.

**Independent Test**: compare both for 30 made-up requests.

**Acceptance Scenarios**:

1. **Given** each of 30 made-up requests, **When** it is planned and read back, **Then** both name the same instruments. (Planted: only the
   planner corrected.)

### User Story 4 - Stored work stays as it is (Priority: P1)

A request or brief stored before this change is read as it was then.

**Why this priority**: a stored song must be reproducible.

**Independent Test**: plan the stored requests of the existing checks and compare plan and MIDI hashes.

**Acceptance Scenarios**:

1. **Given** a brief stored before the change with "jazz in C sharp minor", **When** it is composed again, **Then** its request equals the
   earlier one, arpeggio included, and one note names the word that was read inside another word. (Planted: the new reading used for it.)
2. **Given** a brief newly written in the studio, **When** it is saved and read again, **Then** it is read by whole words both times.
3. **Given** the recorded experiment requests, **When** they are replayed, **Then** plan and MIDI hashes are equal to the recorded ones.

### Edge Cases

- A hyphen, an apostrophe, a slash or punctuation ends a word: "piano-led" and "guitar's" name the instrument.
- A digit joined to a word belongs to it. A letter outside plain English counts as a letter: "arpège" is not "arp".
- "very complex" is read before "complex"; two words apart in the text are not a phrase.
- "darker", "sadly" and "simpler" are not the words "dark", "sad" and "simple", and are listed as unused.
- The same instrument named twice counts once; the order of the parts stays the order of the word list.
- An empty request asks for nothing.
- A word that was read only inside another word is now unused, so the list of unused words may name it.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: A new request MUST match instrument, mood, creativity and complexity words only as whole words.
- **FR-002**: An instrument word MUST also match with a plural "s", and a published list of joined forms MUST match: arpeggiated,
  arpeggiator, bassline, subbass, synthbass, basses, drumbeat, drumkit, drummer, drumming and guitarist, each also with a plural "s".
- **FR-003**: The read-back and the list of unused words MUST use the reading of the planner for the same request.
- **FR-004**: New requests are: a typed request on the command line (generate, read-back, compose with a text) and its unused words; the composition wizard; the simple
  window; the offline plan made when no model answers; a brief that says it is read by whole words.
- **FR-005**: A request or brief stored before the change MUST be read as before. A brief without the mark counts as stored before.
- **FR-006**: The studio MUST mark a newly written or changed brief text only when the two readings differ, so every other brief keeps its
  text and hash. Opening a stored brief without changing its text MUST NOT mark it.
- **FR-007**: The compose command, given a brief file without the mark whose two readings differ, MUST give the earlier result and one note
  that names the words concerned and how to mark the brief. A mark that this version does not know MUST be refused with a typed error.
- **FR-008**: Nothing is sent, no provider is contacted, and no other field (genre, tempo, key, metre, length) is read differently.

### Key Entities

- **Reading mark**: an optional field of a stored brief. Absent means the reading before this change; one value means whole words.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: For all 10 keys written with a sharp (C, D, F, G and A sharp, major and minor), a request with the key gives the same parts as the same request without a key.
- **SC-002**: All rows of the word table of User Story 2 are read as stated, and each planted fault makes at least one row fail.
- **SC-003**: 30 of 30 made-up requests give the same instruments in the plan and in the read-back.
- **SC-004**: 0 of the recorded plan and MIDI hashes of the existing request checks change.

## Assumptions

- Predecessor: MG-3321 (instrument names in a request), which already reads names as whole words and is not changed.
- MG-1405 (tempo words) changes nearby lines on another branch; the tempo words themselves are out of scope.
- The check of how well a song follows its request reads the request by itself and is versioned; it is not changed here.
- The recorded experiment arms and the pinned benchmark keep the earlier reading, because they must reproduce.
- A brief file written by hand without the mark is treated as stored before, because it cannot be told apart.
