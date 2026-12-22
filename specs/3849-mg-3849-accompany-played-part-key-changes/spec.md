# Feature Specification: Accompaniment of a played part follows key changes (MG-3849)

**Feature Branch**: `feat/g-findings-2`

**Created**: 2026-12-21

**Status**: Draft

**Input**: User description: "MG-3849. Accompaniment of a played part follows key changes. accompanyPlayedPart (MG-1535) uses one key for the whole part, so the accompaniment is wrong after a key change. Read the key per bar stretch from the song's key map (the same key stretches harmonizeSong uses). AC-1: a played part over a song with a key change gets accompaniment in the right key on both sides of the change; a single-key song is byte-identical to before; a planted single-key reading is caught. Report the key stretches used."

## Clarifications

### Session 2026-12-21

- Q: Should each key stretch begin and end with that key's opening and closing chords, as the harmonize command does, or should the stretches be cut out of one run? → A: Each stretch is harmonized on its own, with the opening and closing chords of its key, exactly as the harmonize command does (autonomous default: one shared rule for both features).
- Q: What does the result song keep of the played song's key map? → A: Unchanged from before: the first key, every key change and the key-declared flag are copied as they are.
- Q: Can a key change fall inside a bar? → A: No: key changes are per bar in the song model, so a stretch always starts at a bar line; a mid-bar change is out of scope.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Accompaniment in the right key after a key change (Priority: P1)

A musician plays a part over a song that changes key part way through (for example C major for bars 1-4, then Eb major
from bar 5) and asks the studio for an accompaniment. The chords and the bass follow the key that sounds in each bar:
before the change they belong to the first key, after it to the new key, and no chord crosses the change.

**Why this priority**: this is the defect the finding names; without it the accompaniment is wrong after every key change.

**Independent Test**: build a played part that arpeggiates C major chords for four bars and Eb major chords for four bars
over a song with a key change at bar 5; accompany it; check that every chord in bars 1-4 is diatonic to C major, every
chord in bars 5-8 is diatonic to Eb major, the bass notes take the chord roots, and no chord spans the change.

**Acceptance Scenarios**:

1. **Given** a song in C major with a key change to Eb major at bar 5 and a played part over bars 1-8, **When** the
   accompaniment is made, **Then** the chords of bars 1-4 use only C major scale tones and those of bars 5-8 use only
   Eb major scale tones, and the chord at the change starts exactly at bar 5.
2. **Given** the same song, **When** the accompaniment is made with a report, **Then** the report lists the key stretches
   used: C major for bars 1-4 and Eb major for bars 5-8.
3. **Given** a planted accompaniment made in one key for the whole part (the old single-key reading), **When** the same
   check runs on it, **Then** the check reports a failure.

---

### User Story 2 - Single-key songs are unchanged (Priority: P1)

A musician who accompanies a part over a song without key changes (or whose only key changes lie outside the played
bars) gets exactly the accompaniment the studio made before this change.

**Why this priority**: existing songs and goldens must stay byte-identical.

**Independent Test**: accompany the existing MG-1535 fixtures and compare the result field by field (chords, every track
and note, ids, time map) with the result of the previous single-key path computed in the same test.

**Acceptance Scenarios**:

1. **Given** a song with one key and a played part, **When** the accompaniment is made, **Then** the result equals the
   single-key result exactly (same chords, notes, ids and order), and the report lists one key stretch.
2. **Given** a song whose key change lies at or before the first played bar, **When** the accompaniment is made,
   **Then** the whole part uses the key sounding at the first played bar, as before.

### Edge Cases

- A key change after the last played bar: ignored; one stretch.
- A key change at or before the first played bar: the key that sounds at the first played bar holds from there.
- Two key changes at one bar: the one listed last holds (the existing key-stretch rule).
- A key change back to the key already sounding: neighbouring stretches with the same key are joined.
- The played part starts late (bar 3) and the change is at bar 5: two stretches, bars 3-4 and 5-8.
- Refusals stay as they are: unknown track, drums or percussion part, empty part, then the harmonizer's codes.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The accompaniment MUST choose its chords per key stretch: for each run of played bars in which one key
  holds (the song's first key and its key changes), the chords of that run are chosen in that key, using the same key
  stretches the harmonize command uses.
- **FR-002**: Each key stretch is harmonized on its own, with the opening and closing chords of its key; no accompaniment chord may cross a key change; the bass follows the chords as before (root at chord start).
- **FR-003**: When the played bars hold one key, the result MUST be byte-identical to the result before this change.
- **FR-004**: The accompaniment report MUST list the key stretches used, in bar order (first bar, last bar, key).
- **FR-005**: The report's span and strong-beat counts MUST be the sums over the stretches; with one stretch they are
  unchanged.
- **FR-006a**: The result keeps the played song's first key, key changes and key-declared flag, as before.
- **FR-006**: The existing refusals and their codes MUST stay unchanged.
- **FR-007**: The check MUST include a planted single-key accompaniment over a key-change song and report it as wrong.

### Key Entities

- **Key stretch**: a run of bars (first bar, last bar) in which one key holds.
- **Accompaniment report**: chord spans, strong-beat counts, first-bar tempo, first and last played bar, and now the key
  stretches used.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: In the two-key fixture, 100% of accompaniment chord tones in each stretch belong to that stretch's scale.
- **SC-002**: For every existing single-key accompaniment fixture, the result equals the earlier result exactly (0
  differing chords, notes or ids).
- **SC-003**: The planted single-key accompaniment is caught by the check (1 of 1).
- **SC-004**: The report lists exactly the expected stretches (2 for the two-key fixture, 1 for single-key fixtures).

## Assumptions

- The song's key map is its first key plus its key changes per bar; tonal analysis of the played notes is out of scope.
- No command line, studio or MCP surface calls the accompaniment today beyond the core function; no interface change.
- Stored songs and goldens are untouched: no golden file depends on a key-change accompaniment.
- The contract of MG-1535 (gated) is not edited; this feature's own spec folder records the new behaviour.
