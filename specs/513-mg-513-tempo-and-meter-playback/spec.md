# Feature Specification: MG-513 Tempo and meter playback

**Feature Branch**: `513-mg-513-tempo-and-meter-playback`

**Created**: 2026-11-30

**Status**: Draft

**Input**: User description: "MG-513 Tempo and meter playback: Use exact tempo map and musical position for variable tempo and meter. Acceptance: Time/tick conversion reference fixtures."

**Dependency and divergence**: Depends on MG-512 (the shared transport, done in this branch). The phase was moved ahead of MG-497..MG-511 with a recorded divergence: playback does not depend on candidate comparison. The tempo and meter map itself is the existing MG-011 map, and this feature makes playback use it exactly.

## Clarifications

### Session 2026-11-30

These were resolved autonomously as documented, reversible defaults (worktree agent rules). None of them is an owner approval.

- Q: Should the existing double-based conversion be replaced by the exact one? → A: No. The exact conversion is added beside it, and the existing functions stay byte-identical (FR-005). A test bounds their difference to below 1 µs over the fixture range.
- Q: How are times between ticks mapped back to ticks? → A: Floor, in both the exact microsecond API and the seconds-to-position helper. The existing `secondsToTick` keeps its rounding.
- Q: Which beat unit is used in positions for compound meters such as 6/8? → A: The meter's denominator note (an eighth note in 6/8), as in the existing `ticksPerBeat` (MG-011). Compound-beat grouping is not inferred.
- Q: Where do the fixtures live, and who produces the expected values? → A: In `tests/fixtures/tempo_map/reference_v1.json`, with expected values written by hand from the definitions. An independent Python oracle using exact fractions recomputes them and fails on any mismatch. The C++ tests read the same file.
- Q: Does the transport keep the map of the loaded material or of the current document? → A: Of the loaded material. The position must describe what is sounding, and a stale song is refused anyway (MG-512).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Exact time for every musical position (Priority: P1)

A piece changes tempo (for example 120 to 60 BPM) and meter (4/4 to 7/8 to 3/4). When the musician plays it, every note starts at the exact time the tempo map defines. When they ask where a note sits, they get the same bar, beat and tick in every view. The conversion between musical position and time is exact, not an accumulated floating-point estimate.

**Why this priority**: The acceptance gate requires reference fixtures for time/tick conversion. Every later playback, loop and cache feature uses this conversion.

**Independent Test**: Convert each probe tick of a reference fixture (several tempo and meter maps, several PPQ values) to exact microseconds, to seconds and to bar/beat/tick, and back. Every value matches the fixture, and the fixture's expected values are recomputed by an independent oracle.

**Acceptance Scenarios**:

1. **Given** 120 BPM until tick 960 then 60 BPM at PPQ 480, **When** tick 1440 is converted, **Then** the result is exactly 2 000 000 µs (2.0 s).
2. **Given** a 4/4 bar 0 and 7/8 from bar 1, **When** tick 1920 + 3×240 + 10 is converted, **Then** the position is bar 2 (1-based), beat 4, tick 10.
3. **Given** a time between two ticks, **When** it is converted to a tick, **Then** the result is the tick at or before that time (floor). Rounding is documented and identical in both directions.

---

### User Story 2 - The transport shows musical position (Priority: P1)

While the song plays or is paused, the transport reports the playhead as bar.beat.tick, derived from the loaded material's tempo and meter map, in addition to seconds. After a seek to a time, the reported bar and beat match the map. An instrument preview uses the preview's own tempo.

**Independent Test**: Load a variable-tempo song into the transport and seek to the exact time of bar 3 beat 1. The transport reports "3.1.0".

---

### User Story 3 - Rendered playback follows the tempo map (Priority: P2)

The offline render that feeds playback places each note's first sound at the time the tempo map gives, to within one audio sample, also after tempo changes.

**Independent Test**: Render a single note placed after a tempo change. No sound occurs before the expected sample, and sound starts within a few samples of it.

### Edge Cases

- A negative tick, a negative time or a position with a beat or tick outside its bar is refused with a typed error (`time.bad_position`) or clamped where the existing API already clamps (secondsToTick ≤ 0 gives 0).
- Tempo changes that do not fall on a beat, and meter changes at bar boundaries only (the existing MG-011 rule). Fragmentary bars are not supported, which is a documented difference from DAWs that allow them.
- Large positions: the exact conversion must not overflow for songs up to the render bound (1800 s) at the highest supported PPQ. Beyond that it fails with `time.overflow` instead of giving a wrong value.
- Times past the last tempo change extend the last tempo.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The core MUST convert a tick to exact elapsed time as a rational number of microseconds, using the integer tempo map (microseconds per quarter note, PPQ).
- **FR-002**: The core MUST convert microseconds to a tick exactly (floor), consistently with FR-001, so that `tick → µs → tick` round-trips for every tick.
- **FR-003**: The core MUST convert a tick to a musical position (bar, beat, tick-in-beat; beat = the meter's denominator note) and back. It MUST refuse invalid positions.
- **FR-004**: The project MUST include versioned reference fixtures (several tempo maps, meter maps and PPQ values), checked by the C++ tests and by an independent oracle that recomputes every expected value from the fixture definition.
- **FR-005**: The existing conversion functions and their results MUST stay unchanged. Existing render, MIDI export and regression fixture hashes MUST NOT change.
- **FR-006**: The shared transport (MG-512) MUST report the playhead as a musical position, using the tempo and meter map of the material it holds.
- **FR-007**: Rendered playback MUST place note onsets at the tempo-map time to within one sample at the render rate, verified with a tempo change before the note.
- **FR-008**: All conversions MUST be Qt-free and work in the core-only build.

### Key Entities

- **Musical position**: bar (0-based internally, 1-based when shown), beat within the bar, and tick within the beat.
- **Reference fixture**: a set of named cases, each with PPQ, tempo changes (tick, µs per quarter), meter changes (bar, numerator, denominator) and probes (tick → exact µs as numerator/denominator, seconds, bar/beat/tick; µs → tick).

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 100% of fixture probes match exactly (rational microseconds and bar/beat/tick), in the C++ tests and in the independent oracle.
- **SC-002**: The `tick → µs → tick` round trip holds for every tick from 0 to 20 bars in every fixture case.
- **SC-003**: The rendered onset error is at most 1 sample at 44.1 kHz after a tempo change.
- **SC-004**: There are 0 changed existing fixture hashes or regression outputs.

## Assumptions

- The exact rational conversion is additive. The existing double-based functions stay as the fast path for rendering, and they are proven to agree with the exact values to within 1 µs over the fixture range.
- Display format: `bar.beat.tick` with bar and beat 1-based and tick 0-based (for example `3.1.0`), as in common DAWs (S481).
- Onset verification (FR-007) is offline-buffer evidence only. It is not listening or speaker evidence, which stays owner-pending.
- Non-goals: editing tempo or meter in the UI (arrangement phase MG-432+), fragmentary bars, tempo ramps (MIDI tempo maps are stepwise), and MIDI clock or SMPTE output.
