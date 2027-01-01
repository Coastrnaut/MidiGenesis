# Feature Specification: MG-2989 Control sliders snap to engine steps and show the range that still changes the song

**Feature Branch**: `feat/spec-ahead-6`
**Created**: 2026-12-22
**Status**: Draft
**Input**: Ledger MG-2989 (capability gui-studio | control-slider, source CX011-0030): "slider snaps to engine steps and shows reachable range"; a planted run where it does not must be rejected. Group R7-G116.

## Context

The composition wizard has two sliders, Complexity and Creativity (MG-2791), each 0..100. The engine reads them through the wizard dials (MG-2791): Creativity has only three outcomes (30 or less restates earlier material; 31..69 changes nothing; 70 or more lets the lead leave the chord tones). Complexity moves every section's energy by (value - 50) / 100 x 0.6, held within 0..1, so once every section is held at its limit a further move changes nothing. Today both sliders move in steps of 1 over the whole 0..100 and give no sign of which moves change the song.

## Clarifications

### Session 2026-12-22

- Q: Which section energies set the Complexity range? → A: The sections of the request the wizard would build now (the genre preset's form with the current length), before the dials are applied.
- Q: When does a slider snap, on release or while dragging? → A: On every value change, so the request never reads a value off a stop.
- Q: What does the reachable-range example look like with real numbers? → A: Section energies 0.85 to 0.9 give 0 to 75 (above 75 every section is at full energy); 0.4 to 0.9 give the full 0 to 100; 0.0 to 0.1 give 30 to 100.
- Q: Can the person move Complexity past the range ends? → A: No; the slider's own limits are the range ends, and the text names why.
- Q: Does the prompt compiler's value keep its raw number anywhere? → A: No; it is snapped like any other value and the label names the raw value and the stop once.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Creativity rests only on its three outcomes (Priority: P1)

A person moving the Creativity slider sees it rest on three stops, each named: "Restate" (30), "As planned" (50) and "Free lead" (70). Arrow keys and Page Up/Down move one stop; the name of the current stop is shown next to the slider in words.

**Why this priority**: 97 of the 101 positions today give one of three results; showing three stops tells the truth about the engine.

**Independent Test**: offscreen, set each of the 101 raw values; the slider ends on 30, 50 or 70 (the stop whose outcome that value had), and the label names that stop.

**Acceptance Scenarios**:

1. **Given** the wizard opens, **When** nothing is touched, **Then** Creativity is at 50 and reads "As planned", and the request is byte-identical to today's 50 / 50 request.
2. **Given** Creativity at 50, **When** the person presses Right Arrow, **Then** it moves to 70 and reads "Free lead"; Left Arrow from 50 moves to 30, "Restate".
3. **Given** a raw value of 12 (set by a mouse drag or a script), **When** the value changes, **Then** the slider moves at once to 30, which has the same outcome as 12.

---

### User Story 2 - Complexity snaps to steps and shows where it still changes the song (Priority: P1)

A person moving Complexity sees it move in steps of 5 and sees, beside it, the range that still changes the song for the chosen genre's sections, for example "Changes the song from 0 to 75". The slider cannot go past either end of that range; the text says why ("beyond 75 every section is already at full energy").

**Why this priority**: moves beyond the range today do nothing and give no sign of it.

**Independent Test**: offscreen, with a genre whose section energies are known, the shown range equals the computed one, the slider refuses values outside it, and every stop inside it changes at least one section's energy.

**Acceptance Scenarios**:

1. **Given** a request whose section energies run from 0.85 to 0.9, **When** the wizard shows Complexity, **Then** the range reads "Changes the song from 0 to 75" and the slider stops at 75; with energies 0.4 to 0.9 it reads 0 to 100.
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
- **FR-003**: Complexity MUST move in steps of 5 (single step and page step), and any raw value MUST snap, on every value change, to the nearest multiple of 5 inside the reachable range; the slider's limits are the range ends.
- **FR-004**: The reachable Complexity range for the section energies of the request the wizard would build now, before the dials, MUST be: low = max(0, 50 - (highest energy / 0.6) x 100), rounded DOWN to a step of 5; high = min(100, 50 + ((1 - lowest energy) / 0.6) x 100), rounded UP to a step of 5, at most 100. Inside it, every stop changes at least one section's energy compared with the stop next to it; beyond the ends nothing changes. (Corrected 2027-01-01 from the research note RAB, checked against `applyWizardDials`.)
- **FR-005**: The range MUST be shown in words next to the slider and in its accessible description, and recomputed whenever an input of the plan changes (genre, tempo, duration, seed, the instrument checks) and after the prompt is applied; a value left outside is moved to the nearest end and the move is stated. When some but not all sections are at a limit at the chosen value, the label says how many ("3 of 8 sections are at full energy").
- **FR-006**: The engine rule (the wizard dials) MUST NOT change; the request built for any snapped value MUST equal today's request for that value; at 50 / 50 it MUST be byte-identical to today.
- **FR-007**: The step and range rules MUST be a Qt-free function shared by the wizard and its test, so that the GUI and the check cannot disagree.
- **FR-008** (decision 494: outside the five risk areas an ordinary test is enough; the three states are ordinary test cases): A checker MUST reject a planted slider state that rests off a stop, or shows a range that differs from FR-004, or allows a value outside the range.
- **FR-009**: No menu, shortcut or mnemonic changes; no provider call; stored projects are not affected (the wizard only builds new requests).

### Key Entities

- **Dial steps**: for one dial, the stops, their names (Creativity) and the reachable range (Complexity) for given section energies.

## Success Criteria *(mandatory)*

- **SC-001**: All 101 raw Creativity values end on the stop with their outcome (101 of 101).
- **SC-002**: For four sets of section energies (0.85..0.9 gives 0..75, 0.86..0.9 gives 0..75, 0.4..0.9 gives 0..100, 0.0..0.1 gives 30..100), the shown Complexity range equals FR-004, every stop inside it changes the energies, and values outside are refused.
- **SC-003**: The 50 / 50 request is byte-identical to today; for every Complexity stop, the request equals today's for that value.
- **SC-004**: Three planted slider states (off a stop, a wrong range, a value outside the range) are each rejected.

## Assumptions

- Source CX011-0030 is not in the repository; "control slider" is read as the composition wizard's two dial sliders, the only engine-dial sliders in the studio (the transport bar's slider is a position/volume control, not an engine dial). Lead default, reversible.
- A step of 5 for Complexity is a display choice (energy moves 0.03 per step); the engine reads the value continuously and is not changed.
- No metric registry rows and nothing the CHART reads change.
- Estimate about 2.5 h; no split.
