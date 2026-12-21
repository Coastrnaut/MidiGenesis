# Feature Specification: Originality screen over all voices, with both matched spans (MG-3806)

**Feature Branch**: `feat/g-originality-2`

**Created**: 2026-12-21

**Status**: Draft

**Input**: MG-3806, the rest of MG-2633 (AC-2, AC-4, AC-7 and AC-9 there), on top of MG-669. "The top mode result stays
unchanged."

## Clarifications

### Session 2026-12-21

Autonomous run: each question was answered with the recommended default, recorded as a reversible agent decision.

- Q: What is the minimum span, and how many notes may differ? → A: At least 8 equal notes, 8 quarter-note beats in the
  reference and 3 different pitches. At most 2 changed notes in a row and at most a quarter of the notes may differ; a
  passage begins and ends with an equal note and holds one run of 4 equal notes. Added or removed notes end a passage.
- Q: What decides the outcome of the combined mode? → A: Only a span of a reference that reaches the minimum. A
  whole-line share or a short exact run that is a hit in the mode `top` is no hit here without such a span, and its row
  says that it is below the minimum.
- Q: Which voices does the combined mode read? → A: The voice lines of all pitched tracks merged into one, the merged top
  line of every pair of the first 16 pitched tracks, and the top line of each track; for the reference, the voice lines
  of all its tracks merged and the top line of each track.
- Q: Where is reuse within the song searched? → A: In the top line of every pitched track against itself and the others,
  at two places that do not overlap in time, with the same minimum.
- Q: Which reports carry the baseline? → A: The exported `originality_screen.json` and the combined report. The answers of
  the studio command and the tool for the other modes stay as they are.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A copy spread over two tracks is found (Priority: P1)

A person screens a song in which a reference melody was split between two instruments, note by note. Neither track alone
looks like the reference. In the combined mode the screen reads all tracks together and reports the copy.

**Why this priority**: the present modes read each track alone and miss this copy.

**Independent Test**: a synthetic melody split between two tracks is clear in the mode `top`, has no place in the mode
`all_voice` (whose contour share alone also hits an unrelated song) and is a hit
in the mode `combined`; an unrelated reference is clear in all three.

**Acceptance Scenarios**:

1. **Given** a synthetic reference split note by note over two tracks, with a bass on other beats, **When** it is
   screened in the combined mode, **Then** the outcome is a hit that names both tracks.
2. **Given** an unrelated synthetic reference, **When** the same song is screened, **Then** it is clear.
3. **Given** the modes `top` and `all_voice`, **When** any song is screened, **Then** the report is the same as before.

### User Story 2 - A hit shows both places, and a short likeness is no hit (Priority: P1)

A person reads a hit and wants to look at the two passages. The report gives the bars in the song and the bars in the
reference, also when a few notes of the copy were changed. A likeness shorter than the stated minimum is listed as short,
not as a hit.

**Why this priority**: a hit without both places cannot be checked by ear or eye.

**Independent Test**: a synthetic passage copied with changed notes to other bars is located at the right bars in both
songs; an excerpt just below the minimum is no hit.

**Acceptance Scenarios**:

1. **Given** a copy in which some notes were changed, **When** it is screened, **Then** the hit gives the first and last
   bar of the passage in the song and in the reference, and how many notes differ.
2. **Given** an excerpt with fewer notes, or lasting fewer beats, than the stated minimum, **When** it is screened,
   **Then** it is not a hit, also when it is the whole reference.

### User Story 3 - Reuse within the song is told apart (Priority: P2)

A song repeats its own chorus. That is normal and no sign of copying, so the report lists it in a place of its own, with
both places, and it never makes the outcome a hit.

**Why this priority**: mixing a song's own repeats with reference hits would hide the real ones.

**Independent Test**: a song that repeats its own eight bars is clear against an unrelated reference and lists the
repeat with both bar ranges.

**Acceptance Scenarios**:

