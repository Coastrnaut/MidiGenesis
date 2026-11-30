# Feature Specification: MG-009 Architecture contracts

**Feature Branch**: `main` (spec directory `009-mg-009-architecture-contracts`)

**Created**: 2026-11-29

**Status**: Draft

**Input**: User description: "MG-009 Architecture contracts: Define core, generators, analysis, AI, audio, persistence, GUI, extensions, CLI boundaries. Acceptance: Core links without GUI or model runtime and contract tests enforce dependency directions."

## Clarifications

### Session 2026-11-29

Autonomous run: answers are documented reversible defaults chosen under the owner's standing
instruction, not owner approvals.

- Q: How are boundaries enforced? → A: Configure-time link check, include hygiene test and the Qt-free core preset.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Core stays independent (Priority: P1)

The composition core links without the UI toolkit or model runtime and violations fail automatically.

**Why this priority**: Offline core and reuse depend on it.

**Independent Test**: Core-only preset builds and tests; hygiene test rejects a Qt include in core; configure rejects forbidden links.

**Acceptance Scenarios**:

1. **Given** core-only configuration, **When** it builds, **Then** core tests pass with no toolkit in the cache
2. **Given** a core file including a toolkit header, **When** tests run, **Then** the hygiene test fails

### Edge Cases

- Tests may link any module.
- Optional workers run out of process.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Module boundaries MUST be documented for core, generators, analysis, AI, audio, persistence, GUI, extensions and CLI.
- **FR-002**: Configure MUST fail if the core links toolkit/AI/audio libraries or the CLI links more than the core.
- **FR-003**: A test MUST fail on toolkit includes in core modules.
- **FR-004**: A core-only build configuration MUST build and pass core tests.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: Core-only build passes 100% of its tests.
- **SC-002**: Injected violation detected (negative test).
- **SC-003**: Boundary document lists all 9 module areas.

## Assumptions

- Persistence of the library DB (SQLite) lives in the Qt service layer; core persistence is file-based.
