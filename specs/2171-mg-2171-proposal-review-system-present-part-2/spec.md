# Feature Specification: Performance curve proposals - ritardando, sustain pedal, controller curves (MG-2171)

**Feature Branch**: `feat/w1-g029-proposal-review`

**Created**: 2026-12-18

**Status**: Draft

**Input**: Ledger row MG-2171 (CAP-0535 part 2, proposal review, actor system). AC-2: the performance role can propose a
ritardando tempo curve, sustain pedal and other controller curves, not only velocity changes (fail: the proposal
contains velocity changes only).

## Clarifications

### Session 2026-12-18

- Q: What happens when whole-BPM rounding makes two neighbouring ritardando points equal (a small percentage over many beats)? → A: The repeated value is left out, so the points stay strictly decreasing; the slowest point is always base x (1 - P/100) rounded (lead default, reversible).
- Q: Which beat do the per-beat points use in a section with a meter change? → A: The beat of the meter in force in each bar (its denominator note), as the song's time map defines it.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - The performance role proposes a ritardando (Priority: P1)

The person asks the performance role (the expression specialist) to shape the end of a section. Besides the existing
velocity, timing and articulation shapes, the role can propose a written ritardando: the tempo slows step by step over
the last bars of the section and the original tempo returns where the next section starts.

**Why this priority**: a ritardando is a tempo change; shifting note onsets only imitates it and leaves the tempo map
flat, so a sequencer or DAW plays the section at the base tempo.

**Independent Test**: a compiled song at 100 BPM with sections A and B; the ritardando proposal for A adds tempo points
inside the last bars of A, each slower than the one before, the slowest no lower than 100 x (1 - the chosen percentage),
and a 100 BPM point at the first bar of B; every note of the song is unchanged.

**Acceptance Scenarios**:

1. **Given** a section with a following section, **When** the ritardando is proposed with 20% over 2 bars, **Then** the
   proposed version's tempo map holds one point per beat of the last 2 bars, strictly decreasing, the last at 80 BPM or
   faster, and a point back at the base tempo where the next section starts.
2. **Given** the last section of the song, **When** the ritardando is proposed, **Then** no restoring point is added.

---

### User Story 2 - The performance role proposes sustain pedal and controller curves (Priority: P1)

For a pitched track and a section, the role can propose a sustain pedal (pedal down at each bar start, up half a beat
before the bar ends) and an expression swell (expression controller rising over the section, one value per beat).

**Why this priority**: pedal and controller curves carry the performance of piano and sustained parts; velocity alone
cannot express them.

**Independent Test**: the pedal proposal on a pad track adds, per bar of the section, a controller-64 value 127 at the
bar start and 0 half a beat before the bar end; the swell adds controller-11 values on every beat, non-decreasing from
64 to 127; notes unchanged.

**Acceptance Scenarios**:

1. **Given** a pitched, unlocked track and section, **When** curves are proposed, **Then** the result offers
   `ritardando`, `sustain_pedal` and `expression_swell` candidates, each a plan revision the person can stage and
   approve, and none of them changes a note (pitch, start, length, velocity, articulation).
2. **Given** a drum track, **When** the pedal or swell is asked for, **Then** it is refused naming the drum track; the
   ritardando (song-wide tempo) is still possible.
3. **Given** a locked track or locked section, **When** curves are proposed, **Then** the request is refused naming the
   lock.
4. **Given** an approved curve proposal, **When** it is applied, **Then** the song version holds the tempo points or
   controller events of the candidate.

### Edge Cases

- A bad request (unknown curve name, unknown track or section, percentage outside 5..50, bars outside 1..8 or more than
  the section has) is refused with a field-specific message.
- A position not representable at the plan's resolution drops that candidate with a reason; the others remain.
- Existing controller events of the same controller at the same tick are replaced (the directive rule); other events
  stay.
- A candidate whose dry run changes any note is dropped with a reason, never offered.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The performance role MUST offer a performance-curve proposal for one track and one plan section with three
  curve kinds: `ritardando`, `sustain_pedal`, `expression_swell`; an empty curve name asks for every kind.
- **FR-002**: `ritardando` MUST add at most one tempo point per beat (a value equal to the previous after rounding is left out) over the last N bars of the section (N 1..8, default 2),
  strictly decreasing from just below the tempo in force to base x (1 - P/100) (P 5..50, default 20), rounded to whole
  BPM, and a point at the base tempo at the next section's first bar when the section is not the last.
- **FR-003**: `sustain_pedal` MUST add, on the track, controller 64 value 127 at each bar start of the section and value
  0 half a beat before each bar's end.
- **FR-004**: `expression_swell` MUST add, on the track, controller 11 on every beat of the section, rising linearly from
  64 to 127 (non-decreasing, first 64, last 127).
- **FR-005**: Each candidate MUST be a plan revision (tempo points and exact controller directives) checked by a dry run;
  a candidate whose result changes any note or breaks a lock is dropped with its reason.
- **FR-006**: Requests on a locked track or section MUST be refused; pedal and swell on a drum or percussion track MUST
  be refused.
- **FR-007**: The proposal MUST go through the existing change-request path (staged, approved only by the person); the
  role never applies it.
- **FR-008**: Deterministic: the same song and request give the same candidates; no randomness, no provider call.
- **FR-009**: The existing velocity, timing and articulation shapes are unchanged.

### Key Entities

- **Curve candidate**: id, curve kind, the added tempo points (tick, BPM) or controller events (tick, controller,
  value), the revised plan, rationale.

## Success Criteria *(mandatory)*

- **SC-001**: For the fixture, the proposal set contains 3 candidates (ritardando, sustain_pedal, expression_swell); 0 of
  them changes a note.
- **SC-002**: The ritardando candidate's version has at least 8 tempo points in the last 2 bars of a 4/4 section,
  strictly decreasing, the slowest at least 80% of the base, and the base restored at the next section.
- **SC-003**: The pedal candidate holds 2 controller-64 events per bar of the section; the swell holds one controller-11
  event per beat, first 64 and last 127.
- **SC-004**: Approving a candidate yields a version holding those tempo points or events.

## Assumptions

- "The performance role" is the MG-212 expression specialist (role `expression_specialist`).
- Tempo points apply to the whole song (tempo is global); the track only names the section's context for a ritardando.
- Pedal timing per bar (not per chord change) is the default; per-chord pedalling is out of scope.
