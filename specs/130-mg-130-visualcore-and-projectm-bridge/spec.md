# Feature Specification: MG-130 VisualCore and projectM bridge

**Feature Branch**: `main` (spec directory `130-mg-130-visualcore-and-projectm-bridge`)

**Created**: 2026-11-29

**Status**: Draft

**Input**: User description: "MG-130 VisualCore and projectM bridge: Export MIDI-derived onset/tempo/energy event metadata and optional local audio preview integration; no mandatory external repo dependency. Acceptance: Versioned interchange fixture consumed by sample adapter; real VisualCore/projectM integration marked separately."

## Clarifications

### Session 2026-11-29

Autonomous run: answers are documented reversible defaults chosen under the owner's standing
instruction, not owner approvals.

- Q: Which visualizers are integrated? → A: None are installed; the versioned interchange and a stdlib sample adapter are delivered, real VisualCore/projectM integration is marked not performed.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - VisualCore and projectM bridge (Priority: P1)

MIDI-derived tempo, beats, sections, onsets and per-beat energy are exported as a versioned JSON interchange consumed by a sample adapter.

**Why this priority**: Release-readiness requirement.

**Independent Test**: test_visual (7 functions) + oracle.visual_fixture: TimeMap-exact times, fixture regeneration match, version/malformed refusal, energy range.

**Acceptance Scenarios**:

1. **Given** version 2 interchange, **When** consumed, **Then** refused with visual.unsupported_version

### Edge Cases

- Failures report a typed error and never leave partial output in place of earlier valid output.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The interchange MUST be versioned and validated.
- **FR-002**: Times MUST derive from the tempo map.
- **FR-003**: Real integrations MUST be marked separately.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: Adapter accepts v1, refuses others.

## Assumptions

- Measurements and checks run on the reference Windows 11 x64 host; other environments are reported as not tested.
