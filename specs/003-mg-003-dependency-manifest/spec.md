# Feature Specification: MG-003 Dependency manifest

**Feature Branch**: `main` (spec directory `003-mg-003-dependency-manifest`)

**Created**: 2026-11-29

**Status**: Draft

**Input**: User description: "MG-003 Dependency manifest: Establish vcpkg manifest or audited CMake packages, version pins and license inventory. Acceptance: Offline rebuild after explicit dependency acquisition; mismatched ABI refused."

## Clarifications

### Session 2026-11-29

Autonomous run: answers are documented reversible defaults chosen under the owner's standing
instruction, not owner approvals.

- Q: Should vcpkg manage dependencies? → A: No: Qt from the official installer is the only runtime dependency; the manifest records why (reversible).
- Q: What counts as 'offline rebuild'? → A: Configure+build+test with no network access required by any build script; verified by forbidding fetch commands.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Maintainer audits every dependency and license (Priority: P1)

A maintainer reads one machine-readable inventory listing each tool, runtime dependency, vendored algorithm and optional component with version pins, license and scope.

**Why this priority**: Release holds and notices depend on a complete inventory.

**Independent Test**: Inventory parses as JSON and lists every UI toolkit module the build references.

**Acceptance Scenarios**:

1. **Given** the inventory, **When** a reviewer looks up the UI toolkit, **Then** they find version, license, linking mode, ABI rule and release hold

### User Story 2 - Rebuild without network (Priority: P1)

After dependencies are installed explicitly, the project rebuilds with no network access; incompatible toolkit ABIs are refused.

**Why this priority**: Offline-first is constitutional.

**Independent Test**: Hygiene test forbids fetch commands; ABI tests refuse mismatches.

**Acceptance Scenarios**:

1. **Given** installed dependencies, **When** the project is rebuilt, **Then** no build step downloads anything
2. **Given** a mismatched toolkit ABI, **When** configuration runs, **Then** it is refused

### Edge Cases

- A contributor adds a fetch command: the hygiene test fails.
- Optional components (synth engine, sound banks, model weights) are listed as not bundled.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: A dependency inventory MUST list build tools, runtime dependencies, vendored code and optional components with minimum version, verified version, license and scope.
- **FR-002**: Build scripts MUST NOT download anything (no fetch/external-project/download commands).
- **FR-003**: Mismatched UI toolkit ABIs MUST be refused at configure time.
- **FR-004**: The inventory MUST state the toolkit linking mode and release hold for its notices.
- **FR-005**: Optional components MUST be marked not bundled until approved.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 100% of UI toolkit modules referenced by the build appear in the inventory.
- **SC-002**: 0 fetch commands in build scripts.
- **SC-003**: Offline rebuild of all targets succeeds from installed dependencies.

## Assumptions

- Qt is installed via the official installer before building.
- VC++ runtime redistribution follows Microsoft terms.
