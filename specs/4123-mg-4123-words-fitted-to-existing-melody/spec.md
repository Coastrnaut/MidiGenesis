# Feature Specification: A person can fit marked words to a melody that is already in the song

**Feature Branch**: `fix/lyric-fit` (moved from fix/campaign-export-faults on 2026-12-22, lead)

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

### Session 2026-12-23

The lead asked for US5 (FR-007, FR-008) after an independent reader's report; the open points were answered with the
recommended default.

- Q: Are the words told before or after a compile? → A: Before, wherever a compile already asks about lost music (the
  second Apply of the plan editor, `--replace` of `plan apply`); a new question is not added to the ways that have none,
  they say it right after, because one Undo brings the version with the words back.
- Q: Should a compile carry the words into the new version instead? → A: No. The new notes are other notes, and words
  placed on them unseen would be a guess; the person fits them again.
- Q: Does a left-out syllable make an export fail or ask? → A: No. The file is right without it; the export report names
  it, as it names other things a file does not hold.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Fit words from the command line (Priority: P1)

A songwriter has a finished lead melody and types the words with syllables split by `-` and stressed syllables marked
by a leading apostrophe ("'ev-ery 'night I 'call"). One command fits them to the part: each syllable gets one or more
consecutive notes, the notes stay exactly as they are, the share of stressed syllables on strong beats is shown and
every left-out syllable is named.

**Why this priority**: the setter exists but nobody can reach it.

**Independent Test**: `studio lyric fit --track <lead> --lyrics TEXT` on a stored song.

**Acceptance Scenarios**:

1. **Given** a song in 4/4 whose lead plays 8 quarter notes over bars 1-2, **When** `'ev-ery 'night I 'call` (5
   syllables, 3 stressed) is fitted, **Then** a new version holds the words, every note of the song is unchanged, and the
   output shows ev, ery, night, I on one note each and call on 4 notes, `3 of 3 stressed syllables on strong beats` and
   `0 left out`.
2. **Given** the same words on a lead of 4 quarter notes (bar 1 only), **When** they are fitted, **Then** ev, ery, night
   and I are set, `2 of 2 stressed syllables on strong beats` is shown and the extra syllable is named: `left out: call`.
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

---

### User Story 5 - Nothing of the words is lost without a word (Priority: P2)

A person who fitted words compiles the plan again, or moves notes and exports. Both can lose words. The product says
which, and where they still are.

**Why this priority**: the loss itself is correct, but a silent loss is found only when the singer has no text (added
2026-12-23 after an independent reader's report).

**Independent Test**: fit words, press Apply in the plan editor, and export after moving a note.

**Acceptance Scenarios**:

1. **Given** a song that follows its plan and has fitted words on the part Lead, **When** the person presses Apply in the
   plan editor after a dry run, **Then** nothing is compiled yet and the message names the part and its words and says that
   the current version keeps them in the history; a second Apply compiles, and Undo brings the words back.
2. **Given** the same song, **When** `plan apply` runs without `--replace`, **Then** it refuses (exit 7) with the same
   sentence and writes nothing; **When** it runs with `--replace`, **Then** it compiles and its `warnings` name the
   dropped words and say that the version before keeps them.
3. **Given** the same song, **When** the person loads a plan with "Load MGL plan" in the composer workbench, or presses
   Apply in a document without a song workspace (both compile in one step, as today), **Then** the message right after it
   names the dropped words and says that the version before keeps them.
4. **Given** a song without fitted words, **When** a plan is compiled in any of these ways, **Then** the questions and
   messages are the ones of before.
5. **Given** five fitted syllables of which two no longer have a note starting at their place, **When** the song is
   exported, **Then** the export says that 2 syllables of that part are left out, and gives each one's text and bar; an
   export that leaves out none says nothing about words.

### Edge Cases

- Fitting again replaces the earlier words of that part (one set of words per part).
- Words given for an unknown part, or text that is not valid marked words, are refused with the reason; nothing is
  stored.
- A locked part can still get words: the words change no note (the lock protects notes).
- A part whose melody has more than 4,096 note starts is refused, as the setter does.
- A part without notes is refused by the command ("this part has no melody to fit"); nothing is stored.
- When the part's notes change after a fit, the stored words keep their ticks; on export a syllable whose tick no longer
  starts a note of that part is left out (never moved) and named (FR-008), and a new fit replaces the entry.
- Words given with `--lyrics` on generate keep writing their own notes (MG-1613, unchanged).
- A fit changes no note, so a song that follows its plan keeps the plan attached (lead correction 2026-12-23; the
  fitted words are left out of the music comparison, as locked bars are by MG-3933). Known limit: the hook mark
  (`studio edit hook`, Edit > Mark selection as hook) is also a stored setting that changes no note, and it still
  detaches an attached plan; it is left as it is here.
- A plan compiled again writes new notes and a new song, so earlier fitted words are not carried into it (fit again); the
  person is told which words (FR-007).
- Hand edits and fitted words in one song: the question before a compile names both losses in one message.
- Long words are cut in a message (about 60 bytes per part, at a whole character, then "..."), and at most four parts are
  quoted, then the number of further parts. The words of a part that was removed are named as those of "a removed part".
  A stored entry that cannot be read holds no words to name and asks nothing.
- The person's words are shown as typed and never read as formatting.
- An export that gives no export report today (`studio snapshot --out FILE.mid`) gives none for the words either.
- Other ways to get a new song from a plan are not part of this id: the approval of a composer session, which starts from
  its own compile, the song proposals of the MCP tools, and the commands and windows that write a new song to a draft
  branch (`studio song create`, `studio auto run`, `studio auto album` and the studio's album loop, a song from one
  sentence): the song they start from keeps its words on
  its own branch.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: `studio lyric fit --track ID --lyrics TEXT` MUST fit marked words to one part's existing notes with the MG-1476 setter and store
  the result as a new version of the song (needs `--base-revision` unless `--dry-run`) in which no note, chord, section
  or part setting changes.
- **FR-002**: Its report MUST show each set syllable with its first bar and number of notes, the stress share
  ("N of M stressed syllables on strong beats", N = stressed set syllables on a strong place, M = stressed set
  syllables), the count of left-out syllables and their text (the syllables after the last one that gets a note start,
  in typed order). Without stress marks it says "no stress marks were given"; with marks but no stressed syllable set,
  the share line says "no stressed syllable was set".
- **FR-003**: The studio window MUST offer the same fit (part, words, Fit, Save) with the same report text before the
  person saves, and save it as the next version. Every control has a visible label and is reachable with the keyboard
  (Tab order part, words, Fit, Save, Close).
- **FR-004**: The stored words MUST survive save and reopen and MUST be written on MIDI export as one lyric event per set
  syllable on the part's track at its first note.
- **FR-005**: A song without stored words MUST export byte-identically to today.
- **FR-006**: The strong places MUST be the setter's: 4/4 eighths 1 and 5 (beats 1 and 3), 3/4 eighth 1 (beat 1),
  6/8 eighths 1 and 4; an onset off the eighth grid is never strong. In 12/8 the strong places are eighths 1 and 7; in
  every other metre only the first eighth of the bar.
- **FR-007**: Compiling a plan over a song with fitted words MUST tell the person which words are dropped (part and words)
  and that the version before keeps them. Where a compile already has a question for such losses (Apply in the plan
  editor on a song workspace, `plan apply` with its `--replace`), it MUST ask before anything is written, also when the
  plan is attached; where it has none (Load MGL plan, Apply in a document without a workspace), the message after it MUST
  say so. `plan apply --replace` MUST name them in its `warnings`. A song without fitted words MUST see the same questions
  and messages as before.
- **FR-008**: A MIDI export that leaves out fitted syllables because no note of the part starts at their place any more
  MUST name them in its export report: per part how many, and each one's text and bar (at most 50 per part, then the
  number of the rest). The file's bytes MUST stay the same as without the message, and an export that leaves out none MUST
  give no such line.

