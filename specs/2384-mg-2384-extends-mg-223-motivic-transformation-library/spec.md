# Feature Specification: Masking, inversion and retrograde motif transforms, and melodic builders by alias (extends MG-223 Motivic transformation library)

**Feature Branch**: `feat/r7-g029-song` (spec folder `specs/2384-mg-2384-extends-mg-223-motivic-transformation-library`)

**Created**: 2026-12-22

**Status**: Draft

**Input**: User description: "MG-2384. Extends the passed MG-223 Motivic transformation library. Source R8-111 (R-IDEA-40402, R-IDEA-30511). AC-1: MG-223 covers motif transformations, but not contour builders, call/response, and the eight forms listed by alias (residual). AC-2: masking transform (and inversion/retrograde under this feature) not specified or tested. Library functions next to MG-223's, lock-aware like MG-223. Not added to the strategy catalogue (no catalogue or golden change). Tests backlog.r8_111.ac01 and backlog.r8_111.ac02 with planted faults. No metric registry rows; no provider call."

Source reading (R-IDEA-40402): the melodic builders of the strategy catalogue are six contour phrases, the motif
operators, call-and-response and period pairs, and eight phrase forms (sentence, contrasting period, compound period,
rounded phrase, sequence to cadence, expansion, elision, truncation). They are all registered already (MG-032, MG-033,
MG-059, MG-223, MG-224), but there is no one list that names them by the words a composer or a planner uses ("arch",
"period", "question and answer", ...). R-IDEA-30511 asks for a motif to be developed by named, deterministic
operations including masking, inversion and retrograde; MG-223's figure transforms have neither of the three.

## Clarifications

### Session 2026-12-22

Autonomous run: each answer is the recommended option, a documented reversible default, not an owner approval.

- Q: Should the alias list also name the motif operators that answer a motif (inversion answer, retrograde answer, sequences)? → A: No; it names only the 17 builders of AC-1 (6 contour, 3 phrase pairs, 8 phrase forms). The motif operators already carry plain catalogue names.
- Q: Which inversion axis values are accepted? → A: Any scale degree from -64 to 64; outside that range the request is refused with `motif.bad_param`.
- Q: Does resolving a word give back only the builder, or also its family? → A: Both: the builder's catalogue name and its family (contour, call and response, phrase form).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Mask, invert and reverse a motif without touching locked notes (Priority: P1)

A composer (or the planner) holds a short motif with some notes locked. They silence chosen notes of it (masking),
mirror it around a scale degree (inversion) or play it backwards in time (retrograde). Each operation does exactly what
its name says; locked notes are never changed: inversion leaves a locked note's pitch alone, and masking or retrograde
that would remove or move a locked note is refused with the "locked" failure, as MG-223's other transforms do.

**Why this priority**: These three are the most common development operations and the ask names them directly
(AC-2).

**Independent Test**: For MG-223's reference motif each of the three operations gives a hand-computed result exactly;
their identities hold over 50 random motifs; with one locked note the lock-aware results hold.

**Acceptance Scenarios**:

1. **Given** the reference motif (degrees 0,2,1,4; onsets 0,480,720,960; durations 480,240,240,960; span 1920),
   **When** it is masked with the pattern keep, drop, keep, keep, **Then** the result is notes 1, 3 and 4 unchanged
   and the span is still 1920.
2. **Given** the reference motif, **When** it is inverted around degree 0, **Then** the degrees are 0,-2,-1,-4 and
   the timing is unchanged; **and when** it is reversed, **Then** the onsets are 0,960,1200,1440 with durations
   960,240,240,480 and degrees 4,1,2,0.
3. **Given** random motifs from 50 seeds, **When** the identities are evaluated, **Then** all hold: inverting twice
   around the same degree, and reversing twice, give the motif back; a mask that keeps every note gives it back.
4. **Given** the reference motif with its third note locked, **When** it is inverted, **Then** the third note keeps
   degree 1 and the others invert; **When** it is reversed or the mask drops the third note, **Then** the result is
   the "locked" failure and no motif.

---

### User Story 2 - Name a melodic builder in plain words (Priority: P2)

A composer or the planner names a melodic builder by a common word ("arch", "falling line", "question and answer",
"period", "sentence", "rounded") and gets the registered builder it stands for, without knowing the catalogue's
internal names. One list covers the six contour builders, the call-and-response and period-pair builders, and the
eight phrase forms.

**Why this priority**: It closes the AC-1 residual: the builders exist but are not listed by alias.

