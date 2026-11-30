# Feature Specification: MG-131 Audiovisual production

**Feature Branch**: `main` (spec directory `131-mg-131-audiovisual-production`)

**Created**: 2026-11-29

**Status**: Draft

**Input**: User description: "MG-131 Audiovisual production: Provide optional local export workflow for generated MIDI, WAV and synchronized procedural visual metadata, research fractal animation bridge. Acceptance: Reference timestamp alignment and output manifest; no unverified video codec or integration claims."

## Clarifications

### Session 2026-11-29

Autonomous run: answers are documented reversible defaults chosen under the owner's standing
instruction, not owner approvals.

- Q: Video? → A: No video is encoded; the manifest records video.encoded=false. The fractal-animation bridge is a design note.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Audiovisual production (Priority: P1)

MIDI, WAV and visual events are exported atomically with an av_manifest containing hashes and a timestamp alignment report.

**Why this priority**: Release-readiness requirement.

**Independent Test**: test_visual aligned export (first onset within 1 sample, 44.1 and 48 kHz delayed onset) + oracle.visual_av/_delayed reading the WAV independently.

**Acceptance Scenarios**:

1. **Given** a song whose first note is delayed, **When** exported at 48 kHz, **Then** the first non-silent sample matches the declared index

### Edge Cases

- Failures report a typed error and never leave partial output in place of earlier valid output.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Exports MUST be atomic with a SHA-256 manifest.
- **FR-002**: Alignment MUST be reported per section and first onset.
- **FR-003**: No codec or integration claims.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: Alignment within 1 sample.

## Assumptions

- Measurements and checks run on the reference Windows 11 x64 host; other environments are reported as not tested.
