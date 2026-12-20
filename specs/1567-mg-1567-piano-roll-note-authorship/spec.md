# Feature Specification: Who wrote each note in the piano roll

**Feature Branch**: `feat/g-pianoroll`

**Created**: 2026-12-20

**Status**: Draft

**Input**: MG-1567 (CAP-0200; actor musician; artifact piano roll; "measure"). AC-1: Each note or track shows whether a
person or a model wrote it, and a later edit by another author changes only the notes it touched. Test
`backlog.cap_0200.ac01_note_authorship_shown` (fail: all notes are labelled with the last editor).

## Clarifications

### Session 2026-12-20

Answered with documented, reversible defaults (autonomous run, no owner question).

- Q: What text mark shows the author in a note's label? → A: "AI" before the label for a model's note, "?" for unknown, no mark for a person's note; the roll's tooltip explains the marks once, and every note's spoken description names the author in words.
- Q: Where is the track authorship shown? → A: In the roll's description for the active track (its tooltip and the text screen readers read): "Track <name>: 13 notes by a person, 3 by a model" (an author with no notes is left out; an empty track says "no notes").
- Q: Which versions count? → A: The first-parent line of the current branch, oldest to newest; a merge version gives its author to the notes it changed relative to its first parent.
- Q: When is authorship recomputed? → A: Whenever the shown song changes (a new version); it is display state only.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - See which notes the model wrote (Priority: P1)

A musician works on a song with an assistant. In the piano roll each note says whether a person or a model wrote it,
so the musician can see at a glance which parts of a melody are their own and which the model proposed and they
accepted.

**Why this priority**: the musician needs to know what is theirs before they publish, credit or rework a part.

**Independent Test**: make a song where a person writes some notes and a model's version changes others; read the
authorship of every note in the roll.

**Acceptance Scenarios**:

1. **Given** a song whose notes were all written by a person, **When** a model's version changes two notes and adds
   one, **Then** those three notes show "model" and every other note still shows "person".
2. **Given** that song, **When** the person later changes one of the model's notes, **Then** only that note shows
   "person" again; the other two model notes still show "model".
3. **Given** the roll, **When** the musician looks at a track, **Then** the track says whether its notes were written
   by a person, by a model, or by both (with counts).

### User Story 2 - Read it without colour (Priority: P2)

The authorship is told in words and a text mark, not by colour alone, and is part of the note's spoken description
for screen readers.

**Acceptance Scenarios**:

1. **Given** a model-written note, **When** it is drawn wide enough for a label, **Then** its label carries a text
   mark for the model; **And** its accessible description says "written by a model".

### Edge Cases

- A song that is not in a song workspace (no version history): authorship is not known; nothing is marked and the
  roll says so once ("authorship unknown: the song has no version history").
- A version made by restoring, undoing or redoing: notes it brings back keep the authorship they had in the version
  restored; notes it changes otherwise take the author of the version.
- A person approving a model's proposal (the version records a model): the notes it changes are "model".
- Imports and other system versions: "person" is not claimed; the notes show "unknown" until someone edits them.
- A note whose only change is that it was locked or unlocked keeps its authorship.
- Very long histories: authorship is computed from at most the newest 1000 versions; notes untouched in that window
  take the author of the oldest version read, and the roll's description adds "(read from the newest 1000 versions)".

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Each note in the roll MUST show its author: person, model, or unknown.
- **FR-002**: A version MUST give its author only to the notes it added or changed (start, length, pitch, velocity,
  articulation, motif, or track); every other note keeps the author it had.
- **FR-003**: A version is a model's when it was made by an assistant role or records a model whose proposal was
  accepted; made by a person otherwise; system versions (imports) are "unknown".
- **FR-004**: The active track MUST show whether its notes were written by a person, a model or both, with counts
  (the roll's tooltip and accessible description).
- **FR-005**: The authorship MUST be readable without colour (text mark in the label, words in the description).
- **FR-006**: Authorship MUST be derived from the stored version history only; it never changes the song, is never
  written anywhere and needs no provider contact.
- **FR-007**: Without a version history the roll MUST mark no note and say authorship is unknown.

### Key Entities

- **Note authorship**: for each note (by its stable id): person, model or unknown.
- **Track authorship**: per track, counts of person, model and unknown notes.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: In the acceptance check, after a model version touching 3 of 16 notes, exactly those 3 notes show
  "model" and the 13 others "person"; after a person edit of 1 model note, exactly 2 notes show "model".
- **SC-002**: 100% of shown authorship marks have a text form (no colour-only cue).

## Assumptions

- Songs in the studio are kept in a song workspace with recorded versions (the default for saved projects); plain
  documents without history show "unknown".
- A note is the same note across versions when its stable id is the same.
