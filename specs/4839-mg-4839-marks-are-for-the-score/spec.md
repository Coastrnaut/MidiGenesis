# Feature Specification: STACCATO, ACCENT and MARCATO are described as marks for the score

**Feature Branch**: `feat/mg-4837-4839-true-texts`

**Created**: 2026-12-25

**Status**: Draft

**Input**: MG-4839, ruling 297: "correct the text, leave the sound alone."

## Background (facts at 5403759da5, by reading; the sound was measured by research, R282 item 6)

- A plan can mark notes in a `PATCH`: STACCATO, LEGATO, ACCENT, TENUTO, MARCATO. The program keeps the mark beside the note. Length and velocity stay.
- The usual MIDI file has no trace of the mark. MusicXML writes it, and an export for instruments with key switches uses it.
- The coverage page promises "Detached, shortened note", "Emphasized attack" and "Strongly accented". The reference that AI models read teaches
  STACCATO in an example, with an ordinary length. Compile says nothing.
- Two other functions do shorten notes: the expression strategy `ex_articulation_contrast` and the staccato of the rhythm guide. Their texts are true and stay.

**Words used.** *Mark*: one of the five words above, written after ARTICULATION. NORMAL is no mark.

## Clarifications

### Session 2026-12-25

No person was asked: this was an unattended run. Each answer is the recommended default and can be changed.

- Q: One note for each mark, or one for the song? → A: One for the song, at the first mark.
- Q: Does a mark together with a short length still give the note? → A: Yes. The program can't know what the writer expects, and it is only a note.
- Q: Does `mgl validate` say it too? → A: Where it compiles the plan, yes. The check of the text alone doesn't.
- Q: Does the reference for AI models change here? → A: No. The corrected text is a new version in MG-4867, used after the owner's yes.
- Q: Are the 108 templates that all use I, IV, V, I (named in the ledger line) part of this? → A: No. Ruling 297 is about the marks. It stays open and is reported.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - The pages say what a mark does (Priority: P1)

**Why this priority**: a person who believes the page writes marks and hears nothing.

**Independent Test**: read the five entries of the coverage page.

**Acceptance Scenarios**:

1. **Given** the coverage page, the grammar page and the grammar files, **When** a person reads about a mark, **Then** they find: a mark for the score and for
   instruments with key switches; it doesn't change length or velocity; for a short note write a shorter LENGTH, for an accent a higher VELOCITY.
2. **Given** the same pages, **Then** none promises a shorter, stronger or connected note.

### User Story 2 - Compile says it when it matters (Priority: P1)

**Why this priority**: few people read the page before they write the plan.

**Independent Test**: compile a plan with three marked notes.

**Acceptance Scenarios**:

1. **Given** a plan with several marks, **When** it is compiled, **Then** there is exactly one note with the same words, at the line of the first mark. It isn't
   an error or a warning.
2. **Given** a plan without marks, or with NORMAL only, **Then** the note doesn't appear.

### User Story 3 - The sound stays (Priority: P1)

**Why this priority**: songs that exist must not change.

**Independent Test**: two plans that differ only in the mark.

**Acceptance Scenarios**:

1. **Given** the two plans, **When** both are compiled, **Then** every note has the same start, length, pitch and velocity, and the MIDI files are equal.
2. **Given** a later change that makes a mark sound, **Then** a test asks for new texts.

### Edge Cases

- A mark for a whole region counts like a mark on one note.
- A plan that isn't compiled because of an error gets the errors, not the note.
- A song read back from a MIDI file and written as a plan can hold marks. It then gets the note.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The coverage page, the grammar page and the grammar files MUST say of the five marks what User Story 1 says, from one source text where the program writes them.
- **FR-002**: No text about a mark MAY promise a change of length, attack or connection as long as a mark changes nothing.
- **FR-003**: Compile MUST give exactly one note for a plan with one or more marks, at the first mark, and none for a plan without.
- **FR-004**: Lengths, velocities, starts, pitches and the usual MIDI file MUST stay byte for byte as they are.
- **FR-005**: The new message MUST be in the program's list of messages, with an example.
- **FR-006**: The reference for AI models MUST keep its bytes. Its new wording is MG-4867's: a new version that stays unused until the owner says yes.

### Acceptance points and planted faults

Decision 494 (owner, 2026-12-31): outside money, keys, consent, privacy and lost work, a test or a reader's judgement is enough.

| Point | Requirement | Test | Planted fault |
|---|---|---|---|
| AC-1 | FR-004 | `mgl.mg4839_marks.sound` | a staccato mark halves the length |
| AC-2 | FR-003 | `mgl.mg4839_marks.note` | the note is removed; the note comes once per mark |
| AC-3 | FR-001, FR-002 | `mgl.mg4839_marks.texts` | "Detached, shortened note" is back |
| AC-4 | FR-005 | `mgl.diagnostic_registry` family | the message isn't in the list |
| AC-5 | FR-006 | the version tests of the model texts | a changed byte in the old text |

## Success Criteria *(mandatory)*

- **SC-001**: For all five marks the notes and the MIDI file are equal to those without a mark.
- **SC-002**: A plan with any number of marks gives one note, a plan without gives none.
- **SC-003**: No page of the program promises a sound for a mark.

## Assumptions

- The export for key switches and MusicXML stays as it is.
- The text version for AI models is shared with MG-4837 and MG-4867, so that the owner is asked once.
- The generated lists (coverage page, grammar files, list of messages, quality report) are written by the built program, in a separate last commit.
