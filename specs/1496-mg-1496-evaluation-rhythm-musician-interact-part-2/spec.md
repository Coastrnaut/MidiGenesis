# Feature Specification: MG-1496 Infill honours density, polyphony, pitch range and busyness controls

**Feature Branch**: `feat/g016-evaluation` (spec folder `1496-mg-1496-evaluation-rhythm-musician-interact-part-2`)

**Created**: 2026-12-19

**Status**: Draft

**Input**: Ledger acceptance of MG-1496 (AC-2): "Infill honours per-bar density, polyphony, pitch range and busyness settings. Test backlog.cap_0162.ac02_infill_honours_controls [fail: Infill ignores the range and writes notes outside it.]"

## Clarifications

### Session 2026-12-19

Autonomous run (lead brief: no blocking questions); each answer is the recommended default, recorded as a reversible decision.

- Q: Do the controls replace the existing context-arm hard register? → A: No; they are a separate option available in every arm, applied after the existing steps (context, motif, listening), so the older options keep their behaviour.
- Q: Which notes count as "sounding" for polyphony? → A: Notes whose start is at or before the new note's start and whose end is after it (a note ending exactly at the start does not count).
- Q: How is a position's strength ranked? → A: Strength 2 at a beat start of the bar's meter, 1 at a half beat, 0 elsewhere.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Keep the infill inside my range (Priority: P1)

As a musician regenerating some bars of a part (infill), I want to give a lowest and highest pitch, so every new note sits inside that range.

**Why this priority**: The named failure is notes outside the range.

**Independent Test**: Regenerate 4 bars of a pitched part with a range of one octave set well away from what the engine writes on its own: every new note is inside the range, and the report says how many notes were moved by octaves or left out.

**Acceptance Scenarios**:

1. **Given** a range low..high, **When** the bars are regenerated, **Then** no new note is below low or above high.
2. **Given** a new note outside the range, **When** one or more octave moves bring it inside, **Then** it is moved by the fewest octaves; **otherwise** it is left out.
3. **Given** a range on a drum or percussion part, **When** it is regenerated, **Then** the range is not applied (drum pitches name instruments, not register).

---

### User Story 2 - Control how much the infill plays (Priority: P1)

As a musician I want to set, per bar, how many new notes may start (density), how many may sound at once (polyphony) and how busy the rhythm may be (busyness), so the new bars match the part around them.

**Acceptance Scenarios**:

1. **Given** a density of N notes per bar (one value for every bar, or one value per regenerated bar), **When** the bars are regenerated, **Then** no regenerated bar has more than N new notes starting in it.
2. **Given** a polyphony of P, **When** the bars are regenerated, **Then** at the start of every new note at most P notes of the part sound (kept and new notes together).
3. **Given** a busyness b between 0 and 1, **When** the bars are regenerated, **Then** the new notes of each bar start on at most floor(b x the bar's sixteenths) different sixteenth positions.
4. **Given** notes must be dropped to meet density or busyness, **Then** notes on stronger beats are kept first (beat starts, then half beats, then other positions), and earlier notes before later ones at the same strength.

---

### User Story 3 - Nothing changes without controls (Priority: P2)

As a musician who sets no control I want infill to behave exactly as before.

**Acceptance Scenarios**:

1. **Given** no control is set, **When** bars are regenerated, **Then** the result and its report are identical to before this feature.

### Edge Cases

- Invalid settings are refused with `regen.bad_controls` and the song is unchanged: low above high or outside 0..127, polyphony below 1, a negative density, a density list whose length is neither 1 nor the number of regenerated bars, busyness outside 0..1.
- Busyness 0 or density 0 write no new notes in those bars (the old notes of the region are still removed, as for any regeneration).
- Kept notes (locked or protected) are never changed or removed by a control; they count toward polyphony but not toward density or busyness, which limit new notes.
- Controls apply to each selected part on its own.
- Locks, protection and collision rules still apply after the controls.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Infill accepts optional controls: pitch range (low and high together), polyphony, per-bar density, and busyness. Each is off unless set.
- **FR-002**: Range: on pitched parts, a new note outside the range is moved by the fewest whole octaves that bring it inside (the lower move on a tie); if none does, it is left out.
- **FR-003**: Busyness b: in each regenerated bar the new notes start on at most floor(b x sixteenths in that bar) positions (a note's position is the sixteenth it starts in); positions are kept by strength, then earliest.
- **FR-004**: Density: in each regenerated bar at most N new notes start (N from the single value or the bar's own value); notes are kept by strength of their position, then earliest, then lower pitch.
- **FR-005**: Polyphony P: a new note is left out when P or more notes of the part (kept notes and new notes already accepted, earliest first) sound at its start.
- **FR-006**: The order is range, busyness, density, polyphony, then the existing lock and collision rules.
- **FR-007**: The regeneration report counts notes moved by octaves and notes left out by each control.
- **FR-008**: Invalid controls are refused with `regen.bad_controls` before anything changes.
- **FR-009**: With no control set, results, reports and every existing test are unchanged.

### Key Entities

- **Infill controls**: optional range (low, high), optional polyphony, density list, optional busyness.
- **Control counts** in the report: folded by range, left out by range, by busyness, by density, by polyphony.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: With a range set, 100% of new notes of the planted infill are inside it; the planted engine output has notes outside it, so the control is exercised.
- **SC-002**: With density, busyness and polyphony set, 100% of regenerated bars meet each limit in the planted test.
- **SC-003**: The test `backlog.cap_0162.ac02_infill_honours_controls` passes, and the existing regeneration tests pass unchanged.
- **SC-004**: Each invalid control is refused with `regen.bad_controls` and the song is byte-identical afterwards.

## Assumptions

- "Infill" is region regeneration (selected parts, a bar range), the existing way the product rewrites some bars.
- Controls apply to fresh notes only; old notes outside the region and kept notes stay as they are.
- Delivery is the core option with its test; studio, CLI and MCP surfaces can pass the controls later and are not part of this feature.
