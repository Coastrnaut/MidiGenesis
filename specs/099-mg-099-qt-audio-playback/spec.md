# Feature Specification: MG-099 Qt audio playback

**Feature Branch**: `main` (spec directory `099-mg-099-qt-audio-playback`)

**Created**: 2026-11-29

**Status**: Draft

**Input**: User description: "MG-099 Qt audio playback: Implement Qt Multimedia or approved native backend for preview, seek, stop and loop. Acceptance: Transport tests and real device smoke separate; no stuck notes on stop."

## Clarifications

### Session 2026-11-29

Autonomous run: answers are documented reversible defaults chosen under the owner's standing
instruction, not owner approvals.

- Q: Device test? → A: Transport logic is tested headless; a separate API-level smoke on the real default output is recorded as evidence (audibility unconfirmed).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Qt audio playback (Priority: P1)

Preview, seek, stop and loop over the rendered PCM through Qt Multimedia; stop leaves nothing sounding.

**Why this priority**: Production export/preview requirement.

**Independent Test**: Seek/loop/stop semantics; silence after stop; real smoke on 'Remote Audio' consumed 142404 bytes.

**Acceptance Scenarios**:

1. **Given** playback stopped, **When** source read, **Then** only silence

### Edge Cases

- Write failures never leave partial results in place of earlier valid output.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Transport MUST support play, pause, stop, seek and loop.
- **FR-002**: Stop MUST silence output immediately.
- **FR-003**: Device smoke MUST be reported separately.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: Transport verified.

## Assumptions

- Real devices and DAWs are verified separately; automated tests do not claim them.
