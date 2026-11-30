# Feature Specification: MG-133 License release audit

**Feature Branch**: `main` (spec directory `133-mg-133-license-release-audit`)

**Created**: 2026-11-29

**Status**: Draft

**Input**: User description: "MG-133 License release audit: Review actual source, dependencies, Qt LGPL/commercial obligations, model weights, datasets, SoundFonts and notices. Acceptance: SBOM and review register; hold distribution of unresolved components."

## Clarifications

### Session 2026-11-29

Autonomous run: answers are documented reversible defaults chosen under the owner's standing
instruction, not owner approvals.

- Q: What blocks distribution? → A: Anything unmapped in the SBOM; after fixes the package has 0 unresolved files, but corresponding-source mechanism and VC++ terms remain owner actions (release hold).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - License release audit (Priority: P1)

An SPDX 2.3 SBOM of source and package, a review register and owner actions.

**Why this priority**: Release-readiness requirement.

**Independent Test**: governance.sbom (8 cases, red first); package SBOM 0 unresolved after excluding opengl32sw/D3Dcompiler/unused SQL drivers and shipping license texts.

**Acceptance Scenarios**:

1. **Given** an unknown DLL in the package, **When** SBOM generated, **Then** exit 1 with HOLD DISTRIBUTION

### Edge Cases

- Failures report a typed error and never leave partial output in place of earlier valid output.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Every shipped file MUST map to a license or hold distribution.
- **FR-002**: The register MUST state that it records license facts only and is not legal advice.
- **FR-003**: Owner actions MUST be listed.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 0 unresolved files.

## Assumptions

- Measurements and checks run on the reference Windows 11 x64 host; other environments are reported as not tested.
