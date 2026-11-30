# Feature Specification: MG-120 Extension SDK

**Feature Branch**: `main` (spec directory `120-mg-120-extension-sdk`)

**Created**: 2026-11-29

**Status**: Draft

**Input**: User description: "MG-120 Extension SDK: Define versioned Qt plugin interface or isolated worker API, sample plugin, discovery and capability manifests. Acceptance: ABI/version mismatch safely refused; no arbitrary plugin auto-load."

## Clarifications

### Session 2026-11-29

Autonomous run: answers are documented reversible defaults chosen under the owner's standing
instruction, not owner approvals.

- Q: Plugin loading model? → A: Out-of-process only: extensions are executables speaking worker protocol 1; discovery reads manifests and never executes; enable is explicit.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Extension SDK (Priority: P1)

A versioned manifest and process protocol let third parties add generators without loading code into the studio.

**Why this priority**: Studio/CLI workflow requirement.

**Independent Test**: test_extensions: 5 manifests discovered; API mismatch, path escape, missing license and broken JSON refused; nothing enabled by default; sample extension generates 8 validated notes.

**Acceptance Scenarios**:

1. **Given** apiVersion 2, **When** enable attempted, **Then** refused with an API message

### Edge Cases

- Invalid input is rejected with a visible message and leaves the document unchanged.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Discovery MUST NOT execute code.
- **FR-002**: API/version mismatches MUST be refused.
- **FR-003**: Executables MUST live inside the extension folder.
- **FR-004**: Extensions MUST be enabled explicitly.
- **FR-005**: Returned notes MUST be validated.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: All negative manifests refused.

## Assumptions

- Automated QtTest runs on the offscreen platform; human usability checks are reported separately.
