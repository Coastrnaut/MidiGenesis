# Feature Specification: MG-3320 Chord map and non-chord tones judged from the rendered notes

**Feature Branch**: `feat/g-engines-7` (spec directory `3320-mg-3320-full-review-group-draft-03a`)

**Created**: 2026-12-21

**Status**: Draft

**Input**: MG-3320, full-review group DRAFT-03a. Its 14 asks share one text: "whole map from notes (AC-1..AC-3); MG-637
warns at compile time from the plan, not from rendered notes". Traces: CX002-0001, CX002-0033, CX007-0242,
codex-wave-010:196, CX012-0062, CX015-0438, CX015-0451, CX015-0456, CX016-0104, CX016-0108, CX016-0112, CX016-0142,
CX016-0253, CX016-0263. Backlog-review consensus title: "Chord map and non-chord tones judged from rendered notes".

## Background

MG-637 (passed) warns about plan directives at compile time, from the plan. MG-1602 (passed) guesses chords for an imported
song that has none, and MG-3833 (passed) gives the chord that the pitched notes make in a time span. Nothing yet reads the
whole song from its notes alone: a declared chord map can say C while the notes play A minor, and no report says so or
says which notes fall outside the harmony that actually sounds. The siblings MG-3321, MG-3375 and MG-3380 stay separate
features (owner decision 297) and are out of scope here.

## Clarifications

### Session 2026-12-21

- Q: When do a heard chord and a declared chord agree? → A: when they have the same root and the same set of pitch classes (a C triad and a C7 differ).
- Q: Which declared chord belongs to a bar? → A: the declared chord sounding at the bar's first tick; none when no declared chord covers it.
- Q: Where is a song read from? → A: the project branch head, as the other theory commands read it (--project, --branch); no new file input.
- Q: Are notes in a bar with no heard chord listed as non-chord tones? → A: no; with no heard chord there are no chord tones to compare with, so that bar lists none.
- Q: Which ids name the over-long refusal? → A: theory.harmony_notes.too_long in the core, studio.refused.harmony_notes_too_long from the command.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - See the harmony the notes really make (Priority: P1)

A musician asks for the chord map of a song and gets one chord per bar judged from the sounding notes only, with the
declared chord of that bar beside it and a mark where the two differ.

**Independent Test**: a planted song whose notes play A minor in every bar while its declared chords say C major; the map
names A minor in every bar, marks each bar as differing, and is the same when the declared chords are changed or removed.

**Acceptance Scenarios**:

1. **Given** a song whose notes play A, C and E in bar 1, **When** the map is made, **Then** bar 1's heard chord is A minor
   whatever chord is declared there.
2. **Given** the same notes with the declared chord changed from C to G or removed, **When** the map is made again,
   **Then** every heard chord and every non-chord tone is identical (only the declared column changes).
3. **Given** a bar whose declared chord has the same root and pitch classes as the heard one, **When** the map is made,
   **Then** that bar is marked as agreeing.
4. **Given** a bar where only drums or no notes sound, **When** the map is made, **Then** that bar has no heard chord and
   says so, and is neither agreeing nor differing.

### User Story 2 - Find each note outside the sounding harmony (Priority: P1)

A musician sees every pitched note whose pitch class is not a tone of the heard chord of its bar, with its track, bar and beat.

**Independent Test**: the planted song with one B added on beat 3 of bar 2 in the lead track lists exactly that one
non-chord tone at track "lead", bar 2, beat 3.

**Acceptance Scenarios**:

1. **Given** the planted B, **When** the map is made, **Then** exactly one non-chord tone is listed, at that track, bar and beat, with its pitch.
2. **Given** a bar with no heard chord, **When** the map is made, **Then** no note of that bar is listed as a non-chord tone.
3. **Given** a drum or percussion track, **When** the map is made, **Then** none of its notes is judged or listed.

### User Story 3 - Read it from the studio command line (Priority: P2)

A musician or an agent runs `studio theory harmony-notes` on a song and reads the map as JSON (schema
mg.studio.harmony_notes/1) or as text.

**Acceptance Scenarios**:

1. **Given** a project song, **When** the command runs with --json, **Then** the result holds the schema, one row per bar
   (bar, heard chord or none, declared chord or none, agreement) and the non-chord-tone list, and counts of each.
2. **Given** the same song twice, **When** the command runs twice, **Then** the outputs are byte-identical.

### Edge Cases

- A note that spans several bars is judged in the bar where it starts and located at its start.
- The beat is counted from 1 in the bar's metre; a note between beats gives the beat it starts in, plus its offset in ticks.
- A song longer than the estimate's bar limit (1024 bars) is refused with a stated reason (theory.harmony_notes.too_long;
  the command reports studio.refused.harmony_notes_too_long); nothing is guessed.
- A bar with no heard chord lists no non-chord tones.
- A song with no notes gives an empty map with zero counts, not an error.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The heard chord of each bar MUST be judged only from the pitched notes sounding in that bar (drums and
  percussion excluded), by the same guess MG-3833 uses; the declared chord map, the plan and the section names MUST NOT be read for it.
- **FR-002**: Each bar row MUST give: the bar number (from 1), the heard chord (symbol, root, pitch classes) or none, the declared
  chord sounding at the bar's first tick or none, and agreement: "agree" (same root and the same set of pitch classes), "differ", or "unknown" (no heard chord or no declared chord).
- **FR-003**: A non-chord tone is a pitched note whose pitch class is not among the heard chord's tones in the bar where it
  starts; a bar with no heard chord lists none. Each MUST be listed with track name, track index, bar, beat (from 1), offset in ticks from that beat, and pitch.
- **FR-004**: Changing or removing the declared chords MUST NOT change any heard chord or non-chord tone.
- **FR-005**: The studio command `theory harmony-notes` MUST print the map with schema mg.studio.harmony_notes/1, read only,
  and be deterministic (byte-identical output for the same song).
- **FR-006**: The feature MUST NOT change any existing command output, generated song, golden file, pinned hash or CHART
  metric; MG-637's compile-time plan warnings stay as they are.

### Key Entities

- **Bar harmony row**: bar, heard chord (or none), declared chord (or none), agreement.
- **Non-chord tone**: track, track index, bar, beat, offset, pitch.
- **Harmony map**: rows, non-chord tones, counts (bars, heard, agree, differ, unknown, non-chord tones).

## Success Criteria *(mandatory)*

- **SC-001**: On the planted A-minor song declared as C, 100% of its bars are marked differing and the heard chord is A minor in every bar.
- **SC-002**: Changing the declared chords leaves the heard chords and non-chord tones identical in 100% of the checked songs.
- **SC-003**: The one planted non-chord tone is found at the right track, bar and beat, and no other is listed.
- **SC-004**: Each of these assertions fails when its behaviour is planted out (declared chords read for the heard chord; drums judged; the planted note not reported).
- **SC-005**: No existing golden, pinned hash or command output changes.

## Assumptions

- One segment per bar is the map's grain (the review asks for a whole map; a finer grain is a later feature).
- Chord tones are the pitch classes the heard chord carries.
- Dependencies: MG-637, MG-1602 and MG-3833 passed.
