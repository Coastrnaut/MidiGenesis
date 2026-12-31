# Feature Specification: A plan never retunes locked music

**Feature Branch**: `feat/mg-4818-song-data-kept` (ledger id MG-4818, spec folder `specs/4818-mg-4818-locked-tuning`)

**Created**: 2026-12-25

**Status**: Draft

**Input**: MG-4818; sweep Q-1; lead ruling 290 (2026-12-25): with locked pitched music a tuning change is refused like any
other lock violation and the message names the tuning; a plan without TUNING keeps the song's tuning and says so. Lead ruling
295 (2026-12-25, extends 290): what counts is the sound; in a tuned song a change of KEY retunes too, because the tuning is
built on the tonic, so it is refused as well and the message names both the key and the tuning. Reproduced by research run R284
(80 of 148 runs changed how locked notes sound or lie, none named the lock).

## Background

A plan may give the song a tuning other than twelve equal semitones (`TUNING`). The tuning belongs to the whole song: the
exported MIDI bends every pitched note to it. When a plan is compiled over an existing song, the new song takes the tuning
of the plan, or none when the plan has no `TUNING`. The lock check compares notes, controllers, chords, sections, tempo,
metre and key, but not the tuning. So a locked lead keeps its note numbers and still sounds at another pitch, and nobody is
told. A merge takes the other version's tuning in the same way.

## Clarifications

### Session 2026-12-25 (decided by documented default; the lead ruled 290 and 295)

- Q: Which locks protect the tuning? → A: every lock that protects the pitch of a sounding note (Edge Cases); a lock on a chord
  name alone or on the time alone does not.
- Q: Does a tuning change that happens to leave the locked pitch classes alone pass? → A: no. Ruling 290 refuses any tuning
  change under a lock; one rule is easier to understand than a list of pitch classes.
- Q: Is a plan with another KEY refused in a song without a tuning? → A: no, a key change alone moves no note (MG-4819 names it).
- Q: What does a route do that compiles without the song under it because nothing is locked? → A: as today (Assumptions).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A new tuning is refused while pitched music is locked (Priority: P1)

A person has locked the lead of a song in one tuning and applies a plan with another tuning.

**Why this priority**: a lock is the person's promise from the program; here it is broken without a word.

**Independent Test**: a song in tuning A with one locked lead; apply a plan with tuning B by each route; compare the song and
its exported MIDI before and after.

**Acceptance Scenarios**:

1. **Given** a song in tuning A with a locked pitched track, **When** a plan with tuning B is applied in the plan editor, loaded
   in the composer workbench, applied by `studio plan apply`, compiled by `mgl compile --base`, compiled through MCP over the
   song, stored as a whole song by `studio do change.commit` or approved as a change of an AI, **Then** it is refused, the message names the lock and both tunings, nothing is written, and the song stays as it was.
2. **Given** the same song, **When** the same plan with tuning A is applied, **Then** it is accepted, and the locked track's
   notes sound at the same pitch in the exported MIDI, read from note numbers, pitch bends and key-tuning messages.
3. **Given** a song in which only drums are locked, **When** a plan with tuning B is applied, **Then** it is accepted.
4. **Given** a song without a tuning and a locked lead, **When** a plan with tuning B is applied, **Then** it is refused, and the
   message names the present tuning as "12 equal semitones".
5. **Given** a song in tuning A and a locked lead, **When** a plan with the same `TUNING` line but another `KEY` is applied, **Then**
   it is refused, and the message names both keys and the tuning.

---

### User Story 2 - A plan without TUNING keeps the tuning (Priority: P1)

A person applies a plan that says nothing about the tuning to a song that has one.

**Why this priority**: most plans, above all those an AI writes, have no `TUNING`; today each of them removes the tuning.

**Independent Test**: compile a plan without `TUNING` over the song of story 1 and compare the exported MIDI.

**Acceptance Scenarios**:

1. **Given** a song in tuning A with a locked lead, **When** a plan without `TUNING` is applied by any route of story 1, **Then** it
   is accepted, the song is still in tuning A, the locked lead sounds at the same pitches in the exported MIDI, and the answer says that the plan has no `TUNING` and that the song keeps tuning A.
2. **Given** a song without a tuning, **When** a plan without `TUNING` is applied, **Then** the song's bytes and the answer are what
   they are today.

---

### User Story 3 - A merge leaves the tuning out and says so (Priority: P2)

**Why this priority**: the same broken promise on a rarer route.

**Independent Test**: merge a draft that differs from the main version only in its tuning.

**Acceptance Scenarios**:

1. **Given** a main version with a locked lead in tuning A and a draft in tuning B, **When** the draft is merged, **Then** the main
   version keeps tuning A and the merge names the tuning setting as left out because of a lock.
2. **Given** the same without a lock, **When** the draft is merged, **Then** the tuning comes over as today.

### Edge Cases

- Locked music is: a locked pitched track with notes, a locked note of a pitched track, and a locked section or a region lock on
  notes in whose bars a pitched track in its scope sounds. Region locks that cannot be read count as a lock on the whole song.
- A lock on a chord name alone does not count: it fixes the harmony, not a sounding note.
- A region lock on the time only does not count: it leaves the pitch free.
- Two tunings with the same shifts are the same tuning, whatever they are called. No tuning equals twelve equal semitones.
- A stored tuning that cannot be read is compared as text, so it can't change under a lock either.
- Undo, redo and restore take the lock and the tuning back together; a lock that both versions have still protects its music.
- The kept tuning needs more channels than a MIDI file has, because the plan adds parts: refused as for a tuning in the plan.
- Unlocking and retuning in one step is refused, as for every other content.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The shared lock rule MUST count a changed tuning as a violation when the earlier version has locked pitched music
  as defined under Edge Cases, and MUST NOT count it otherwise.
- **FR-002**: The refusal MUST name the locked music, the tuning before and the tuning after, and also both keys when the key
  changes with it.
- **FR-003**: Every route of story 1 MUST refuse before anything is written; the song, its versions and its files stay as they were.
- **FR-004**: A plan without `TUNING` compiled over a song MUST keep the tuning of that song, exactly as stored.
- **FR-005**: Every route of story 1 MUST say that the tuning was kept, by name, when FR-004 applies.
- **FR-006**: A merge MUST leave a tuning out that FR-001 forbids and name it with the reason "locked".
- **FR-007**: A song without a tuning, and a plan compiled without a song under it, MUST give the bytes, hashes and answers of today.
- **FR-008**: A removed or absent tuning comparison MUST turn a test red (planted fault).

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: On all six routes, 0 of the tried changes of tuning alter the exported MIDI of a locked pitched part.
- **SC-002**: On all six routes a refused or kept tuning is named in the answer.
- **SC-003**: No pinned or golden song changes.

## Assumptions

- Where a route compiles without the song under it (the window and `studio plan apply` do so when nothing is locked), the plan
  replaces the whole song as today, its tuning included. Keeping it there too is an open question for the lead, not part of this id.
- Undo, redo and restore keep their rule (MG-3931); this id adds only the tuning to what is compared.
- The wording below is a default for the owner: "the song's tuning would change from A to B" and "the plan has no TUNING, so the
  song keeps its tuning A".
