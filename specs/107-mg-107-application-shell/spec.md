# Feature Specification: MG-107 Application shell

**Feature Branch**: `main` (spec directory `107-mg-107-application-shell`)

**Created**: 2026-11-29

**Status**: Draft

**Input**: User description: "MG-107 Application shell: Build Qt Widgets MainWindow with docks, menus, settings, theme and accessible controls. Acceptance: QtTest verifies launch, action routing and save/restore layout."

## Clarifications

### Session 2026-11-29

Autonomous run: answers are documented reversible defaults chosen under the owner's standing
instruction, not owner approvals.

- Q: How is layout persisted? → A: QSettings in an isolated organization scope (QStandardPaths test mode in tests); geometry and dock state saved on close and restored on launch.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Application shell (Priority: P1)

The studio opens with menus, toolbar, docks and status bar; actions route to the document; layout survives restart.

**Why this priority**: Studio/CLI workflow requirement.

**Independent Test**: launchRoutingAndLayout: actions trigger document handlers; saved state restored; studio.startup --smoke-test exits 0.

**Acceptance Scenarios**:

1. **Given** a moved dock, **When** the studio restarts, **Then** the dock state is restored

### Edge Cases

- Invalid input is rejected with a visible message and leaves the document unchanged.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The shell MUST expose New/Open/Save/Export/Undo/Redo actions routed to the document.
- **FR-002**: Window geometry and dock state MUST persist across launches.
- **FR-003**: A --smoke-test mode MUST start and exit cleanly.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: Launch, routing and layout restore pass in QtTest.

## Assumptions

- Automated QtTest runs on the offscreen platform; human usability checks are reported separately.
