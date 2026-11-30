# Feature Specification: MG-125 Security and privacy

**Feature Branch**: `main` (spec directory `125-mg-125-security-and-privacy`)

**Created**: 2026-11-29

**Status**: Draft

**Input**: User description: "MG-125 Security and privacy: Audit untrusted MIDI/JSON/plugin input, local endpoints, logs, secrets and file permissions. Acceptance: Fuzz and negative tests; no telemetry/network by default except explicit local model use."

## Clarifications

### Session 2026-11-29

Autonomous run: answers are documented reversible defaults chosen under the owner's standing
instruction, not owner approvals.

- Q: Fuzzing approach? → A: Deterministic mutation fuzzing (fixed seeds, 3000 mutants per parser) as a regression test; coverage-guided fuzzing is documented as future work.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Security and privacy (Priority: P1)

Every untrusted-input parser is fuzzed; network, telemetry and download defaults are documented and tested.

**Why this priority**: Release-readiness requirement.

**Independent Test**: test_security: project JSON/file, request (+composeSong), plan JSON/text, phrase (range-checked), SoundFont manifest, depth/byte limits; docs/security.md maps inputs to tests.

**Acceptance Scenarios**:

1. **Given** a mutated project file, **When** loaded, **Then** a typed error, never a crash

### Edge Cases

- Failures report a typed error and never leave partial output in place of earlier valid output.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Parsers MUST NOT crash or hang on malformed input.
- **FR-002**: Accepted LLM notes MUST stay in range.
- **FR-003**: No network or telemetry by default.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 3000 mutants per parser without failure.

## Assumptions

- Measurements and checks run on the reference Windows 11 x64 host; other environments are reported as not tested.
