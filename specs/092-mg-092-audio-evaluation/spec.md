# Feature Specification: MG-092 Audio evaluation

**Feature Branch**: `main` (spec directory `092-mg-092-audio-evaluation`)

**Created**: 2026-11-29

**Status**: Draft

**Input**: User description: "MG-092 Audio evaluation: Render candidates with same approved instrument set; extract basic onset, loudness and clipping descriptors. Acceptance: Repeatable renderer tests and comparison metadata; no audio quality claim from metrics alone."

## Clarifications

### Session 2026-11-29

Autonomous run: answers are documented reversible defaults chosen under the owner's standing
instruction, not owner approvals.

- Q: Which sounds? → A: One original oscillator instrument set (midigenesis-osc-v1) for every candidate; no samples or SoundFonts.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Audio evaluation (Priority: P1)

Candidates render with the same approved instrument set; onset, loudness, peak and clipping descriptors are extracted.

**Why this priority**: Evaluation/evolution requirement of the AutoCreator ledger.

**Independent Test**: Repeatable render; onsets within 30 ms of score times; clipping detected without limiter only; bounds and mute.

**Acceptance Scenarios**:

1. **Given** 8 half notes at 120 BPM, **When** rendered, **Then** 8 onsets at 1 s spacing

### Edge Cases

- Insufficient material yields unknown/typed results, never silent zeros.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Renders MUST be repeatable with deterministic timing.
- **FR-002**: Descriptors MUST include onsets, loudness, peak and clipping.
- **FR-003**: No audio-quality claim from metrics alone.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 4 audio checks pass.

## Assumptions

- Metric values are heuristics in [0,1]; genre-appropriate dissonance, repetition and irregularity are allowed via weights.
