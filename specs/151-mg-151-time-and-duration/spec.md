# Feature Specification: MG-151 Time and duration

**Feature Branch**: `worktree-agent-a4e5c2c396632e70f` (spec directory `151-mg-151-time-and-duration`)

**Created**: 2026-11-30

**Status**: Draft

**Input**: User description: "MG-151 Time and duration: Represent bar-relative beat positions, PPQ, pickups, variable tempo/meter and tuplets. Acceptance: Exact integer tick conversion and roundtrip against canonical score. Rational bar/beat positions and note values converted to integer ticks with explicit meter/tempo via the existing time map; exact round-trip; errors for impossible positions."

## Clarifications

### Session 2026-11-30

Autonomous run: documented reversible defaults, not owner approvals.

- Q: How are beats inside the pickup bar numbered? → A: As the last beats of a virtual full bar 0 in the first meter (musical anacrusis convention): with `PICKUP 1/4` in 4/4 the pickup is beat 4 of bar 0, so bar 0 beat 4 = tick 0; earlier beats of bar 0 do not exist (`mgl.time.before_start`).
- Q: How is a pickup that is not a whole number of beats represented in the score? → A: The score's first bar gets the meter `k/d` with the smallest power-of-two `d ≥` the first meter's denominator (≤ 64, dividing 4·PPQ) such that the pickup is `k` whole beats of `1/d`; if none exists the plan is refused (`mgl.time.pickup_unrepresentable`).
- Q: What does an unpositioned TEMPO mean when there is a pickup? → A: The very start (tick 0, the start of the pickup). Positioned tempos convert their bar/beat; a missing start tempo is filled with 120 BPM at tick 0.
- Q: What PPQ suggestion accompanies an inexact value? → A: The least common multiple of the current PPQ and the denominator that makes the value integral (e.g. PPQ 96 with an eighth-note quintuplet → 480), provided it is ≤ 9600; otherwise "not representable at any supported PPQ".
- Q: How is "roundtrip against the canonical score" demonstrated? → A: (1) bar-start agreement between the timeline and the score time map for every bar; (2) `TimeMap::validate`; (3) composition JSON save/load preserves the tempo/meter maps; (4) MIDI write/read of a composition with notes placed at musical positions preserves the tempo/meter maps and note ticks.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Musical positions become exact ticks (Priority: P1)

A plan says "tempo change at bar 9, beat 5/2" or "this note lasts a dotted eighth / an eighth-note
triplet". MidiGenesis converts every bar/beat position and note value to an exact integer tick using
the plan's PPQ and meter changes, and converts ticks back to the same bar/beat position.

**Why this priority**: Acceptance requires exact integer tick conversion and roundtrip.

**Independent Test**: For a plan with mixed meters, every tick in the first N bars converts to a position and back to the same tick; every on-grid position converts to a tick and back to the same (normalised) position; a table of note values maps to known tick counts.

**Acceptance Scenarios**:

1. **Given** PPQ 480 and 4/4, **When** converting bar 2 beat 1, **Then** tick 1920; bar 2 beat 5/2 → 2640.
2. **Given** 4/4 for 8 bars then 7/8 from bar 9, **When** converting bar 10 beat 1, **Then** 8×1920 + 1×1680 = 17040, and the reverse gives bar 10 beat 1.
3. **Given** PPQ 480, **Then** 1/4 = 480, 1/8. = 360, 1/8t = 160, 1/16t5:4 = 96, 1/2.. = 1680, 1/4.. = 840 ticks.

---

### User Story 2 - Pickups and changing tempo/meter match the canonical score (Priority: P1)

A plan with a pickup (anacrusis), several meters and tempo changes produces a time map that is
exactly the canonical score's time map: bar starts, meter changes and tempo changes agree, and a
note placed at a musical position survives saving the score and MIDI export/import at the same tick.

**Why this priority**: Acceptance requires roundtrip against the canonical score; MGL must not invent a second timeline.

**Independent Test**: Build the score time map from the plan; compare every bar start with the plan conversion; serialise the composition (JSON and MIDI) and re-import; compare tempo/meter maps and note ticks.

**Acceptance Scenarios**:

1. **Given** `PICKUP 1/4` in 4/4, **Then** the pickup bar 0 lasts 480 ticks, bar 0 beat 4 is tick 0 and bar 1 beat 1 is tick 480; the score represents the pickup as a first bar of 1/4.
2. **Given** tempo changes at musical positions, **Then** the score tempo map has the same changes at the converted ticks with exact MIDI microsecond values.
3. **Given** a note at bar 9 beat 5/2, **When** the composition is saved and reloaded and exported/imported as MIDI, **Then** the note starts at the same tick.

