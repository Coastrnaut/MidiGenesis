# Feature Specification: Odd meter and long form in song from source

**Feature Branch**: `round8/mg-1063-1067-rhythm` (group G15; spec folder `specs/1067-mg-1067-odd-meter-long-form-song`)

**Created**: 2026-12-10

**Status**: Draft

**Input**: MG-1067 (Round 8, handle F17-b, group G15, wave 3). Plan entry "MG-1067 — F17-b Odd meter and long form in
song from source" in `docs/lab/engineering/rounds/round8/round8-plan.md` (scope: odd meter (3/4, 7/8 to 4/4 form,
pickup policy), long form; files `song_from_source.*`); master plan §R8F17 ("support explicit meter and rests, long
form/cancel") and §6 R8F17-AC02, AC05. Predecessors MG-1065 (additive 7/8 drum unit) and MG-1066 (song from source).
Start: PRE; listening not evaluated.

Audit (this branch): MG-1066 copies the source's time map, so a 3/4 or 7/8 source already gives the right bar ticks,
but its Drums role runs the 4/4 grid engine (kicks by 16th modulo, not on the 2+2+3 grouping), it has no notion of a
pickup into the source's first bar, no meter-conversion request (a 7/8 idea cannot silently become 4/4), and no
cancellation, deadline or size limit for long pieces.

## Clarifications

### Session 2026-12-10

Autonomous run: recommended reversible defaults; recorded as lead-reviewable decisions in the commit.

- Q: Under `into_next`, what happens to the pickup notes at the end of each carried cycle itself? → A: The tiled copy
  drops every pickup note first; then pickups are added only before bars that start a carried source cycle (bar > 0),
  on the source track, whether or not the bar before belongs to a carrying section.
- Q: Which source tracks do pickups belong to? → A: Every source track whose role the destination section lists;
  locked tracks keep their lock on pickup notes.
- Q: How often are the cancel token and deadline checked? → A: Before each section of each track (source copy and
  generated roles) and before each transition; the clock is read only there, so the output never depends on time.
- Q: Does a 3/4 source change the Drums role? → A: No: x/4 meters use the role engine (its grid follows the time
  map); only x/8 meters use the additive unit.
- Q: Does the note limit count transitions? → A: Yes: the limit applies to the finished song before ids are assigned.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A 3/4 or 7/8 source keeps its meter (Priority: P1)

**Why this priority**: R8F17-AC02.

**Independent Test**: a 3/4 source (bar = 1440 ticks) and a 7/8 source (bar = 1680 ticks) extended to 32 bars; every
section boundary and chord tick checked against an independent tick table (bar x bar length).

**Acceptance Scenarios**:

1. **Given** a 3/4 source and sections 8/16/8, **When** composed, **Then** sections start at ticks 0, 11520, 34560,
   the song ends at 46080, chords repeat every 11520 ticks and the meter is 3/4 throughout.
2. **Given** a 7/8 source, **When** composed with Drums listed, **Then** the Drums notes of every bar are the MG-1065
   2+2+3 unit (kicks at 0, 480, 960 of each 1680-tick bar, snare at 960), and the song is 32 x 1680 ticks long.
3. **Given** a request to convert the 7/8 source to 4/4 (target meter differs from the source), **When** composed,
   **Then** it is refused (`song_from_source.meter_conversion_unsupported`) with no output (R8F17-AC02 negative).
4. **Given** a source whose meter changes inside the 8 bars, **When** composed, **Then** it is refused
   (`song_from_source.bad_source`).

---

### User Story 2 - Pickup policy (Priority: P1)

A source whose last beat is a pickup into its own first bar (an anacrusis).

**Independent Test**: a 4/4 source with a declared one-beat pickup (notes starting in the last 480 ticks of bar 8);
sections A (carries source) 16 bars, B (does not carry) 8 bars, A' 8 bars.

**Acceptance Scenarios**:

1. **Given** pickup policy `repeat` (default), **When** composed, **Then** the pickup notes sound at the end of every
   carried 8-bar cycle (exactly the MG-1066 tiling).
2. **Given** policy `into_next`, **When** composed, **Then** a pickup sounds only where the next bar continues the
   source: inside A between its cycles, and at the end of B into A' (placed in B's last beat on the source track even
   though B does not carry the source), but not at the end of A into B and not at the song end.
