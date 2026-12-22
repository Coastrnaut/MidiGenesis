# Feature Specification: MG-2989 Control sliders snap to engine steps and show the range that still changes the song

**Feature Branch**: `feat/spec-ahead-6`
**Created**: 2026-12-22
**Status**: Draft
**Input**: Ledger MG-2989 (capability gui-studio | control-slider, source CX011-0030): "slider snaps to engine steps and shows reachable range"; a planted run where it does not must be rejected. Group R7-G116.

## Context

The composition wizard has two sliders, Complexity and Creativity (MG-2791), each 0..100. The engine reads them through the wizard dials (MG-2791): Creativity has only three outcomes (30 or less restates earlier material; 31..69 changes nothing; 70 or more lets the lead leave the chord tones). Complexity moves every section's energy by (value - 50) / 100 x 0.6, held within 0..1, so once every section is held at its limit a further move changes nothing. Today both sliders move in steps of 1 over the whole 0..100 and give no sign of which moves change the song.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Creativity rests only on its three outcomes (Priority: P1)

A person moving the Creativity slider sees it rest on three stops, each named: "Restate" (30), "As planned" (50) and "Free lead" (70). Arrow keys and Page Up/Down move one stop; the name of the current stop is shown next to the slider in words.

**Why this priority**: 97 of the 101 positions today give one of three results; showing three stops tells the truth about the engine.

**Independent Test**: offscreen, set each of the 101 raw values; the slider ends on 30, 50 or 70 (the stop whose outcome that value had), and the label names that stop.

**Acceptance Scenarios**:

1. **Given** the wizard opens, **When** nothing is touched, **Then** Creativity is at 50 and reads "As planned", and the request is byte-identical to today's 50 / 50 request.
2. **Given** Creativity at 50, **When** the person presses Right Arrow, **Then** it moves to 70 and reads "Free lead"; Left Arrow from 50 moves to 30, "Restate".
3. **Given** a raw value of 12 (set by a mouse drag or a script), **When** it is released, **Then** the slider rests on 30, which has the same outcome as 12.

---

### User Story 2 - Complexity snaps to steps and shows where it still changes the song (Priority: P1)

A person moving Complexity sees it move in steps of 5 and sees, beside it, the range that still changes the song for the chosen genre's sections, for example "Changes the song from 0 to 85". The slider cannot go past either end of that range; the text says why ("beyond 85 every section is already at full energy").

**Why this priority**: moves beyond the range today do nothing and give no sign of it.

**Independent Test**: offscreen, with a genre whose section energies are known, the shown range equals the computed one, the slider refuses values outside it, and every stop inside it changes at least one section's energy.

**Acceptance Scenarios**:

1. **Given** a genre whose lowest section energy is 0.4 and highest 0.9, **When** the wizard shows Complexity, **Then** the range reads from 0 (some section can still drop) to 100 limited by the rule in FR-004.
2. **Given** the person changes genre, **When** the new sections load, **Then** the range is recomputed and the slider is moved inside it if it was outside, and the change is announced in the label.
3. **Given** a value inside the range, **When** the request is built, **Then** the wizard dials give exactly the energies they give today for that value.

### Edge Cases

- A genre whose sections are all at energy 0 or all at 1: the range shrinks to the half that still changes the song; if no move changes anything (impossible with the 0.3 maximum shift unless the plan has no sections), the slider is disabled with the text "No sections to change".
- The default value 50 is always inside the range and always a stop.
- The prompt compiler (applyPrompt) sets a slider value: the value is snapped as in the stories, and the label says it was snapped ("set from the prompt: 62, nearest stop 60").
- Keyboard only: arrow keys, Page Up/Down, Home and End move by stops and to the range ends; focus order is unchanged.
- Screen readers: the accessible description names the stop or the range in words; nothing relies on colour.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Creativity MUST rest only on 30, 50 and 70; any raw value MUST map to the stop with the same engine outcome (0..30 -> 30, 31..69 -> 50, 70..100 -> 70).
- **FR-002**: Each Creativity stop MUST be named in words beside the slider and in its accessible description ("Restate", "As planned", "Free lead").
- **FR-003**: Complexity MUST move in steps of 5 (single step and page step), and any raw value MUST snap to the nearest multiple of 5 inside the reachable range.
- **FR-004**: The reachable Complexity range for a set of section energies MUST be: low = max(0, 50 - (highest energy / 0.6) x 100), rounded up to a step of 5; high = min(100, 50 + ((1 - lowest energy) / 0.6) x 100), rounded down to a step of 5. Inside it, every stop changes at least one section's energy compared with the stop next to it; outside it, nothing changes.
- **FR-005**: The range MUST be shown in words next to the slider and in its accessible description, and recomputed when the genre or the sections change; a value left outside is moved to the nearest end and the move is stated.
- **FR-006**: The engine rule (the wizard dials) MUST NOT change; the request built for any snapped value MUST equal today's request for that value; at 50 / 50 it MUST be byte-identical to today.
- **FR-007**: The step and range rules MUST be a Qt-free function shared by the wizard and its test, so that the GUI and the check cannot disagree.
- **FR-008**: A checker MUST reject a planted slider state that rests off a stop, or shows a range that differs from FR-004, or allows a value outside the range.
- **FR-009**: No menu, shortcut or mnemonic changes; no provider call; stored projects are not affected (the wizard only builds new requests).

### Key Entities

- **Dial steps**: for one dial, the stops, their names (Creativity) and the reachable range (Complexity) for given section energies.

## Success Criteria *(mandatory)*

- **SC-001**: All 101 raw Creativity values end on the stop with their outcome (101 of 101).
- **SC-002**: For three genres, the shown Complexity range equals FR-004, every stop inside it changes the energies, and values outside are refused.
- **SC-003**: The 50 / 50 request is byte-identical to today; for every Complexity stop, the request equals today's for that value.
- **SC-004**: Three planted slider states (off a stop, a wrong range, a value outside the range) are each rejected.

## Assumptions

- Source CX011-0030 is not in the repository; "control slider" is read as the composition wizard's two dial sliders, the only engine-dial sliders in the studio (the transport bar's slider is a position/volume control, not an engine dial). Lead default, reversible.
- A step of 5 for Complexity is a display choice (energy moves 0.03 per step); the engine reads the value continuously and is not changed.
- No metric registry rows and nothing the CHART reads change.
- Estimate about 2.5 h; no split.
