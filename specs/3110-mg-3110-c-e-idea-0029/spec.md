# Feature Specification: A song from a brief names the words it did not use

**Feature Branch**: `feat/g-task-runs`

**Created**: 2026-12-21

**Status**: Draft

**Input**: MG-3110: "Two briefs differing only in an unsupported word produce a notice naming that word, and a brief adding a
supported constraint changes the plan; oracle: pass when it holds; planted run where it does not (test must reject)"

## Background

`midigenesis_ws compose --brief` writes a song from a description without a model. It reads genre, tempo, key, metre,
length, instruments and a stated title. All other words are dropped, and today nobody is told. A person who writes "with
bagpipes" believes the song has them.

- **Unused word**: a word of the brief's text that changed nothing in the song and that the composer does not know.
- **Common word**: a word that asks for nothing by itself ("a", "the", "with", "song"). It is never named.
- **Plan**: what the composer is asked for: genre, tempo, key, metre, sections and parts.

## Clarifications

### Session 2026-12-21

- Q: Which brief? → A: The one of `compose --brief`, the offline route from words to a song (Assumptions).
- Q: How is "unsupported" decided? → A: By effect: the plan without the word is the same, and the composer does not know
  the word (FR-002); no list of bad words is kept.
- Q: Are mood words supported? → A: The plan reads them but no note depends on them, so they are named (Edge Cases).
- Q: Is the note a warning that stops the compose? → A: No; the song is written and the exit code stays (FR-001, FR-005).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - The person learns which words had no effect (Priority: P1)

A person composes from a brief. The song is written as before, and a note names the words that had no effect, so the person
can say it another way or choose an option.

**Why this priority**: it is the acceptance criterion.

**Independent Test**: compose from pairs of briefs and compare notes and plans.

**Acceptance Scenarios**:

1. **Given** two briefs that differ only in one word the composer does not know, **When** both are composed, **Then** the
   plans are the same and the note of the second names that word; the first has no such word in its note.
2. **Given** two briefs of which the second adds a supported constraint, **When** both are composed, **Then** the plans
   differ in that constraint and the added words are not named.
3. **Given** a brief of supported and common words only, **When** it is composed, **Then** there is no note.
4. **Given** a genre chosen as an option, **When** the brief names another genre, **Then** that word is named, because the
   option replaced it.
5. **Given** a composer that drops a word without a note, names a used word, or ignores a supported constraint, **When** the
   test reads its answers, **Then** the test fails.

### Edge Cases

- Two words for one thing ("piano" and "keys"): both are known, neither is named.
- Mood words ("dark", "calm"): the offline composer writes no different notes for them, so they are named.
- A stated title: its words are used, as the title.
- The same unused word twice: named once, as first written.
- Very many unused words: the text line shows 12 and the number of the others; the data output lists all.
- No brief: no note.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: After a compose from a brief, the text output MUST hold one line that names the unused words in the order of
  the brief, and the data output MUST list them; without unused words both MUST stay as they are today.
- **FR-002**: A word MUST be called unused only if the song's plan and stated title are the same without it and it is not known by
  itself or as part of a phrase that was read.
- **FR-003**: Common words MUST NOT be named.
- **FR-004**: The structured fields and options that win over the text MUST count: a word they replaced is unused.
- **FR-005**: The note MUST NOT change the song.
- **FR-006**: The words MUST stay on the person's machine: they are printed, not stored or sent.

### Key Entities

- **Unused words**: a list of words as the person wrote them, each once.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: In 5 of 5 pairs that differ in one unknown word, exactly that word is added to the note and the plan is equal.
- **SC-002**: In 6 of 6 pairs that add a genre, tempo, key, metre, length or instrument, the plan changes and no added word is
  named.
- **SC-003**: A brief of 16,000 characters gets its note within 5 seconds.
- **SC-004**: 3 of 3 planted composers are rejected: a silent one, one that names a used word, one that ignores a constraint.

## Assumptions

- "Brief" is the description given to `compose --brief`, as text or in a brief file; its other fields (instruments,
  constraints and so on) are not words and are outside this feature.
- Words are read as the composer reads them; no spelling help and no meaning is guessed.
- MG-2207 asks for the same notice beside the plan of a prompt; this function can serve it later.