1. **Given** a song that repeats its own passage, **When** it is screened against an unrelated reference, **Then** the
   outcome is clear and the repeat is listed apart with the bars of both occurrences.

### User Story 4 - A plain similarity figure for comparison (Priority: P2)

A person who opens the exported `originality_screen.json` sees, beside the result of the screen, how alike the song and
each reference are by a simple, well-known measure of all sounding notes. It gives the screen something to be compared
with; it never decides the outcome.

**Why this priority**: without a baseline nobody can tell whether the screen adds anything.

**Independent Test**: the exported file of a song and a transposed copy shows a baseline near its highest value, and a
lower one for an unrelated reference; every field that was there before is the same.

**Acceptance Scenarios**:

1. **Given** an exported bundle with references, **When** the file is opened, **Then** it has a baseline value for every
   reference, with the name and version of the measure.
2. **Given** no references, **When** the bundle is exported, **Then** the baseline says that it was not computed and why.

### Edge Cases

- A held or repeated note, or two notes in turn, for many bars: no hit, because the passage has too few different notes.
- Notes added to or removed from a copy: the passage is found in parts, each measured by itself; stated as a limit.
- Drum and percussion tracks: not screened, as before.
- More places than the report lists: the rest are counted.
- A song without pitched notes, or an empty reference: no hit; the baseline says so.
- The same inputs twice: the same report.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The screen MUST offer a third mode, `combined`, that reads all pitched tracks of the song together, and
  MUST report a copy of a reference line whose notes are spread over two tracks.
- **FR-002**: The reports of the modes `top` and `all_voice` MUST NOT change; the only addition for `top` is the
  baseline in the exported file (FR-008).
- **FR-003**: The combined report MUST state the minimum span (8 equal notes, 8 beats, 3 different pitches) and the
  tolerance (at most 2 changed notes in a row, at most a quarter changed). A match below the minimum MUST NOT be a hit,
  and it MUST be counted as short.
- **FR-004**: Every hit in the combined mode MUST give the reference and, for both the song and the reference, the
  tracks, the first and last bar and the ticks, with the numbers of equal and of changed notes.
- **FR-005**: The locator MUST give the right bars in both songs when notes of the copy were changed within the stated
  tolerance, and at any transposition.
- **FR-006**: Reuse within the song MUST be listed in its own block with the bars of both occurrences, and MUST NOT
  change the outcome.
- **FR-007**: The outcome of the combined mode MUST be a hit only when a span of a reference reaches the minimum, and the
  report MUST state this rule. It MUST list at most 64 spans and 64 reuses and count the rest.
- **FR-008**: `originality_screen.json` MUST report a baseline: a similarity of all sounding notes of the song and of
  each reference over time, with the name, version and rule of the measure. The combined report carries it too. It MUST
  NOT change the outcome.
- **FR-009**: The screen MUST stay read-only, offline and deterministic. It states that it is no judgement of merit or
  of rights.
- **FR-010**: Tests MUST use synthetic material made for them only.

### Key Entities

- **Span**: one matched passage: reference, place in the song, place in the reference, equal and changed notes.
- **Reuse**: a passage of the song that comes back later in it.
- **Baseline**: a similarity value between 0 and 1 for the song and one reference.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: The planted split copy is a hit in the combined mode and in neither other mode; the unrelated reference has
  0 hits in all three.
- **SC-002**: The planted changed copies are located at the exact first and last bar in both songs.
- **SC-003**: Excerpts one note or one beat below the minimum give 0 hits.
- **SC-004**: The planted repeat is listed with both bar ranges and the outcome stays clear.
- **SC-005**: The exported file has a baseline for 100% of the references, and all its earlier fields are unchanged.

## Assumptions

- The minimum builds on the shared-run rule of MG-1243 (beats), with more notes because changed notes are allowed.
- Rhythm is not compared by the locator, as in MG-2633; the span states so.
- Error rates and the approval of references are MG-3807; the studio window is MG-3808.
