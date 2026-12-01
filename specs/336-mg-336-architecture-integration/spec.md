# Feature Specification: MG-336 Architecture integration

**Feature Branch**: `worktree-agent-a54e08f268e5d07b4` (spec directory `336-mg-336-architecture-integration`)

**Created**: 2026-11-30

**Status**: Draft

**Input**: User description: "MG-336 Architecture integration: Verify all edit paths and dependency boundaries against current baseline. Acceptance: No duplicate authorities, original 301 gates preserved, native core and GUI regression."

**Design basis**: autocreator.md section 5 ("One source of truth: workspace service"; "Native GUI, coordinator, offline
workbench, MGL editor, CLI and authorized MCP do not own competing mutable music"; "Manual note edit, lock, MGL compile,
undo, agent patch, merge and approval all use same compare-and-commit path"); ADR R3-0001 ownership table; ADR 0001
(Qt-free core), 0005 (tool service), 0006 (CLI and studio composition); MG-143 architecture checker; MG-578 Round 3
migration audit (MG-001..MG-301 preserved).

## Clarifications

### Session 2026-11-30

Autonomous run: documented reversible defaults under the owner's standing instruction, not owner approvals. No owner
blocker.

- Q: Where do the new rules live? → A: In the existing rule file and checker (docs/architecture/dependency-rules.json,
  scripts/arch_check.py) with a new decision record ADR 0008, so `governance.architecture` covers them.
- Q: Where does the edit-path inventory live and how is it checked? → A: docs/round3/architecture/edit-paths.md (a
  table) checked by scripts/edit_paths_check.py registered as `governance.edit_paths` with a negative test.
- Q: Which files may call the version-writing store operations? → A: src/workspace/service.cpp, src/workspace/store.cpp
  and src/workspace_qt/sqlite_store.cpp (the declarations in include/midigenesis/workspace/store.h); test sources are
  out of scope.
- Q: Which files may open workspace databases or project locks? → A: src/workspace_qt/*, src/gui/document.cpp and
  src/cli_ws/*.
- Q: How is "GUI regression" run? → A: The full Release CTest suite (it contains the offscreen studio tests) with
  `-j 16`, plus the full core-only suite; results are recorded, failures are investigated and reported.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Every edit reaches the song through one door (Priority: P1)

A maintainer (and the lead's gate) can see, for every way music changes - studio note edit, lock change, plan
compile, undo/redo/restore, agent proposal, merge, approval, workbench candidate, composer session, command-line
command, legacy import, assistant proposal - which entry point it uses and that it ends in the workspace service's
single compare-and-commit path. A check fails when a listed entry point disappears, when a new kind of change is added
without an entry, or when code outside the service and the storage adapters writes versions, branches or checkpoints.

**Why this priority**: Two places that can each change the song is the stale-overwrite class Round 3 removes.

**Independent Test**: Run the edit-path check: every row of the inventory resolves to an existing file and symbol,
every change kind of the service appears, and no file outside the allowed set calls the version-writing operations.
Add a synthetic offending file to a copy of the tree: the check fails and names it.

**Acceptance Scenarios**:

1. **Given** the current tree, **When** the edit-path check runs, **Then** it passes and lists each edit path with its
   entry point.
2. **Given** a copy where a front end writes a version directly, **When** the check runs, **Then** it fails naming the
   file and line.
3. **Given** a change kind added to the service without an inventory row, **When** the check runs, **Then** it fails.

---

### User Story 2 - Dependency boundaries cover the new workspace modules (Priority: P1)

The architecture rules also cover the Round 3 modules: the workspace contracts, piano-roll and timeline models are
part of the Qt-free core; the storage adapter uses only Qt Core and Qt Sql (no GUI, no network, no provider code); the
workspace command-line programs use no GUI, network or provider code; the legacy command line and MCP server stay
core-only. Database access stays in the storage adapter, and only the listed hosts open workspace databases.

**Why this priority**: Boundaries that are not checked erode silently.

**Independent Test**: The architecture check passes on the tree; mutated copies (a GUI include in the storage adapter,
a network library linked into the workspace command line, a Qt include in the workspace core, a database open in the
studio outside the listed files) each fail with the rule name.

**Acceptance Scenarios**:

1. **Given** the tree, **When** the architecture check runs, **Then** all old and new rules pass.
2. **Given** each mutated copy, **When** checked, **Then** the matching rule fails.

---

### User Story 3 - Earlier gates and regressions still hold (Priority: P1)

The original 301 gate records are unchanged, and the native Release test suite (core, studio/GUI, command line, MCP,
governance) and the Qt-free core suite pass on the integrated tree.

**Why this priority**: Integration must not trade old guarantees for new ones.

**Independent Test**: Run the migration audit (MG-001..MG-301 preserved) and the full Release and core test suites;
record pass counts.

**Acceptance Scenarios**:

1. **Given** the integrated tree, **When** the migration audit runs, **Then** it reports the 301 historical records
   preserved.
2. **Given** the integrated tree, **When** the full Release and core suites run, **Then** they pass (any failure is
   recorded with its cause, not hidden).

### Edge Cases

- A rule names a module that does not exist yet: inert, as today.
- Test fixtures and test tools may construct stores directly; the rules cover production sources.
- Generated files under build directories are ignored.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: An edit-path inventory MUST list every production path that changes music with its entry point (file
  and function) and the service operation it ends in.
- **FR-002**: An executable check MUST verify the inventory against the tree (files and symbols exist; every service
  change kind is covered) and fail on drift.
- **FR-003**: A rule MUST restrict calls of version-, branch-, checkpoint- and workspace-writing store operations to
  the workspace service and the storage implementations.
- **FR-004**: A rule MUST restrict opening workspace databases and project locks to the storage adapter and the listed
  hosts (studio document, workspace command line, workspace MCP host).
- **FR-005**: The Qt-free core layer MUST include the workspace, piano-roll and timeline modules.
- **FR-006**: New layers MUST cover the storage adapter (Qt Core and Qt Sql only) and the workspace command-line
  programs (no GUI, network or provider code), with include and transitive link rules.
- **FR-007**: Every new rule MUST cite an accepted architecture decision record that lists it.
- **FR-008**: Negative tests MUST show each new rule failing on a mutated copy.
- **FR-009**: The migration audit and the full Release and core suites MUST be run and their results recorded.

### Key Entities

- **Edit path**: kind of change, entry file and function, service operation, actor.
- **Architecture rule**: id, layer or targets, forbidden patterns, citing decision record.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 100% of service change kinds and listed hosts appear in the inventory, and the check passes.
- **SC-002**: 0 production files outside the allowed set write versions or open workspace databases.
- **SC-003**: 100% of new rules fail on their mutated copy (negative tests).
- **SC-004**: The migration audit reports MG-001..MG-301 preserved; the Release and core suites pass with counts
  recorded.

## Assumptions

- Existing ADR 0001..0007 rules stay unchanged; a new ADR 0008 records the workspace boundaries.
- The full Release suite includes studio tests that start windows offscreen; they run serially where marked.
- Non-goals: changing any edit path's behaviour; new storage features; the lead's batch gate.
