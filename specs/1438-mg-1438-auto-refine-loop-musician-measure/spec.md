# Feature Specification: Inspect one section of the energy curve with its values and denominators (MG-1438)

**Feature Branch**: `feat/g-brief-critique`

**Created**: 2026-12-20

**Status**: Draft

**Input**: User description: "MG-1438 auto refine loop, musician: measure. AC-1: inspect energy section: section values and denominator shown. Test backlog.cap_0125.ac01_inspect_energy_section [fail: planted energy-curve-screen where the inspect energy section step is skipped, so "section values and denominator shown" does not hold]." Source CAP-0125 (CX013-0008).

## Clarifications

### Session 2026-12-20

Autonomous run: each answer is a documented default.

- Q: Is the inspection also offered on the command line? → A: No; the AC names the energy-curve screen. The inspection is a core function (tested by the named test) and is shown in the studio panel; a CLI surface is not added.
- Q: Is the raw scale value shown with the formula or as a bare number? → A: With the formula in words ("onsets per quarter note x mean velocity / 127"), so the denominator is readable without documentation.
- Q: Which bar numbering does the inspection use? → A: 1-based bar numbers, as the existing curve text uses.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Inspect the energy of one section (Priority: P1)

A musician refining a song looks at the energy curve and sees "chorus: target 0.80, measured 0.55, 0.25 below target". They cannot tell which bars pulled the mean down, how many bars the mean was taken over (bars with no notes are left out), or what "1.00" means (measured energy is relative to the busiest bar of the song). After this feature, inspecting a section shows its measured value in every bar, the mean with its denominator ("over 6 of 8 bars; bars 11 and 12 have no material"), and the scale denominator: the busiest bar of the song and its raw value (onsets per quarter times mean velocity over 127), which is what 1.00 stands for.

**Independent Test**: On a planted song whose bars have known onsets and velocities, the inspection of each section lists the expected per-bar values, the expected "n of m bars" and the expected busiest bar and raw value.

**Acceptance Scenarios**:

1. **Given** a planted song of two 4-bar sections where bar 6 is the busiest (raw 2.00) and bar 3 is empty, **When** the musician inspects section 1, **Then** the inspection lists bars 1-4 with their measured values (bar 3 "no material"), the mean over 3 of 4 bars and the scale "relative to bar 6, raw 2.00".
2. **Given** the energy curve panel in the studio, **When** the musician selects a section, **Then** the panel shows the same inspection text for that section next to the target editor.
3. **Given** a section whose bars all have no material, **When** it is inspected, **Then** the inspection says the mean is not measured (0 of N bars) and lists every bar as "no material".
4. **Given** a song with no notes at all, **When** a section is inspected, **Then** the scale denominator is reported as undefined (no busiest bar), never as a number.

### Edge Cases

- A section index that does not exist is refused with the existing `energy.bad_section` error.
- Bars where sections overlap are listed in each covering section's inspection and marked as overlapping.
- A section that extends past the last bar with notes lists those bars as "no material".
- The inspection reads only; it changes no target, note or metric value.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The system MUST offer an inspection of one section of the energy curve that lists, for every bar of the section in order, the bar number (1-based) and its measured energy (two decimals) or "no material".
- **FR-002**: The inspection MUST show the section's target and measured mean together with the mean's denominator: the number of bars with material and the number of bars in the section.
- **FR-003**: The inspection MUST show the scale denominator: the bar number of the busiest bar of the song and its raw value (onsets per quarter note times mean velocity over 127, two decimals), stating that measured values are this raw value's fraction; when the song has no material the denominator is reported as undefined.
- **FR-004**: The studio's energy curve panel MUST show the inspection of the selected section as text a screen reader can read (no colour-only cue) and update it when the selection or the song changes.
- **FR-005**: The inspection MUST not change the song, the targets or any measured value; existing curve text and section descriptions stay unchanged.
- **FR-006**: The test `backlog.cap_0125.ac01_inspect_energy_section` MUST check the per-bar values, the mean denominator and the scale denominator on a planted song, and fail when the inspection is missing any of them.

### Key Entities

- **Section inspection**: section label and index, bars (start, count), target, measured mean, bars with material, per-bar rows (bar, measured or none, overlap), scale bar and scale raw value (or undefined).

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: On the planted song, 100% of the section's bars appear in the inspection with values equal to the expected ones (to two decimals) (AC-1).
- **SC-002**: The inspection names the mean's denominator ("n of m bars") and the scale denominator (busiest bar and raw value) for every section of the planted song (AC-1).
- **SC-003**: The existing energy curve check passes unchanged.

## Assumptions

- "Denominator" in the AC covers both divisions behind a section value: the bars the mean is taken over and the busiest-bar scale the per-bar values are divided by.
- The ledger names the artifact "auto refine loop"; the energy curve is the measurement a musician reads while refining a song, and the inspection is added there (core and studio panel). The autonomous loop itself is unchanged.
- The raw value formula is the existing MG-276 energy measurement; this feature only exposes it.
