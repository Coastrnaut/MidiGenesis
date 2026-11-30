# Feature Specification: MG-106 Reproducibility manifest

**Feature Branch**: `main` (spec directory `106-mg-106-reproducibility-manifest`)

**Created**: 2026-11-29

**Status**: Draft

**Input**: User description: "MG-106 Reproducibility manifest: Record exact engine/model/version/seed/config, dependencies, score weights and lineage. Acceptance: Reproduce deterministic outputs; label neural nondeterminism and missing assets."

## Clarifications

### Session 2026-11-29

Autonomous run: answers are documented reversible defaults chosen under the owner's standing
instruction, not owner approvals.

- Q: Neural engines? → A: Labelled nondeterministic; exact reproduction is not expected and is not claimed.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Reproducibility manifest (Priority: P1)

Exact engine/version/seed/config, dependencies, score weights and lineage are recorded; deterministic outputs reproduce.

**Why this priority**: Production export/preview requirement.

**Independent Test**: Manifest re-composes to identical canonical MIDI; wrong hash detected; neural engines labelled nondeterministic.

**Acceptance Scenarios**:

1. **Given** the recorded request, **When** re-composed, **Then** identical SHA-256

### Edge Cases

- Write failures never leave partial results in place of earlier valid output.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Manifests MUST record request, engines, catalog hash and environment.
- **FR-002**: Deterministic outputs MUST reproduce exactly.
- **FR-003**: Nondeterminism and missing assets MUST be labelled.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: Identical reproduction.

## Assumptions

- Real devices and DAWs are verified separately; automated tests do not claim them.
