# Feature Specification: MG-3378 Note, pedal-sustained and arrangement durations reported separately (near MG-1055)

**Feature Branch**: `feat/spec-ahead-3` (spec directory `3378-mg-3378-full-review-capability-mg-1055`)

**Created**: 2026-12-22

**Status**: Draft

**Input**: User description: "MG-3378 Wrong-target asks near MG-1055: asks the full review kept that no batch row carried.
AC-1: note, pedal-sustained and arrangement durations reported separately [pending_amend CX016-0309]."

**Context**: MG-1055 (pass) gives the inspector findings; its `note.hanging` finding reports a note that the import closed
at the end of its track. MG-3056 (pass) gives the playing report, which states, per pitched track, shares of the time
(sounding, pedal_held, shortened, rest). Neither states, in beats and seconds, how long the notes are written to sound, how
long the sustain pedal alone holds them, and how long the arrangement (song or scope) is. A reader can then mistake a
hanging note's imported length, or pedal sustain, for the song's length. This feature reports the three as separate
numbers, never summed into one "duration".

## Clarifications

### Session 2026-12-22

Autonomous spec-ahead run: documented reversible defaults under the owner's standing authorization (decisions 311 and 323), not owner approvals.

- Q: Does pedal down before a track's first note, or after a gap the report calls a rest, count as pedal-sustained time?
  → A: Pedal-sustained time is exactly the MG-3056 `pedal_held` time (pedal down while no note sounds, in gaps and rests,
  the gap before the first note included as MG-3056 counts it), expressed in beats and seconds.
- Q: Where do shortened gaps (between notes in a phrase, no pedal) go? → A: In neither: they stay the MG-3056 shortened
  share; note time + pedal-sustained time + shortened time + rest time equals the arrangement length per track.
- Q: Does the report's one-sentence text change? → A: Yes, it adds one clause per track ("notes sound N beats, the pedal
  holds M more; the arrangement is K beats"); the CLI JSON only gains fields.

### Session 2026-12-23

- Q: Does the pedal-sustained time include pedal down before the track's first note? → A: Yes: it is the MG-3056 pedal_held time, the gap before the first note included, as Clarifications Q1 and FR-001 say; User Story 1 now says so too (reader acac, 2026-12-23, requirements.md #6).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - The playing report gives three separate lengths (Priority: P1)

A musician or agent reads the playing report for a song or a scope. For each pitched track it shows the written note
time (when at least one note of the track sounds by its written length) and the pedal-sustained time (when no note sounds
by its written length but the sustain pedal is down, counted as the MG-3056 pedal_held time, the gap before the first note
included); for the report it shows the arrangement
length of the scope. Each is given in beats and in seconds.

**Why this priority**: the full review's ask; it is the measuring basis for the finding in US2.

**Independent Test**: A fixture of 8 bars of 4/4 with a 4-beat piano note followed by 2 beats of pedal, whose last section
ends at beat 32 after the last note, reports note 4 beats, pedal-sustained 2 beats and arrangement 32 beats for the piano, each in its own field.

**Acceptance Scenarios**:

1. **Given** a track with pedal down after its notes, **When** the report is made, **Then** note and pedal-sustained
   times are separate fields and the note time does not include pedal time.
2. **Given** a song whose last section ends after its last note, **When** the report is made, **Then** the arrangement
   length is the scope's length (to the section end), not the last note's end.
3. **Given** a scope (track and tick range), **When** the report is made, **Then** all three are measured inside the
   scope.

---

### User Story 2 - The hanging-note finding gives three separate lengths (Priority: P1)

When the import closed a dangling note at the end of its track, the `note.hanging` finding states the note's length as
imported, its length after the proposed repair, the pedal-sustained time after the proposed end, and the arrangement
length, as separate fields with one sentence that says the imported length is not the song's length.

**Why this priority**: the MG-1055 finding is where the confusion arises (the ask is placed near MG-1055).

**Independent Test**: The MG-1055 hanging-note fixture shows imported, repaired, pedal-sustained and arrangement beats as
separate values; the repair preview is unchanged.

**Acceptance Scenarios**:

1. **Given** a hanging note with a proposed repair, **When** findings are listed, **Then** the four values are separate
   and the imported length is not reported as the arrangement length.
2. **Given** a hanging note that matches no single note (the not-located case), **When** findings are listed, **Then**
   only the arrangement length is given and the note lengths are absent (not zero).

### Edge Cases

- No pedal on a track: pedal-sustained time is 0.
- A drum track: left out of the playing report as before (hit length means nothing).
- Tempo changes: seconds follow the song's tempo map; beats follow its meter.
- Empty scope: the report stays empty as before.
- Stored projects replay unchanged; the report and findings are read-only.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The playing report MUST give, per pitched track, `note_beats`/`note_seconds` (time at least one note sounds
  by its written length inside the scope) and `pedal_sustained_beats`/`pedal_sustained_seconds` (the MG-3056 `pedal_held` time: no note sounds by its
  written length while the pedal is down inside the scope, as MG-3056 counts it). Per track, note + pedal-sustained
  + shortened + rest time equals the arrangement length.
- **FR-002**: The playing report MUST give one `arrangement_beats`/`arrangement_seconds` for the scope: from its start to
  its end, where the song end is the later of the last note end and the last section end.
- **FR-003**: No field MUST sum note, pedal-sustained and arrangement time into one duration; the report's text appends, after
  its existing sentence, one clause per track naming them separately ("notes sound N beats, the pedal holds M more; the arrangement is K beats").
- **FR-004**: The `note.hanging` finding that locates its note MUST add `imported_beats`, `repaired_beats`,
  `pedal_sustained_beats` (from the proposed end until the pedal lifts, at most to the song end; 0 when the pedal is up) and `arrangement_beats`; the not-located
  case MUST add only `arrangement_beats`.
- **FR-005**: The existing fields, shares and the repair preview MUST stay unchanged; the MG-1055 golden findings JSON is
  updated once with the new fields, recorded as an explicit fixture change.
- **FR-006**: Everything is read-only, deterministic and offline; no provider call or spend; nothing is saved.
- **FR-007**: No metric, CHART or metric-registry row is added (decision 325); these are report fields only.
- **FR-008**: Tests `backlog.mg_3378.ac01_playing`, `backlog.mg_3378.ac01_hanging` and `backlog.mg_3378.ac01_planted` MUST
  cover US1, US2 and planted faults (pedal time counted inside note time; arrangement taken from the last note end; one
  summed field; imported length reported as arrangement length).

### Key Entities

- **Playing track**: adds note time and pedal-sustained time (beats, seconds).
- **Playing report**: adds arrangement length (beats, seconds).
- **Hanging-note finding**: adds imported, repaired, pedal-sustained and arrangement beats.

## Success Criteria *(mandatory)*

- **SC-001**: In every fixture, note time + pedal-sustained time never exceeds the arrangement length, and each is a
  separate field (0 summed fields).
- **SC-002**: The four planted faults each fail their test (4 of 4).
- **SC-003**: Existing playing-report and inspector tests pass with only the named fixture update.

## Assumptions

- The CX016-0309 trace is not in the repository; the ask's wording (three durations reported separately) is taken
  literally and placed in the two reports that state lengths near MG-1055.
- Size: about 2-3 hours; no split needed.
