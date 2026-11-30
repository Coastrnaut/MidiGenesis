# Feature Specification: MG-104 DAW compatibility

**Feature Branch**: `main` (spec directory `104-mg-104-daw-compatibility`)

**Created**: 2026-11-29

**Status**: Draft

**Input**: User description: "MG-104 DAW compatibility: Test FL Studio, Ableton Live, Logic Pro, Cubase and REAPER import where installed; document manual platform checks. Acceptance: Automated independent parser plus actual DAW results only when observed; unavailable apps pending."

## Clarifications

### Session 2026-11-29

Autonomous run: answers are documented reversible defaults chosen under the owner's standing
instruction, not owner approvals.

- Q: Which DAWs were tested? → A: None installed on the reference host (only the Ableton USB audio driver); results stay pending until observed by a person.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - DAW compatibility (Priority: P1)

An automated independent parser checks every bundle; actual DAW results are recorded only when observed.

**Why this priority**: Production export/preview requirement.

**Independent Test**: oracle.export_bundle passes; docs/guides/daw-compatibility.md documents the manual procedure; real sub-gate blocked.

**Acceptance Scenarios**:

1. **Given** no DAW installed, **When** status reported, **Then** pending, never claimed

### Edge Cases

- Write failures never leave partial results in place of earlier valid output.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Automated independent parsing MUST run on exports.
- **FR-002**: DAW results MUST only be recorded when observed.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: Oracle passes.

## Assumptions

- Real devices and DAWs are verified separately; automated tests do not claim them.