---

### User Story 3 - Impossible times are refused with reasons (Priority: P1)

Positions that do not exist (beat 5 in a 4/4 bar, bar 0 without a pickup, a beat inside the pickup
before its start, negative ticks), values that cannot be represented exactly at the plan's PPQ
(an eighth-note quintuplet at PPQ 96), pickups as long as a bar, meters whose beat cannot be
divided at the PPQ and positions after the end of the plan are refused with actionable diagnostics.

**Why this priority**: The roadmap requires errors for impossible positions instead of rounding.

**Independent Test**: A manifest of invalid timing plans maps to expected codes and JSON paths.

**Acceptance Scenarios**:

1. **Given** `TEMPO 100 AT BAR 3 BEAT 5` in 4/4, **Then** `mgl.time.beat_out_of_bar`.
2. **Given** `RHYTHM 1/8t5` at PPQ 96, **Then** `mgl.time.inexact` with a hint naming a PPQ that works.
3. **Given** `PICKUP 1/1` in 4/4, **Then** `mgl.time.pickup_too_long`.

### Edge Cases

- No meter → 4/4 from bar 1; no tempo at the start → 120 BPM at tick 0; no PPQ → 480.
- Pickup that is not a whole number of beats of the first meter (e.g. 1/8 in 4/4) is represented by a finer meter denominator for the pickup bar (1/8); pickups with tuplet values that no power-of-two meter can represent are refused.
- Meter changes only at bar ≥ 1 (bar 0 is the pickup); a meter at bar 0 is refused.
- Tempo changes may sit inside the pickup (bar 0) and at non-integer beats if exact.
- Very large bars (up to 1,000,000) convert without overflow.
- Beat values are 1-based rationals; beat 1 is the downbeat; the beat unit is the meter denominator (6/8 counts six eighth-note beats).

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The system MUST build a musical timeline from a plan: PPQ (default 480), pickup, meter changes (default 4/4 at bar 1), tempo changes (default 120 BPM at the start).
- **FR-002**: The system MUST convert a bar/beat position to an integer tick exactly, and refuse positions outside a bar, before the start, in a non-existent pickup or beyond the representable range.
- **FR-003**: The system MUST convert any non-negative tick to its bar/beat position, such that converting back yields the same tick.
- **FR-004**: The system MUST convert note values (fractions of a whole note with dots and tuplets) to integer ticks exactly, refusing values not representable at the PPQ, with a hint naming a suitable PPQ.
- **FR-005**: The system MUST produce the canonical score's time map from the plan (the existing tick/tempo/meter model): bar k of the plan maps to score bar k (with pickup) or k−1 (without), pickups become a first bar whose meter equals the pickup length, and tempo changes carry exact MIDI microsecond values.
- **FR-006**: Timing validation MUST report impossible positions in the plan's tempo statements, meter statements, pickup and theme rhythms with stable `mgl.time.*` codes, JSON paths and source locations.
- **FR-007**: Positions after the plan's end (sum of section lengths, when sections exist) MUST be refused.
- **FR-008**: The timeline MUST be Qt-free, use exact integer/rational arithmetic only, and be covered by the core-only check.

### Key Entities

- **Musical timeline**: PPQ, pickup length in ticks, ordered meter segments (start bar, numerator, denominator, start tick), tempo changes (tick, microseconds), plan end bar.
- **Bar/beat position**: bar (0 = pickup), 1-based rational beat.
- **Note value**: MG-147 duration (fraction, dots, tuplet).

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: Every tick of the first 64 bars of a mixed-meter plan with pickup (at least 100,000 ticks) roundtrips tick → position → tick exactly.
- **SC-002**: Every on-grid position at 1/16 and triplet-1/8 resolution in those bars roundtrips position → tick → position exactly.
- **SC-003**: Score time maps built from plans agree with the plan conversion for every bar start (100%), survive composition save/load and MIDI write/read with identical tempo/meter maps, and notes keep their ticks.
- **SC-004**: 100% of timing manifest cases report the expected code at the expected path.
- **SC-005**: Historical tests remain green in Debug, Release and core-only builds.

## Assumptions

- Seconds/real-time conversion stays in the existing time map; MGL deals in ticks.
- Tempo values are rounded to the nearest MIDI microsecond per quarter by the existing time map (MIDI's own resolution); tick positions are never rounded.
- Swing/groove timing and expressive offsets are out of scope (later features).
