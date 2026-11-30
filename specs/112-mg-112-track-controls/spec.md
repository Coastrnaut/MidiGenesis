# Feature Specification: MG-112 Track controls

**Feature Branch**: `main` (spec directory `112-mg-112-track-controls`)

**Created**: 2026-11-29

**Status**: Draft

**Input**: User description: "MG-112 Track controls: Implement mute/solo, program, channel, range, lock and role. Acceptance: Playback and regeneration obey lock and mute semantics."

## Clarifications

### Session 2026-11-29

Autonomous run: answers are documented reversible defaults chosen under the owner's standing
instruction, not owner approvals.

- Q: Mute vs lock? → A: Mute affects playback/render only; lock prevents regeneration and editing; solo overrides mute in playback.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Track controls (Priority: P1)

Per-track mute, solo, lock, volume and instrument controls with clear semantics.

**Why this priority**: Studio/CLI workflow requirement.

**Independent Test**: trackControlsAndRegeneration + test_edit: muted tracks silent in render; locked tracks unchanged by regeneration.

**Acceptance Scenarios**:

1. **Given** a locked bass, **When** the song regenerates, **Then** bass events are identical

### Edge Cases

- Invalid input is rejected with a visible message and leaves the document unchanged.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Mute/solo MUST affect playback only.
- **FR-002**: Lock MUST exclude a track from regeneration and editing.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: Lock and mute verified.

## Assumptions

- Automated QtTest runs on the offscreen platform; human usability checks are reported separately.
