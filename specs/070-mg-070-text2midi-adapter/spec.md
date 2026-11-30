# Feature Specification: MG-070 Text2midi adapter

**Feature Branch**: `main` (spec directory `070-mg-070-text2midi-adapter`)

**Created**: 2026-11-29

**Status**: Draft

**Input**: User description: "MG-070 Text2midi adapter: Research actual model API, license, training data terms and native inference feasibility; integrate only if approved. Acceptance: Mock contract passes; real model test recorded separately or explicit legal/tool blocker."

## Clarifications

### Session 2026-11-29

Autonomous run: answers are documented reversible defaults chosen under the owner's standing
instruction, not owner approvals.

- Q: Can the model be used now? → A: No: rights review not performed; adapter refuses unless manifest is owner-approved.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Text2midi adapter (gated) (Priority: P1)

A text-to-MIDI adapter exists behind the worker protocol; real integration is blocked until approval.

**Why this priority**: Optional AI layer requirement; must never compromise the offline core.

**Independent Test**: Adapter refuses with adapter.blocked; mock contract via test override; research notes list facts to verify.

**Acceptance Scenarios**:

1. **Given** unapproved manifest, **When** connect, **Then** adapter.blocked

### Edge Cases



## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The adapter MUST refuse without an approved manifest.
- **FR-002**: Mock contract tests MUST pass.
- **FR-003**: Real inference MUST be tracked as a separate blocked sub-gate.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: Blocked state verified.

## Assumptions

- Mocks verify protocol behaviour only; musical quality and real inference are not claimed.
