# Feature Specification: MG-3023 Section energy preview (layer entry, exit and controller motion per section)

**Feature Branch**: `feat/spec-ahead-10` (spec directory `3023-mg-3023-cap-arrangement-structure-section-energy-preview-eng`)

**Created**: 2026-12-22

**Status**: Draft

**Input**: User description: "MG-3023: section energy preview lists, per section, layer entry, layer exit and controller motion; planted run where it does not must be rejected."

## Clarifications

### Session 2026-12-22

Autonomous run: each answer is a documented, reversible default chosen by the agent, not an owner approval.

- Q: Where do the target and measured energy in each row come from? → A: From the MG-441 energy curve (section target and measured mean), so the preview and the curve always agree.
- Q: Are parts named by track name or by role? → A: By track name, with the role in brackets ("Pad 1 (pad)"); an unnamed track uses its role name.
- Q: How is a person offered the preview? → A: As a Qt-free view with a text form, read by the check program now and by the studio panel later (GUI split); no CLI or MCP surface in this feature.
- Q: Which controller events count? → A: Control changes and pitch bend count as motion; program changes are listed separately as changes; channel and poly pressure are ignored.

### Session 2026-12-27

Repair of the outside reader's finding (gate 9, requirements-read.md), no question asked, no requirement changed.

- Q: What happens in User Story 1 scenarios 2, 3 and 4 before the result is read? → A: The preview is built, as in scenario 1.

## User Scenarios & Testing *(mandatory)*

The MG-441 energy curve shows, per section, the planned target and the measured energy. A producer previewing a
section cannot see what makes its energy change: which parts come in, which drop out, and which controllers (volume,
expression, filter, sustain) move inside it.

### User Story 1 - See what changes in each section (Priority: P1)

A producer opens the section energy preview and sees, for each section, the parts that enter, the parts that leave and
the controllers that move (controller, start value, end value, direction), next to the target and measured energy.

**Why this priority**: the ledger's only acceptance criterion.

**Independent Test**: a planted song with intro (drums), verse (+bass), chorus (+pad, a volume ramp 70 to 110 on the
pad), outro (-bass, -pad). The preview rows show exactly those entries, exits and the pad's volume motion "up 70 -> 110"
in the chorus.

**Acceptance Scenarios**:

1. **Given** the planted song, **When** the preview is built, **Then** each section row lists its entering parts, exiting parts and controller motions in that order.
2. **Given** a section where nothing enters, leaves or moves, **When** the preview is built, **Then** its row says "no change" for each list.
3. **Given** a controller that only holds one value in a section, **When** the preview is built, **Then** it is not listed as motion.
4. **Given** the existing energy curve text, **When** the preview is built, **Then** it is unchanged; the preview is a separate read-only view.

### Edge Cases

- First section: every part sounding in it counts as entering (as the section texture trace does).
- Song without declared sections: the preview says so and lists no rows.
- A controller event exactly on a section boundary belongs to the section that starts there.
- Pitch bend is listed with its signed range; program changes are listed as "program N -> M", not as motion.
- Drum tracks are parts like any other.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The preview MUST list per declared section, in song order: label, start bar, bars, target energy, measured energy (or unknown), parts entering, parts leaving, controller motions.
- **FR-002**: A part enters a section when it sounds in it and did not in the previous section; it leaves when it sounded in the previous section and does not in this one (the MG-1467 rule for parts).
- **FR-003**: A controller motion is one (part, controller) pair with at least two different values inside the section, listed with first value, last value, lowest, highest and direction: up when the values never fall and the last is above the first, down for the reverse, else both.
- **FR-004**: The preview is read-only and opt-in; the energy curve, its text, stored songs and projects are unchanged.
- **FR-005**: No metric value, definition or registry row changes; no CHART input changes.

### Key Entities

- **Preview row**: section label, start bar, bars, target, measured, entering parts, leaving parts, controller motions.
- **Controller motion**: part name, controller (number and name), first, last, lowest, highest, direction.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: The planted song's four rows match the planted entries, exits and the single chorus volume motion exactly (backlog.mg_3023.ac01_preview_layers_controllers).
- **SC-002**: A planted run that drops the controller motions (or the exits) is rejected by the test (backlog.mg_3023.ac01_planted).
- **SC-003**: The preview of a 200-bar, 16-track song, its energy curve included, is built in under 100 ms (backlog.mg_3023.sc003_timing, run alone and outside the gate).

## Assumptions

- "Layer" means a part (track) of the song, as in the section texture trace's part trajectories.
- Controller names follow the General MIDI controller names already used by the project (number shown when unnamed).

## Notes

- **GUI split (studio window slot)**: showing the preview in the energy curve panel of the studio (src/gui) is split MG-4729 (reserved, studio window slot); this feature delivers the Qt-free view and its text.
