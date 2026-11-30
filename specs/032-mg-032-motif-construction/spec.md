# Feature Specification: MG-032 Motif construction

**Feature Branch**: `main` (spec directory `032-mg-032-motif-construction`)

**Created**: 2026-11-29

**Status**: Draft

**Input**: User description: "MG-032 Motif construction: Create short rhythmic/pitch motifs with recognizable identifiers. Acceptance: Repeated seed gives identical motif and motif appears in designated sections."

## Clarifications

### Session 2026-11-29

Autonomous run: answers are documented reversible defaults chosen under the owner's standing
instruction, not owner approvals.

- Q: How is a motif identified? → A: ID = prefix + FNV-1a hash of degrees and durations (stable across runs).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Recognizable reusable motifs (Priority: P1)

Short rhythmic/pitch motifs have stable IDs, place into any key and tag notes with the motif ID.

**Why this priority**: Required building block of the composition pipeline.

**Independent Test**: Same seed → identical motif and ID; different seed → different ID; placed notes in scale and tagged.

**Acceptance Scenarios**:

1. **Given** seed 42 twice, **When** motifs are made, **Then** identical IDs and contents

### Edge Cases

- Motif placement clamps to MIDI range.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Motifs MUST be deterministic for a seed.
- **FR-002**: Motif IDs MUST be stable content hashes.
- **FR-003**: Placed notes MUST carry the motif ID for recurrence tracking.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: ID stable across 2 runs.
- **SC-002**: 100% placed notes tagged.

## Assumptions

- Default meter 4/4 at 480 PPQ in fixtures; generators use the time map for other meters.
