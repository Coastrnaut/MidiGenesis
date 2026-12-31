# Feature Specification: The offline composer no longer cuts the first note of a section to a few ticks

**Feature Branch**: `feat/mg-5403-5404-early-note`

**Created**: 2026-12-31

**Status**: Draft

**Input**: MG-5403 of the ledger: "a humanized note that starts just before section B is given to section A and shortened to the end of A"

## Words

- **Tick**: the smallest step of time in a song. A quarter note is 480 ticks.
- **Humanizing**: the program moves each note a little, at most 20 ticks early or late, so that it sounds played.
- **Early first note**: a note that starts at most 20 ticks before a bar line and still sounds after that line. It was written for
  the bar after the line.
- **Part**: up to eight bars of one track inside one section. The offline composer writes a song part by part.
- **Reference**: the whole song as the generator made it, before it is written part by part. `midigenesis generate` shows it.

## Clarifications

### Session 2026-12-31

Nobody could be asked. Each answer is the recommended one, chosen by the author; the lead can change it before the join.

- Q: Does the rule also move an early first note at a part boundary inside a section (every eight bars)? → A: No. These notes are
  whole today: the composer shortens a note only where its section ends, not where a part ends (research.md R2). Moving them would change
  the hash of nearly every longer song without any audible change.
- Q: May this feature join without MG-5404? → A: No. The two join together (lead, 2026-12-31).
- Q: What happens to a compose that was interrupted before the change? → A: Offline composing has no "go on": a new compose starts from
  the request. The drafts of the stopped one stay as they are and are never read. Only the paid test tool can go on; see FR-010.
- Q: May a provider's answer use the rule too? → A: Yes, at the start of a section only. It gets the same check as an offline part.
- Q: Where does the number 20 stand? → A: In one named constant beside the shared rule. Humanizing and the album's onset window, which
  both hold their own 20 today, take it from there.
- Q: Should the count `clipped_notes` get a second field for early notes? → A: No. Nothing is cut there any more, so nothing is told.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A section starts with its whole chord (Priority: P1)

A person composes a song offline. Where section B starts, the first notes last as long as they were written. Today some of
them last 1 to 17 ticks, about a hundredth of a second: the chord is missing for up to eight bars.

**Why this priority**: it is the fault. In the default song with seed 7, 22 notes are lost this way at five section starts.

**Independent Test**: compose one song and compare the notes at the start of section B with the reference.

**Acceptance Scenarios**:

1. **Given** the preset synthwave, form A:8,B:8 and seed 7, **When** it is composed without review rounds, **Then** the pad's
   note 52 at tick 15359 lasts 3883 ticks and the song holds it once.
2. **Given** the same song, **When** every early first note of section B is compared with the reference, **Then** start, length,
   pitch and loudness are the same (six notes: bass 1, lead 1, pad 4).

---

### User Story 2 - A note of section A still ends with section A (Priority: P2)

A note that was written for section A and sounds over its end is shortened there, as today, and the count of shortened notes
tells only about these.

**Why this priority**: the shortening is wanted where two sections meet; only the choice of the note was wrong.

**Independent Test**: compose the same song and read the count `clipped_notes` and the last notes of section A.

**Acceptance Scenarios**:

1. **Given** the song of story 1, **When** it is composed, **Then** `clipped_notes` is 5 (today 11: six of these were early first
   notes) and no note of section A sounds after bar 8.
2. **Given** a note that starts 21 ticks before section B and sounds past the line, **When** the song is written, **Then** it stays
   with section A and is shortened.

---

### User Story 3 - The first note does not depend on the part before (Priority: P2)

When section A is written by a provider, or is missing, section B still starts with its first note.

**Why this priority**: today the first note of B is lost with the part before it, and nothing says so.

**Independent Test**: compose with section A's part of one track held back and look at the start of B.

**Acceptance Scenarios**:

1. **Given** a song whose section A of the pad is not written, **When** it is composed, **Then** the pad's four early first notes of
   section B are in the draft, whole.
2. **Given** a song whose section A of the pad comes from a provider, **When** it is composed, **Then** the same four notes are there
   once.

---

### User Story 4 - Songs that exist stay as they are (Priority: P1)

Opening, exporting or replaying a song that was composed before the change gives the same bytes.

**Why this priority**: a song a person has kept must not change by itself.

**Independent Test**: open a song folder made by the program before the change; compare the hashes of its versions.

**Acceptance Scenarios**:

1. **Given** a song folder composed by the earlier program, with a kept review round, **When** the new program opens and exports it,
   **Then** every version has the hash it had and the stored round still gives its recorded version.
2. **Given** a compose that was stopped by a kill before the change, **When** the person composes again after it, **Then** the new song
   is composed from the start by the new rule; the drafts left by the stopped one are unchanged and no note of them is used.
