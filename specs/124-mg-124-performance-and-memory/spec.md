# Feature Specification: MG-124 Performance and memory

**Feature Branch**: `main` (spec directory `124-mg-124-performance-and-memory`)

**Created**: 2026-11-29

**Status**: Draft

**Input**: User description: "MG-124 Performance and memory: Profile event generation, scoring, GUI drawing and large batches; set measured budgets. Acceptance: Publish p50/p95 and memory with machine configuration; no invented results."

## Clarifications

### Session 2026-11-29

Autonomous run: answers are documented reversible defaults chosen under the owner's standing
instruction, not owner approvals.

- Q: What is measured? → A: Per-stage wall time (compose, analysis, WAV render, bundle export, MIDI re-read) p50/p95/max over 30 runs and process working set, with machine configuration and concurrent load disclosed.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Performance and memory (Priority: P1)

Published performance figures come only from measured runs with raw JSON evidence.

**Why this priority**: Release-readiness requirement.

**Independent Test**: bench_tool pipeline 30 produced .autonomy/evidence/MG-124/pipeline-release.json; docs/performance.md quotes it verbatim.

**Acceptance Scenarios**:

1. **Given** a benchmark run under concurrent load, **When** published, **Then** the load is disclosed and p50 is used as representative

### Edge Cases

- Failures report a typed error and never leave partial output in place of earlier valid output.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Numbers MUST come from recorded runs.
- **FR-002**: Machine configuration MUST be stated.
- **FR-003**: Unmeasured areas (model inference, other hardware) MUST be listed.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: Every number in docs/performance.md traces to evidence.

## Assumptions

- Measurements and checks run on the reference Windows 11 x64 host; other environments are reported as not tested.
