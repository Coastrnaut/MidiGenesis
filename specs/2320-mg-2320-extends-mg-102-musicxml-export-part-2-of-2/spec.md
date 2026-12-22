# Feature Specification: MusicXML export, part 2 of 2 (extends MG-102)

**Feature Branch**: `feat/r7-g032-export` (spec folder `specs/2320-mg-2320-extends-mg-102-musicxml-export-part-2-of-2`)

**Created**: 2026-12-21

**Status**: Draft

**Input**: Ledger row MG-2320 (rule-8 addition to the passed MG-102; source R8-047; group R7-G032, started under owner
decisions 311 and 323). AC-1 MusicXML identification fields carry an AI-involvement mark; AC-2 MusicXML identification
fields carry the mark; AC-3 MusicXML export writes dynamics markings instead of dropping velocities; AC-4 record stored
harmony in score.musicxml. Tests backlog.r8_047.ac01..ac04; each fails when the behaviour it holds is reverted.

## Current state (found in the code before this feature)

- MG-1225 writes an opt-in AI provenance mark into the score's identification block (a named miscellaneous field), never
  on a song with no model-written version; the score reader reads it back into the song's metadata.
- MG-1266 writes dynamics marks from note velocities (eight levels, one at a part's first onset and at each change, with a
  playback loudness); the export report lists velocities as changed, not dropped.
- MG-2246 writes the song's stored chords as chord symbols when asked (`--chord-symbols`); the reader reads them back.

So all four acceptance items are met by existing behaviour. This feature holds each with a named test and planted fault;
it changes no product behaviour unless a test finds a gap.

## Clarifications

### Session 2026-12-21

- Q: If a proof test finds that an acceptance item is not met, does this feature fix it or record it? → A: Fix it here in the
  smallest change, name the change in the report, and drop FR-006's "no change" for that part only.
- Q: How is the read-back mark compared with the written one? → A: Byte for byte, the mark text against the song's
  `ai_provenance` metadata after reading the score.
- Q: Which planted fault shows each test is real? → A: Reverting the behaviour it holds: the mark not written (ac01,
  ac02), the dynamics marks not written (ac03), the chord symbols not written (ac04).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - The score says AI was involved (Priority: P1)

A musician who exports an AI-assisted song with the provenance mark sees in the score's identification that AI was
involved, with the models and roles; without the option, or for a song no model wrote, the score holds no such mark.

**Independent Test**: export a song with and without the mark; the identification block holds the mark text exactly once
in the first case and not at all in the second.

**Acceptance Scenarios**:

1. **Given** a mark, **When** the score is written, **Then** its identification block holds one field with the mark text.
2. **Given** no mark, **When** the score is written, **Then** no such field exists.

---

### User Story 2 - The mark travels with the exported package (Priority: P1)

The package's score file carries the mark in the identification block, and reading that score back gives the song the
same mark text.

**Independent Test**: export a bundle with the mark; read its score file back; the song's provenance text equals the mark.

**Acceptance Scenarios**:

1. **Given** a bundle exported with a mark, **When** its score file is read, **Then** the identification holds the mark and
   the read-back song carries the same text.

---

### User Story 3 - Loudness is notated, not dropped (Priority: P2)

Velocities become dynamics marks (ppp to fff) at the first onset and at each level change; the export report names the
velocities as changed, never dropped.

**Acceptance Scenarios**:

1. **Given** notes at velocities 30, 30, 100, **When** the score is written, **Then** it holds `pp` then `f` (two marks), each
   with a playback loudness, and the report's velocities item is "changed".

---

### User Story 4 - Stored harmony in the score (Priority: P2)

With chord symbols asked for, every stored chord inside the song is written as a chord symbol at its place, and reading the
score back gives the same symbols at the same places.

**Acceptance Scenarios**:

1. **Given** chords C, Am7, F, G7 one bar each, **When** the score is written with chord symbols, **Then** four symbols are
   written and read back with the same roots and start ticks.
2. **Given** the same song without the option, **When** the score is written, **Then** no chord symbol is written.

### Edge Cases

- A mark on a song with only drum parts still sits in the identification block.
- A chord after the last measure is reported as dropped (existing MG-2246 behaviour), not written.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The score MUST hold the AI provenance mark in its identification block when a mark is given, once, and MUST
  hold none otherwise.
- **FR-002**: The package's score file MUST carry the mark the same way, and the score reader MUST return the same text.
- **FR-003**: Note velocities MUST be written as dynamics marks with a playback loudness; the report MUST NOT list
  velocities as dropped.
- **FR-004**: With chord symbols asked for, stored chords MUST be written as chord symbols at their places and read back
  with the same root and start; without the option none MUST be written.
- **FR-005**: Tests `backlog.r8_047.ac01` .. `backlog.r8_047.ac04` MUST hold FR-001..FR-004, each failing when the behaviour
  is reverted (planted fault).
- **FR-006**: No product file, golden or output byte changes in this feature, unless a test finds an unmet item (then the
  smallest fix, named in the report).

### Key Entities

- **AI provenance mark**: models, roles, app version, revision token (MG-1225).
- **Dynamics mark**: level and playback loudness at an onset.
- **Chord symbol**: root, kind and place of a stored chord.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: The mark appears exactly once in a marked score and 0 times in an unmarked one.
- **SC-002**: The read-back mark text is identical (0 characters differ).
- **SC-003**: 0 velocities items with disposition dropped in the planted export.
- **SC-004**: 4 of 4 planted chords come back with the same root and start.

## Assumptions

- "Identification fields" means the score's identification block (MusicXML `<identification>`), where the mark already is.
- AC-1 and AC-2 of the ledger are read as the score function (AC-1) and the package's score file with its read-back (AC-2),
  so the duplicate wording gets two distinct tests.