3. **Given** the changed program, **When** its source is read, **Then** the number 20 for early notes stands in one place, and humanizing, the
   shared rule and the album check read it there (FR-008).
4. **Given** the song of story 1, **When** it is composed offline, **Then** the output has the same fields and sentences as before, only numbers
   differ, and no connection is opened (FR-012).

### Edge Cases

- **A note 1 to 20 ticks before a section that ends before or exactly on the line** (a grace note): it belongs to section A.
- **An early note at the end of the last section**: no section starts there, so nobody else would write it. It stays with the last
  section and is shortened, as today.
- **An early first note and a short note with the same start and pitch**: one note is left, the longer one (MG-2166). It is written
  with section B. Section A does not write the short one, because two notes on one start and pitch make the program refuse a part.
- **Another part that has notes in the last bar of section A**: the early first note counts in the first bar of B, where it belongs. The
  two parts are not in conflict; both are written.
- **An early first note that sounds over the end of its own section B**: it is shortened at the end of B and counted.
- **A part boundary inside a section** (every eight bars): the early first note there is already written whole today, with the part
  before. This stays, note for note.
- **An answer of a provider that itself starts at most 20 ticks early at the start of a section**: accepted, by the same rule. An
  answer with a note 21 ticks early is refused, as today.
- **A song with another metre or a change of metre**: the line is the first tick of the section, so nothing else is needed.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: A note that starts at most 20 ticks before the start of the next section and sounds past that start MUST be written
  with the next section, with its start, pitch and loudness, and with its length (shortened only at the end of that next section).
- **FR-002**: Each note of the reference MUST be written at most once.
- **FR-003**: A note that belongs to a section and sounds over its end MUST be shortened there, and `clipped_notes` MUST count exactly
  these notes.
- **FR-004**: Whether an early first note is written MUST NOT depend on who writes the section before, or whether it is written.
- **FR-005**: The check of a part MUST accept an early first note at the start of a section and MUST still refuse every other note
  that starts before the part. Checks of edits outside the composer MUST stay as they are.
- **FR-006**: An early first note MUST count in the bar it belongs to, so its part is not in conflict with a part that has notes in the bar
  before.
- **FR-007**: One shared rule MUST decide "early first note", with the reach as an input. MG-5404 (rewritten bars) and MG-4346 (paid
  section edits) use this same rule; MG-4346 gives the reach of its lane.
- **FR-008**: The number 20 MUST stand in one named place. Humanizing, the shared rule and the album check that reads onsets near a
  seam MUST take it from there.
- **FR-009**: Reading, exporting and replaying stored songs MUST give the bytes they gave before. No stored song is rewritten.
- **FR-010**: A compose that was interrupted MUST NOT be mixed with a new one: a new compose uses the request only. The fixed
  text of the requests to a provider MUST stay the same. What a tool answers may differ, because it reads the draft with its longer notes.
  A paid test run (`real_validation fullsong --checkpoint`) stopped before the change goes on after it as far as its requests are the same:
  saved answers are used by their request hash; an answer whose request differs is refused with
  `real.replay_diverged` and never sent again (as today).
- **FR-011**: The report's count of notes that sound outside their section MUST use the same rule, so an early first note is not counted.
- **FR-012**: The feature MUST show no new sentence, field or option to the person, and MUST make no outbound connection.

### Key Entities

- **Reach**: how many ticks before a line a note may start and still belong to the bar after it. 20 for humanized songs.
- **Part scope**: the bars a part may write. At the start of a section it also takes early first notes.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: In the ten measured songs (see `research.md`), all 101 early first notes that are cut today have the length of the
  reference, shortened only at the end of their own section.
- **SC-002**: In these songs the number of notes stays the same: no note is lost and none is written twice.
- **SC-003**: `clipped_notes` of synthwave A:8,B:8 seed 7 falls from 11 to 5, with six notes fewer cut at the start of B.
- **SC-004**: Every golden hash that changes is named in `research.md` before the branch joins; no other one changes.
- **SC-005**: A stored song made before the change has the same version hashes after it.

## Assumptions

- The rule works by distance, because a note does not store the bar it was written for. It cannot tell a humanized note from an
  anticipation that was meant to be up to 20 ticks early. Both then belong to the section after the line.
- New drafts sound different at section starts, so the owner is asked before this joins.
- Writing one bar again (review rounds, edits, AI tools) still decides by the start tick until MG-5404. A review round that writes the
  first bar of B again then leaves a whole early chord beside the new one, where today only a few ticks were left. So the two
  features join together, never MG-5403 alone.
- MG-834 (review rounds on a composed draft) is done; nothing else has to come first.
