# Feature Specification: A person can fit marked words to a melody that is already in the song

**Feature Branch**: `fix/campaign-export-faults`

**Created**: 2026-12-22

**Status**: Draft

**Input**: MG-4123 (dependency MG-1476; docs/lab/engineering/backlog/plan.md). Acceptance: "AC-1: from the studio and
from one command, with all notes unchanged [planted: the note replacement of --lyrics] | AC-2: the stress share is shown
and left-out syllables are named | AC-3: the words are saved and written as lyric events | AC-4: tested in 3/4 and 6/8".

Fault confirmed by reading the code at ddf6e82066: the setter that fits marked words to an existing melody (MG-1476,
src/generators/lyric_prosody.cpp:235) has no caller outside its own check; no window, command or MCP tool reaches it.
The only way to give words is `--lyrics` on generate (MG-1613), which writes new lead notes. The song model has no place
for words, and the MIDI export writes no lyric event.

## Clarifications

### Session 2026-12-22

Autonomous run: each question was answered with the recommended default (lead standing rule), recorded here.

- Q: Where are the fitted words kept, given that the song has no place for words and MGL must not change? → A: In the
  song's stored settings (the per-song key/value list that is already saved with every version), one entry per part
  named `lyric.track.<part id>`, holding the typed words and the fitted groups. MGL, its grammar and its schema stay as
  they are.
- Q: Is a fit stored directly as a new version, or as a proposal the person accepts later? → A: Directly, as the
  person's own edit: the command needs `--base-revision` (the head the person reviewed) unless `--dry-run`, like the
  other studio commands that write; the window saves it as its next version with Save.
- Q: Which part gets the words when none is named? → A: The command needs `--track ID`; the window preselects the first
  part whose role is lead and lets the person choose another.
- Q: What text does each lyric event hold? → A: The syllable's own text, without the stress mark and without added
  hyphens or spaces (the marked words do not keep word ends after they are read, and a guessed join would be wrong);
  the stored entry keeps the words as typed.
- Q: Is an MCP tool part of this id? → A: No. The acceptance names the studio and one command; a tool is a later id.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Fit words from the command line (Priority: P1)

A songwriter has a finished lead melody and types the words with syllables split by `-` and stressed syllables marked
by a leading apostrophe ("'ev-ery 'night I 'call"). One command fits them to the part: each syllable gets one or more
consecutive notes, the notes stay exactly as they are, the share of stressed syllables on strong beats is shown and
every left-out syllable is named.

**Why this priority**: the setter exists but nobody can reach it.

**Independent Test**: `studio lyric fit --track <lead> --lyrics TEXT` on a stored song.

**Acceptance Scenarios**:

1. **Given** a song in 4/4 whose lead has 8 note starts, **When** 5 marked syllables are fitted, **Then** a new version
   holds the words, every note of the song is unchanged, the output shows the syllables with their bars, the stress share
   (for example `3 of 3 stressed syllables on strong beats`) and `0 left out`.
2. **Given** words with more syllables than the part has note starts, **When** they are fitted, **Then** the extra
   syllables are named as left out (`left out: night, I`).
3. **Given** `--dry-run`, **When** the command runs, **Then** the same report is printed and nothing is stored.
4. **Given** words without any stress mark, **When** they are fitted, **Then** the report says no stress marks were given
   and the share is absent.

---

### User Story 2 - Fit words in the studio window (Priority: P1)

**Why this priority**: the acceptance names the studio.

**Independent Test**: the Edit menu's "Fit words to melody..." on an open song.

**Acceptance Scenarios**:

1. **Given** a song open in the window, **When** the person chooses the lead part, types the words and presses Fit,
   **Then** the window shows the stress share and the left-out syllables, and nothing is changed yet.
2. **When** the person then presses Save, **Then** the words are part of the song's next version and no note changed.
3. **Given** a part without notes, **When** Fit is pressed, **Then** the window says there is no melody to fit and Save
   stays unavailable.

---

### User Story 3 - The words are kept and exported (Priority: P1)

**Independent Test**: export the song after a fit and read the file's lyric events.

**Acceptance Scenarios**:

1. **Given** a fitted song, **When** it is saved, closed and opened again, **Then** the words and their fitting are still
   there.
2. **Given** a fitted song, **When** it is exported to MIDI, **Then** the part's track holds one lyric event per set
   syllable at the start of its first note, in order, and the notes are the same bytes as without words.
3. **Given** a song without fitted words, **When** it is exported, **Then** the file is byte-identical to today's.

---

### User Story 4 - Metres of three (Priority: P2)

**Independent Test**: the same fit on a 3/4 and a 6/8 melody.

**Acceptance Scenarios**:

1. **Given** a 3/4 melody, **When** marked words are fitted, **Then** stressed syllables go to beat 1 of a bar where the
   melody allows it (the share counts beat 1 only).
2. **Given** a 6/8 melody, **When** marked words are fitted, **Then** the strong places are eighths 1 and 4.

### Edge Cases

- Fitting again replaces the earlier words of that part (one set of words per part).
- Words given for an unknown part, or text that is not valid marked words, are refused with the reason; nothing is
  stored.
- A locked part can still get words: the words change no note (the lock protects notes).
- A part whose melody has more than 4,096 note starts is refused, as the setter does.
- Words given with `--lyrics` on generate keep writing their own notes (MG-1613, unchanged).

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: `studio lyric fit --track ID --lyrics TEXT` MUST fit marked words to one part's existing notes with the MG-1476 setter and store
  the result as a new version of the song (needs `--base-revision` unless `--dry-run`) in which no note, chord, section
  or part setting changes.
- **FR-002**: Its report MUST show each set syllable with its first bar and number of notes, the stress share
  ("N of M stressed syllables on strong beats"), the count of left-out syllables and their text; without stress marks it
  says so.
- **FR-003**: The studio window MUST offer the same fit (part, words, Fit, Save) with the same report text before the
  person saves, and save it as the next version.
- **FR-004**: The stored words MUST survive save and reopen and MUST be written on MIDI export as one lyric event per set
  syllable on the part's track at its first note.
- **FR-005**: A song without stored words MUST export byte-identically to today.
- **FR-006**: The rules for 3/4 and 6/8 MUST be the setter's strong places (3/4: eighth 1; 6/8: eighths 1 and 4).

### Key Entities

- **Fitted words**: per part, the words as typed and, per set syllable, its text, first note start, number of notes and
  whether it is stressed; plus the counts and the share.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: After a fit, 0 notes differ from before (every note of every part, compared one by one).
- **SC-002**: The report of the planted 4/4 song names the share and the left-out syllables exactly.
- **SC-003**: The exported file has exactly as many lyric events as set syllables, at the expected ticks; a song without
  words exports the same bytes as before.
- **SC-004**: The 3/4 and 6/8 songs give the expected groups and shares.

## Assumptions

- "The studio" is the studio window; the command is `studio lyric fit` on the studio command line (no MCP tool in this
  id).
- Words are stored with the song's other stored settings (`lyric.track.<part id>`), one entry per part; no change to MGL.
- Lyric events use the MIDI lyric meta event and hold the syllable's text only (Clarifications).
- The fit is a person's own edit, so it is committed directly (like an edit applied by hand), not staged for approval.
