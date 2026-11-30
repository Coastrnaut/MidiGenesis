# Feature Specification: MG-103 Production bundle

**Feature Branch**: `main` (spec directory `103-mg-103-production-bundle`)

**Created**: 2026-11-29

**Status**: Draft

**Input**: User description: "MG-103 Production bundle: Export full_composition.mid, preview.wav, composition/chord/structure/settings/quality JSON, tracks, variations, score.musicxml. Acceptance: Manifest hashes and atomic export; partial failure does not overwrite project."

## Clarifications

### Session 2026-11-29

Autonomous run: answers are documented reversible defaults chosen under the owner's standing
instruction, not owner approvals.

- Q: Atomicity? → A: Bundle staged in <name>.partial and swapped in; the previous bundle is restored on failure.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Production bundle (Priority: P1)

full_composition.mid, preview.wav, composition/chord/structure/settings/quality JSON, tracks, variations and score.musicxml with SHA-256 manifest and atomic export.

**Why this priority**: Production export/preview requirement.

**Independent Test**: All files present; hashes verified in C++ and Python; simulated failure leaves the previous bundle; no partial directories remain.

**Acceptance Scenarios**:

1. **Given** a failure after chord_progression.json, **When** exporting over an existing bundle, **Then** old bundle unchanged

### Edge Cases

- Write failures never leave partial results in place of earlier valid output.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: All listed files MUST be produced with manifest hashes.
- **FR-002**: Partial failure MUST NOT overwrite the project's previous export.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: Atomic swap verified.

## Assumptions

- Real devices and DAWs are verified separately; automated tests do not claim them.
