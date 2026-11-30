# Feature Specification: MG-098 FluidSynth integration

**Feature Branch**: `main` (spec directory `098-mg-098-fluidsynth-integration`)

**Created**: 2026-11-29

**Status**: Draft

**Input**: User description: "MG-098 FluidSynth integration: Evaluate license-compatible optional FluidSynth backend and separately licensed SoundFonts. Acceptance: Approved soundfont manifest, missing asset fallback and clean deploy audit."

## Clarifications

### Session 2026-11-29

Autonomous run: answers are documented reversible defaults chosen under the owner's standing
instruction, not owner approvals.

- Q: Is FluidSynth integrated? → A: No: LGPL-2.1+ library not installed or approved; no SoundFont approved; the gate falls back to the oscillator.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - FluidSynth evaluation and SoundFont gate (Priority: P1)

SoundFonts require approved manifest entries; missing assets fall back to the original synth; nothing is bundled.

**Why this priority**: Production export/preview requirement.

**Independent Test**: Empty shipped manifest; unapproved entry falls back; approved entry without license/approver refused.

**Acceptance Scenarios**:

1. **Given** no approved SoundFont, **When** backend chosen, **Then** oscillator with reason

### Edge Cases

- Write failures never leave partial results in place of earlier valid output.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: SoundFonts MUST be approved in a manifest before use.
- **FR-002**: Missing assets MUST fall back.
- **FR-003**: Deploy MUST contain no SoundFont.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: Gate verified.

## Assumptions

- Real devices and DAWs are verified separately; automated tests do not claim them.