### Key Entities

- **Fitted words**: per part, the words as typed and, per set syllable, its text, first note start, number of notes and
  whether it is stressed; plus the counts and the share.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: After a fit, 0 notes differ from before (every note of every part, compared one by one).
- **SC-002**: The reports of the two 4/4 songs of US1 AC1-AC2 match their texts exactly.
- **SC-003**: The exported file has exactly as many lyric events as set syllables, at the expected ticks; with those events
  taken out it is byte for byte the export of the song before the fit (so a song without words exports as today).
- **SC-004**: Fixed fixtures, words `'sun-ny 'day` on one bar of 6 eighth notes: in 3/4 sun, ny on one note each and day
  on 4, `1 of 2 stressed syllables on strong beats`; in 6/8 sun on 1, ny on 2 and day on 3 notes, `2 of 2`.
- **SC-005**: In each of the four ways of US5 AC1-AC3 the fixed fixture's part and words stand in the message, and 0
  versions are written before the person has confirmed where a question exists.
- **SC-006**: In the fixture of US5 AC5 the report names exactly the 2 of 5 syllables that are not in the file, and the
  file has the other 3.

### Traceability to the ledger acceptance

- AC-1 (studio and one command, all notes unchanged) → FR-001, FR-003, SC-001, US1, US2.
- AC-2 (stress share shown, left-out syllables named) → FR-002, SC-002, US1 AC1-AC2.
- AC-3 (words saved and written as lyric events) → FR-004, FR-005, SC-003, US3.
- AC-4 (3/4 and 6/8) → FR-006, SC-004, US4.
- Added on the lead's word of 2026-12-23, beyond the ledger text → FR-007, SC-005 and FR-008, SC-006, US5.

## Assumptions

- "The studio" is the studio window; the command is `studio lyric fit` on the studio command line (no MCP tool in this
  id).
- Words are stored with the song's other stored settings (`lyric.track.<part id>`), one entry per part; no change to MGL.
- Lyric events use the MIDI lyric meta event and hold the syllable's text only (Clarifications).
- Offline: no provider, no network, no AI step; the words are the person's own text.
- The fit is a person's own edit, so it is committed directly (like an edit applied by hand), not staged for approval.
- Public pages: docs/cli/README.md names the fit, its loss on a compile, the left-out syllables of an export and
  `plan apply --replace`; docs/guides/professional.md lists the lines of the export report. Both change with US5.
