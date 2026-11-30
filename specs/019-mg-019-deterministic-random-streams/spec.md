# Feature Specification: MG-019 Deterministic random streams

**Feature Branch**: `main` (spec directory `019-mg-019-deterministic-random-streams`)

**Created**: 2026-11-29

**Status**: Draft

**Input**: User description: "MG-019 Deterministic random streams: Specify seeded RNG, per-engine substreams and stable iteration/tie-break rules. Acceptance: Identical deterministic seed/config/version yields identical canonical MIDI across repeat runs."

## Clarifications

### Session 2026-11-29

Autonomous run: answers are documented reversible defaults chosen under the owner's standing
instruction, not owner approvals.

- Q: Which generator algorithm? → A: xoshiro256** seeded by SplitMix64; all sampling implemented in-house (std distributions are implementation-defined).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Same seed, same music (Priority: P1)

Identical seed, configuration and version produce byte-identical canonical MIDI; named substreams isolate engines.

**Why this priority**: Reproducibility is constitutional.

**Independent Test**: Reference values from an independent Python oracle; canonical MIDI repeat test.

**Acceptance Scenarios**:

1. **Given** seed 0, **When** first value drawn, **Then** it equals the oracle value 0x99ec5f36cb75f2b4
2. **Given** the same seed twice, **When** a composition is rendered to MIDI, **Then** bytes are identical; a different seed differs

### Edge Cases

- Draws on a parent stream must not change substreams.
- below(0) is an error.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The RNG MUST be platform-independent and match an independent oracle.
- **FR-002**: Substreams MUST derive from seed and stable name only.
- **FR-003**: Uniform, range, gaussian, weighted and shuffle MUST be deterministic.
- **FR-004**: Identical seed/config MUST yield byte-identical canonical MIDI.
- **FR-005**: Tie-breaks in sorting MUST be stable (start, pitch, id).

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: Oracle match for 3 values.
- **SC-002**: Repeat MIDI identical.
- **SC-003**: Uniform range counts within ±6% over 60k draws.

## Assumptions

- Python oracle is a development test tool only.
