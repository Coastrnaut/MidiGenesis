# Feature Specification: MG-2029 Form inference

**Feature Branch**: `feat/w1-misc-eval` (folder `2029-mg-2029-evaluation-form-and-tension-system-measure-part-2`)

**Created**: 2026-12-19

**Status**: Draft

**Input**: ledger AC-2 of MG-2029 (CAP-0450 part 2: form inference, infer section structure); lead brief 2026-12-19 (if it changes values the CHART reads, put it under a new versioned id and keep existing values byte-identical).

## Clarifications

### Session 2026-12-19

- Q: Are section boundaries inferred too, or only the letters? → A: Only the letters; the song's section boundaries are used as the units (their labels and types are ignored), and a song without sections is read in 4-bar blocks. Boundary detection is a later part of CAP-0450.
- Q: Does this need a CLI or MCP command now? → A: No; it is a library reading with its test (the ledger acceptance names only the test); a command can expose it later under its own id.
- Q: Does a repeat with only part of the parts transposed count? → A: No; one transposition applies to the whole unit (all pitched parts), as in a key-change chorus.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Infer the form from the notes (Priority: P1)

As the system measuring a song, I want to infer its form (a letter per section, such as A A B A) from what the sections play, so the form is known even when section labels are missing, wrong or renamed.

**Why this priority**: the form reading is the whole feature; the other stories are its robustness rules.

**Independent Test**: build 50 planted songs whose sections follow a known form and compare the inferred letters with the planted ones up to renaming.

**Acceptance Scenarios**:

1. **Given** 50 planted songs (forms such as AABA, ABAB, ABAC, AABB, ABCA, ABACABA, verse-chorus with a bridge), **When** the form is inferred, **Then** at least 45 match the planted form up to renaming of the letters.
2. **Given** any song, **Then** the letters are given in order of first appearance (the first section is A, the next new material is B, and so on), each section names the earlier section it repeats, and the reading is the same on every run.

### User Story 2 - A transposed chorus is still a repeat (Priority: P1)

**Acceptance Scenarios**:

1. **Given** a song whose last chorus is the first chorus moved up by a whole tone (every pitched part), **When** the form is inferred, **Then** both choruses get the same letter and the later one records the transposition (+2 semitones).

### User Story 3 - Labels do not change the form (Priority: P1)

**Acceptance Scenarios**:

1. **Given** a song and the same song with every section label renamed (for example "chorus" to "x1", or all labels the same), **When** the form is inferred, **Then** both readings are identical.

### User Story 4 - A held pedal is not a repeat (Priority: P2)

**Acceptance Scenarios**:

1. **Given** two sections that share only a held pedal note under different material, **Then** they get different letters.
2. **Given** two sections that hold only the same pedal note and nothing else, **Then** they are not called a repeat of each other (each is new material), because one held note is too little evidence.

### Edge Cases

- A song without sections is read in blocks of 4 bars (fewer at the song end).
- A section that is empty (no pitched note starting in it) is new material and never a repeat.
- Sections of different lengths are never repeats of each other.
- Drum and percussion parts are not compared (they often repeat through the whole song and would make every section look alike).
- A note that starts before a section and is still sounding in it belongs to the section where it starts.
- Small changes in a repeat (up to about one note in five differing) still count as a repeat.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The system infers one letter per unit (section, or 4-bar block without sections) from the pitched notes that start in the unit, ignoring section labels and types.
- **FR-002**: Two units are a repeat when they have the same length and, under the best transposition between -12 and +12 semitones, their note onsets (position in the unit and pitch) agree to a similarity of at least 0.8 (twice the matched onsets over the sum of both onset counts).
- **FR-003**: A unit with fewer than 4 pitched onsets is never a repeat and never repeated (too little evidence; covers the held pedal).
- **FR-004**: A unit takes the letter of the earliest earlier unit it repeats with the highest similarity; otherwise a new letter, in order of first appearance.
- **FR-005**: The reading lists for each unit its start bar, bar count, letter, the earlier unit it repeats (or none), the transposition and the similarity; it is deterministic and read-only.
- **FR-006**: The feature adds no metric and does not change any existing metric, metric catalog entry or value the CHART reads; existing outputs stay byte-identical.

### Key Entities

- **Unit**: a section, or a 4-bar block when the song has no sections.
- **Form**: the letter sequence of the units, letters given in order of first appearance.
- **Match up to renaming**: two forms match when relabelling both in order of first appearance gives the same sequence (so ABAB and XYXY match; ABAB and ABBA do not).

## Success Criteria *(mandatory)*

- **SC-001**: At least 45 of 50 planted songs give the planted form up to renaming (test `evaluation.form_inference`).
- **SC-002**: The transposed-chorus, renamed-label and held-pedal cases of User Stories 2-4 hold (same test).
- **SC-003**: No existing metric value changes (no metric code is touched).

## Assumptions

- Onset positions are compared on a grid of a 32nd of a beat (an eighth of a beat), so tiny timing jitter still matches.
- The reading is a library function in the analysis module with a test; a CLI or studio view can show it later under its own id.
- The 50 planted songs are built in the test from a fixed seed (no external corpus): each picks one of the planted forms, writes new random material (lead, chords and bass) for each new letter, and for each repeat copies it with, at random, a transposition of 0 to +5 semitones and up to one changed note in ten; every song has the same drum pattern in every section and about a third of them hold a pedal note under every section.