**Independent Test**: Every alias resolves to a builder that is registered in the catalogue; every contour builder,
every call-and-response builder and each of the eight phrase forms has at least one alias; an unknown word is refused
with its own reason.

**Acceptance Scenarios**:

1. **Given** the alias list, **When** each entry is resolved, **Then** it names a builder present in the built-in
   catalogue, in the family it is listed under (contour, call and response, phrase form).
2. **Given** the eight phrase forms, **When** the list is read, **Then** each has at least one alias, and so has each
   of the six contour builders and the three phrase-pair builders.
3. **Given** a word that is not in the list, **When** it is resolved, **Then** the answer is the failure
   `motif.unknown_builder` and no builder; a builder's own catalogue name also resolves to itself.

### Edge Cases

- A mask whose length differs from the number of notes is refused (`motif.bad_param`); a mask that drops every note
  is refused (`motif.invalid`), since a figure needs at least one note.
- A motif whose locked notes are symmetric in time (a retrograde maps each locked note onto itself) is reversed
  without the "locked" failure.
- Inversion may give negative degrees; that is allowed, as in MG-223 (degrees are scale-degree indexes).
- An invalid motif (no notes, overlapping notes) is refused by every operation with `motif.invalid`, as in MG-223.
- Alias words are matched without regard to letter case, spaces, hyphens or underscores ("Question-and-answer" equals
  "question_and_answer"); two different builders never share an alias.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The motif library MUST offer masking: given a motif and a keep/drop pattern with one entry per note, it
  returns the motif with the dropped notes removed (left as rests); the kept notes and the span are unchanged.
- **FR-002**: The motif library MUST offer inversion around a given scale degree (axis -64..64, otherwise
  `motif.bad_param`): each unlocked note's degree d becomes 2 x axis - d; timing and velocity are unchanged; locked
  notes keep their degree.
- **FR-003**: The motif library MUST offer retrograde: the notes are played in reverse time order inside the same
  span (a note at onset o with duration d moves to span - o - d); degrees, durations and velocities travel with their
  notes.
- **FR-004**: Masking that drops a locked note, and retrograde that moves a locked note, MUST be refused with
  `motif.locked` and give no motif (MG-223's lock guard).
- **FR-005**: The three operations MUST refuse an invalid motif with `motif.invalid`, a mask of the wrong length with
  `motif.bad_param`, and a mask that drops every note with `motif.invalid`.
- **FR-006**: A melodic builder alias list MUST name, by plain words, each of the six contour builders, the three
  phrase-pair builders (call and response, antecedent and consequent, question and answer) and the eight phrase forms,
  each entry with its family; every entry's builder MUST be registered in the built-in catalogue. The list names only
  these 17 builders.
- **FR-007**: Resolving a word MUST give the builder's catalogue name and its family, MUST ignore letter case, spaces, hyphens and underscores, MUST accept a builder's own
  catalogue name, and MUST refuse an unknown word with `motif.unknown_builder`; no alias names two builders.
- **FR-008**: Nothing in the strategy catalogue, its fixtures or any golden file changes: the new operations and the
  list are library functions only (stored songs replay unchanged).
- **FR-009**: Tests `backlog.r8_111.ac01` (the alias list, AC-1) and `backlog.r8_111.ac02` (masking, inversion,
  retrograde, AC-2) MUST pass, and each MUST fail under a planted fault (an alias pointing at a builder that is not
  registered; retrograde that ignores the lock guard).

### Key Entities

- **Figure**: MG-223's motif model (notes with degree, onset, duration, velocity, lock flag; a span). Unchanged.
- **Mask**: one keep/drop flag per note of a figure, in note order.
- **Builder alias**: a plain word, the catalogue name of the builder it stands for and its family (contour, call and
  response, phrase form).

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: For the reference motif, each of the three operations matches its hand-computed result exactly, with and
  without the locked third note (4 scenario checks of US1).
- **SC-002**: Over 50 random motifs, all three identities hold in 100% of cases.
- **SC-003**: 17 of 17 builders (6 contour, 3 phrase pairs, 8 phrase forms) have at least one alias, and 100% of
  aliases resolve to a registered builder.
- **SC-004**: Both planted faults make their test fail; the strategy catalogue fixture check is unchanged.

## Assumptions

- The "eight forms" of AC-1 are the eight phrase forms of the catalogue (MG-224), and "call/response" covers the
  three phrase-pair builders; the per-genre call-and-response builders of other engines (bass, percussion) are
  outside this list.
- The operations are library functions; adding them as catalogue strategies would change the catalogue and its
  fixture hashes and is not asked for.
- No metric registry rows (owner decision 325) and no provider call.
