# Feature Specification: MG-123 Windows deployment

**Feature Branch**: `main` (spec directory `123-mg-123-windows-deployment`)

**Created**: 2026-11-29

**Status**: Draft

**Input**: User description: "MG-123 Windows deployment: Use windeployqt and CMake install/package; include required runtime/Qt plugins and third-party notices. Acceptance: Clean Windows VM launch without developer Qt path; package manifest verified."

## Clarifications

### Session 2026-11-29

Autonomous run: answers are documented reversible defaults chosen under the owner's standing
instruction, not owner approvals.

- Q: What counts as a clean machine? → A: A clean-PATH launch on the dev host (only the install bin and System32 on PATH, Qt variables removed) is automated; a run on a clean Windows VM is a separate owner-performed sub-gate.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Windows deployment (Priority: P1)

Install rules deploy the CLI, studio, Qt runtime (windeployqt), VC++ runtime, model manifests, sample extension and notices; CPack produces a ZIP; a checker verifies and launches the package.

**Why this priority**: Release-readiness requirement.

**Independent Test**: stage/package-check/cpack/zip-check gate steps: required files present, no SoundFonts/weights/PDBs/developer paths, SHA-256 manifest, CLI and studio exit 0 from the installed tree and the extracted ZIP.

**Acceptance Scenarios**:

1. **Given** an installed package, **When** launched with a PATH lacking Qt, **Then** the studio starts on the shipped windows platform plugin and exits 0

### Edge Cases

- Failures report a typed error and never leave partial output in place of earlier valid output.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The package MUST contain every runtime dependency.
- **FR-002**: The package MUST NOT contain SoundFonts, weights, PDBs or developer paths.
- **FR-003**: A SHA-256 package manifest MUST be produced.
- **FR-004**: The studio MUST provide audio preview (Play/Pause/Stop) using the shipped multimedia stack.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: Installed tree and ZIP pass the checker; clean-VM run pending.

## Assumptions

- Measurements and checks run on the reference Windows 11 x64 host; other environments are reported as not tested.
