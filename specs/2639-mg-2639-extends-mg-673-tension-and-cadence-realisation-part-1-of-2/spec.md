# Feature Specification: Cadence evidence in the compile result (MG-2639, extends MG-673, part 1 of 2)

**Feature Branch**: `feat/g-mgl-extends`

**Created**: 2026-12-20

**Status**: Draft

**Input**: User description: "MG-2639 (extends passed MG-673 TENSION and CADENCE realisation, part 1 of 2; source R8-366). AC-1: Output identifies local key, phrase and cadence evidence, not just target met. AC-2: Test named constructs on realised events." Lead brief scope: AC-1 and AC-2 (the CADENCE construct); ACs 3-8 stay open for part 2.

## Clarifications

### Session 2026-12-20

- Q: How is the deciding note's position given? → A: As the absolute tick and the 1-based score bar of the compiled song; the test matches on track, tick and pitch.
- Q: Is the note length the one at the check or the compiled one? → A: The length at the check (the one the MG-673 rule judged); the compiled song may shorten a note at a section end, so the test does not compare lengths.
- Q: How is the local key written? → A: Sharp tonic name and the scale name as stored ("G major", "D minor"), from the key in force at the cadence bar of the compiled song.
- Q: Does the command-line compile print the evidence? → A: No, not in part 1; it is part of the compile result and its JSON form, so no existing command output changes.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - See why a cadence counts as realised (Priority: P1)

A writer (a person, Claude or Qwen) declares CADENCE goals in a plan's HARMONY. After MG-673 the compiler only warns when a cadence is declared but not realised; a met cadence is silent and a missed one names only the track. The writer cannot see in which key and phrase the cadence falls, which chords make it, or which note met or missed it. After this feature the compile result carries one cadence evidence entry per realised cadence point: its type, harmony, the section and phrase it closes, its score bar, the local key there, the approach and arrival chords (as written and spelled), and for every pitched ENGINE track that plays it the outcome (met, missed or no note) with the realised note that decided it (its pitch and its bar and beat).

**Why this priority**: It is AC-1, the evidence a writer and a reviewer need beyond "target met".

**Independent Test**: The planted MG-673 plans (AUTHENTIC, HALF, PLAGAL, DECEPTIVE in C, G, F major and D minor, three lead engines, seeds 1-5) are compiled; every cadence point has an evidence entry with the planted key, section, phrase end bar, chords, and per-track outcomes; each named note is found among the compiled song's notes of that track at that position and pitch (test `core.mg2639_cadence_evidence`).

**Acceptance Scenarios**:

1. **Given** a plan in G major with an AUTHENTIC cadence at the end of a 4-bar harmony in one 8-bar section, **When** it compiles, **Then** the evidence lists two cadence points (score bars 4 and 8), each with key "G major", section name, phrase 1 and 2, approach chord D (V) and arrival chord G (I).
2. **Given** the same compile, **When** the evidence of a track reads "met" with a note, **Then** a note with that pitch starts at that position in that track of the compiled song, and its pitch class is a cadence target.
3. **Given** a track whose outcome is "missed", **Then** the named note exists in the compiled song and its pitch class is not a target (or, for a line, it does not last to the chord end).
4. **Given** a plan with no CADENCE, **Then** the evidence is empty; **Given** a cadence that no pitched ENGINE track plays, **Then** its entry has no track outcomes and is marked not realised, and the existing MG-673 warning is still emitted.
5. **Given** any plan, **When** it compiles with and without this feature, **Then** the MIDI file and all diagnostics are byte-identical.

### User Story 2 - Constructs are checked on realised events (Priority: P1)

A reviewer wants the CADENCE construct checked on the notes the song really contains, not on internal flags. The test re-derives, from the compiled notes alone, whether each evidence note meets its target, and compares with the reported outcome.

**Why this priority**: It is AC-2 for the CADENCE construct.

**Independent Test**: In `core.mg2639_cadence_evidence`, for every evidence entry the outcome recomputed from the compiled notes equals the reported outcome.

**Acceptance Scenarios**:

1. **Given** every planted plan and seed, **When** outcomes are recomputed from the compiled notes, **Then** they equal the reported outcomes in 100% of entries.

### Edge Cases

- A cadence point with no previous chord span in its section: the approach chord is absent (null); the arrival chord is always present.
- A local key change inside the song: the evidence names the key in force at the cadence bar.
- A cadence that falls in a muted cell or a section played only by Drums/Percussion: no track outcomes, not realised.
- Notes shortened later at a section end: the evidence names the note as realised in the compiled song (positions are those of the compiled song).
- A locked base track: it is copied, not generated, so it has no outcome.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The compile result MUST carry one cadence evidence entry per realised cadence point, in time order, with: type, harmony name, section name, phrase number within the section (1-based count of this harmony's passes in the section up to this cadence), score bar of the cadence chord (1-based), local key at that bar, approach chord (as written and spelled, or absent) and arrival chord (as written and spelled), and whether the cadence is realised.
- **FR-002**: For every pitched ENGINE track that plays the cadence point, the entry MUST give the track name, its outcome (met, missed, no note) and, unless no note, the deciding note: pitch, start (absolute tick and 1-based score bar) and length at the check, using the same rule as the MG-673 check (line roles: last note starting in the cadence chord; bass: first note; other pitched roles: highest note of the first onset).
- **FR-003**: The deciding note MUST be a note of the compiled song (same track, start and pitch).
- **FR-004**: A cadence is realised when at least one track has a note and no track misses (the MG-673 rule); the existing warnings are unchanged.
- **FR-005**: The evidence MUST be available as a readable JSON object so tools and the studio can show it.
- **FR-006**: The compiled MIDI, every diagnostic and every existing output MUST stay byte-identical; Qt-free, deterministic, offline.

### Key Entities

- **Cadence evidence**: one declared cadence point as realised: where (section, phrase, bar, key), what (type, approach and arrival chords) and who (per-track outcome and deciding note).

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: On the 240 planted compiles (4 types x 4 keys x 3 leads x 5 seeds) every cadence point has an evidence entry naming the planted key and section (`core.mg2639_cadence_evidence`).
- **SC-002**: 100% of reported deciding notes are found in the compiled song, and 100% of outcomes recomputed from the compiled notes equal the reported ones.
- **SC-003**: The existing MG-673 tests (`core.r6_cadence_realised`, `core.r6_tension_realised`) pass unchanged, so the MIDI and warnings are unchanged.

## Assumptions

- "Output" is the compile result (the structured result of compiling a plan) and its JSON form; command-line text output is unchanged in part 1, so no existing golden output moves.
- AC-2 is met for the CADENCE construct in part 1; the remaining constructs and the "no-effect" enumeration go to part 2 with ACs 3-8.
- Chords are named as the plan writes them (roman numeral or symbol) and as spelled by the harmony realiser.
