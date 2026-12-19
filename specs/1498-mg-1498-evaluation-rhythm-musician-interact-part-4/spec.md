# Feature Specification: MG-1498 Phase step length for the phasing process

**Feature Branch**: `feat/g017-evaluation` (spec folder `1498-mg-1498-evaluation-rhythm-musician-interact-part-4`)

**Created**: 2026-12-19

**Status**: Draft

**Input**: Ledger acceptance of MG-1498 (AC-4): "The phasing process lets the person set the phase step length in bars; the second voice moves one step per step length, and the reopened song shows the setting. Test backlog.cap_0162.ac04_phase_step_length_setting [fail: The voice moves every bar whatever the setting, or the setting is lost on reopen.]"

## Clarifications

### Session 2026-12-19

Autonomous run (lead brief: no blocking questions); each answer is the recommended default, recorded as a reversible decision.

- Q: From which bar are the step groups counted when the process plays only one section of a song? → A: From the first bar the process plays in that run (bar 0 of the part's span), as the offset is counted today; a section-local setting (`IN <section> { PARAM step_bars = L }`) applies to that section's run only.
- Q: What is the largest step length? → A: 16 bars; longer drifts are out of scope and refused with the range error.
- Q: Where does the person see the setting? → A: In the song text (`PARAM step_bars = L` on the track or section) and in the process's catalogue settings (name, range 1..16, default 2); no new screen is added.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Set how often the second voice moves (Priority: P1)

As a musician using the gradual phase shift process (two copies of a one-bar cell, the upper copy drifting against the lower one), I want to set the phase step length in whole bars, so the drift can be slow (one step every four bars) or fast (one step every bar).

**Why this priority**: This is the acceptance. A voice that moves at a fixed rate whatever the setting is the named failure.

**Independent Test**: The process is run with step lengths 1, 2, 3 and 4 over 16 bars: the second voice's offset changes exactly at the bars that start a new step, and stays the same inside a step.

**Acceptance Scenarios**:

1. **Given** the phasing process with a step length of L bars, **When** the part is generated, **Then** the second voice's offset against the first voice is the same within each group of L bars and moves by exactly one slot from one group to the next (wrapping after a full cycle).
2. **Given** a step length of L bars, **When** the part is generated, **Then** the last bar of each group is the drift bar (the second voice gains one slot across it) and the other bars of the group are locked; with L = 1 every bar is a drift bar.
3. **Given** no step length setting, **When** the part is generated, **Then** the notes are exactly those the process produces today (one step every two bars).

---

### User Story 2 - The setting survives save and reopen (Priority: P1)

As a musician I want a song that sets the step length to show the same setting when I reopen it, and to generate the same part again.

**Why this priority**: Part of the acceptance; a setting lost on reopen is the named failure.

**Independent Test**: A song text declaring the phasing process with step length 3 is parsed, written back out (as saving does) and parsed again: the setting is still 3, and the part generated from the reopened song is identical to the part generated before saving.

**Acceptance Scenarios**:

1. **Given** a song that declares the phasing process with step length L, **When** it is saved and reopened, **Then** the reopened song shows step length L.
2. **Given** the reopened song, **When** the part is generated with the same seed, **Then** its notes are identical to those generated before saving.

### Edge Cases

- A step length outside 1..16 bars, or a fractional one, is refused with the existing parameter range or whole-number error, naming the setting.
- A step length longer than the part: the second voice never moves; the part stays locked except for the drift in the group's last bar if the part reaches it.
- Other processes (additive, subtractive, rhythmic permutation, register accumulation) do not offer the setting and are unchanged.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The gradual phase shift process offers a setting `step_bars`, a whole number of bars from 1 to 16, default 2.
- **FR-002**: For bar b of the part (counted from 0 at the first bar of the run) and N slots per bar, the second voice's offset is (b divided by step_bars, rounded down) modulo N.
- **FR-003**: Bar b is a drift bar (the second voice plays N + 1 evenly spaced notes) when b modulo step_bars equals step_bars - 1; otherwise it is locked (N notes on the slots).
- **FR-004**: With the default step length the generated notes are identical to today's output for every seed (byte-identical MIDI).
- **FR-005**: A song that sets `step_bars` keeps the setting when it is written out and read back, and the setting is shown in the song text and in the process's listed settings.
- **FR-006**: Invalid values are refused through the existing parameter checks (range and whole number), naming `step_bars`.

### Key Entities

- **Phase step length** (`step_bars`): bars per offset step of the second voice.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: For step lengths 1..4 over 16 bars, 100% of offset changes happen exactly at group starts and none inside a group.
- **SC-002**: A song with step length 3 reopens with step length 3 and regenerates identical notes.
- **SC-003**: With no setting, the output for seeds 1..20 is identical to the output before this feature.
- **SC-004**: The test `backlog.cap_0162.ac04_phase_step_length_setting` passes.

## Assumptions

- "Phasing process" is the existing gradual phase shift process; "the second voice" is its upper copy.
- "Reopened song" is the song text (as saved and reopened in the studio, CLI or MCP), where generator settings are stored; no new storage is added.
- The catalogue lists the new setting with its range and default; counts of strategies do not change.