3. **Given** a pickup longer than one bar or negative, **When** composed, **Then** `song_from_source.bad_pickup`.

---

### User Story 3 - Long form with limits and cancellation (Priority: P2)

**Why this priority**: R8F17-AC05.

**Independent Test**: a 96-bar 4/4 song at 112 BPM (about 3.4 minutes) from the MG-1066 source.

**Acceptance Scenarios**:

1. **Given** the 96-bar request, **When** composed twice, **Then** both results are complete (96 bars, every listed
   role sounding, no note past the end) and byte-identical, and the note count is below the note limit.
2. **Given** a cancel token set after the composer has started (by a test hook after the second section), **When**
   composed, **Then** it fails with `song_from_source.cancelled` and returns no composition (no partial result).
3. **Given** a deadline that a test clock passes during the run, **When** composed, **Then**
   `song_from_source.timeout` with no composition (R8F17-AC05 negative).
4. **Given** a note limit below what the song needs, **When** composed, **Then** `song_from_source.too_large` and no
   composition.

### Edge Cases

- 5/8 and 9/8 sources use the 2+3 and 2+2+2+3 groupings; another x/8 meter needs explicit groups or the Drums role
  falls back to the role engine with a report note.
- A pickup in a source whose first section does not carry the source never precedes bar 0.
- A cancelled or timed-out run leaves the caller's request untouched.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The song MUST keep the source's single meter and tempo for every bar; a source with a meter change
  inside its 8 bars is refused (`song_from_source.bad_source`).
- **FR-002**: A request MAY name a target meter; when it differs from the source meter the request is refused with
  `song_from_source.meter_conversion_unsupported` (no implicit conversion in either direction).
- **FR-003**: When the source meter has denominator 8 and the Drums role is generated, each listed section's Drums
  MUST be the MG-1065 additive pattern with the eighth as unit and groups from the request (positive, summing to the numerator, else `song_from_source.bad_groups`) or the
  defaults 5: 2+3,
  7: 2+2+3, 9: 2+2+2+3 (velocities scaled by the section energy like every generated part); another x/8 meter without
  groups uses the role engine and the report says so.
- **FR-004**: A request MAY declare the source's pickup length in ticks (0..one bar, else `song_from_source.bad_pickup`)
  and a policy: `repeat` (default; the MG-1066 tiling) or `into_next`: pickup notes (source notes starting in the last
  pickup-length ticks of bar 8) sound before a bar only when that bar starts a carried source cycle, including at the
  end of a section that does not carry the source, and never at the song end or before bar 0.
- **FR-005**: The composer MUST honour a cancel token and a deadline (milliseconds from the injected clock, default the
  steady clock) checked before each section and role step (deadline 0 = none; both unset by default); on either it returns `song_from_source.cancelled` or
  `song_from_source.timeout` and no composition.
- **FR-006**: The composer MUST refuse a song whose notes would exceed the note limit (default 200000) with
  `song_from_source.too_large` and no composition.
- **FR-008**: A target meter equal to the source meter is accepted and changes nothing.
- **FR-007**: MG-1066 behaviour for a 4/4 source with no pickup, target meter, groups, token or deadline MUST stay
  byte-identical (the MG-1066 test keeps passing unchanged).

### Key Entities

- **Meter request**: optional target meter; optional additive groups.
- **Pickup**: length in ticks and policy (repeat, into_next).
- **Run limits**: cancel token, deadline ms, clock, note limit.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 100% of section and chord ticks match the independent tables for 3/4 and 7/8; 7/8 drums match the
  2+2+3 unit in every drum bar (evidence: `core.song_from_source_meter` ctest log).
- **SC-002**: The conversion request and the mixed-meter source are refused with no output.
- **SC-003**: `into_next` places exactly the expected pickups (count and ticks) and none at the A->B boundary or the
  song end.
- **SC-004**: The 96-bar song is complete and byte-identical on a repeat run; cancel, timeout and note-limit runs
  return no composition.
- **SC-005**: `core.song_from_source` (MG-1066) still passes.

## Assumptions

- The deadline is cooperative (checked between steps), not preemptive.
- Wall-clock duration of the 96-bar run is logged, not asserted (machine dependent).
- Listening is not evaluated (PRE); no provider, network or holdout input; Qt-free core.
