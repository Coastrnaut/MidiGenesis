# Feature Specification: MG-004 CMake presets

**Feature Branch**: `main` (spec directory `004-mg-004-cmake-presets`)

**Created**: 2026-11-29

**Status**: Draft

**Input**: User description: "MG-004 CMake presets: Provide native configure/build/test/install presets and reproducible compiler flags. Acceptance: Debug/Release CTest and install succeed using documented preset commands."

## Clarifications

### Session 2026-11-29

Autonomous run: answers are documented reversible defaults chosen under the owner's standing
instruction, not owner approvals.

- Q: What does 'reproducible compiler flags' require? → A: Deterministic objects/libraries/executables (/Brepro on compiler, librarian and linker) and identical hashes across two clean rebuilds in the same tree.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Documented preset commands work end to end (Priority: P1)

Contributors configure, build, test and install Debug and Release with documented preset commands only.

**Why this priority**: Presets are the build contract.

**Independent Test**: Run each documented preset command; all exit 0 and install produces binaries plus license.

**Acceptance Scenarios**:

1. **Given** a clean tree, **When** configure, build, test and install presets run, **Then** all succeed

### User Story 2 - Builds are reproducible (Priority: P2)

Two clean Release rebuilds produce byte-identical core library and CLI.

**Why this priority**: Reproducibility underpins evidence and supply-chain review.

**Independent Test**: Run the reproducibility check script.

**Acceptance Scenarios**:

1. **Given** two clean rebuilds, **When** binaries are hashed, **Then** hashes are identical

### Edge Cases

- Different build directories embed different paths: reproducibility is defined for the same tree.
- Debug PDBs are excluded from byte comparison.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Configure, build, test and install presets MUST exist for Debug and Release.
- **FR-002**: Test presets MUST fail when no tests are found.
- **FR-003**: Compiler, librarian and linker MUST run in deterministic mode.
- **FR-004**: A reproducibility check MUST compare SHA-256 of the core library and CLI across two clean Release rebuilds.
- **FR-005**: Install MUST include executables, the UI toolkit runtime and the license.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: Debug and Release CTest 100% pass via presets.
- **SC-002**: Install exits 0 and contains LICENSE.
- **SC-003**: Reproducibility check reports IDENTICAL for 2/2 artifacts.

## Assumptions

- Reproducibility verified on one host; cross-host reproducibility is out of scope.
