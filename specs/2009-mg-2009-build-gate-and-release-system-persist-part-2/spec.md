# Feature Specification: No include loop between the arrange and analysis modules

**Feature Branch**: `feat/b1000-workspace-1`

**Created**: 2026-12-12

**Status**: Draft

**Input**: MG-2009 (ledger AC-3): "The include cycle between arrange and analysis is gone and its recorded edge is
deleted from the allow list."

## Clarifications

### Session 2026-12-12

Answered with documented, reversible defaults (no owner question needed).

- Q: Which check proves the loop is gone, since the test named in the ledger scans a made-up project? â†’ A: The module edge
  check that reads the recorded table (`governance.r8_module_edges`); the ledger's name is kept only as a reference.
- Q: Which shared module holds the moved definitions? â†’ A: The theory module. Both sides already depend on it, and the band
  text needs its note names. The core module is refused, because it would gain a dependency on theory.
- Q: Must the longer path through the song language module go too? â†’ A: No. The record names the recorded edge between the
  two modules only; the longer path is listed under Assumptions as separate work.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - The two modules depend one way (Priority: P1)

A maintainer changes the arrange module and knows that the analysis module cannot be affected through a direct include.

**Why this priority**: it is the whole request. Today the two modules include each other, so neither can be read, moved
or built without the other.

**Independent Test**: scan the includes of both modules and compare them with the recorded table.

**Acceptance Scenarios**:

1. **Given** the source tree, **When** the includes of the analysis module are scanned, **Then** no file of it includes a
   header of the arrange module.
2. **Given** the recorded table of module edges, **When** it is read, **Then** it has no analysis-to-arrange row, and the
   arrange-to-analysis row carries no loop mark.
3. **Given** someone adds an arrange include to the analysis module again, **When** the module edge check runs, **Then**
   it fails and names the new edge and the file.

### User Story 2 - Nothing else changes (Priority: P1)

A musician sees the same findings, register plans and texts as before, and existing code keeps compiling unchanged.

**Why this priority**: this is a cleanup; any changed result is a defect.

**Independent Test**: the existing register planner and findings checks, unchanged, plus a check that both names of the
moved definitions are the same thing.

**Acceptance Scenarios**:

1. **Given** any song, **When** its findings and its register plan are computed, **Then** every text and number is the
   same as before the change.
2. **Given** code that uses the register band, role window, band text or pitched-track rule through the arrange module,
   **When** it is compiled, **Then** it compiles without an edit.
3. **Given** every track role, **When** its default window is asked for by the old and by the new name, **Then** both give
   the same documented pitches.

### Edge Cases

- An invalid band (low above high) still gives an empty text.
- A drum or percussion track is still not a pitched track.
- The move must not add a dependency from the core module to the theory module; the band text prints note names, which
  belong to theory.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: No file of the analysis module may include a header of the arrange module.
- **FR-002**: The register band, its text, the default register window per role and the pitched-track rule MUST have one
  definition, in a module that both arrange and analysis already depend on.
- **FR-003**: The four names MUST stay available through the arrange module's register planner, meaning the same
  definitions.
- **FR-004**: The recorded module edge table MUST lose its analysis-to-arrange row and the loop mark of its
  arrange-to-analysis row. Its file counts are a measurement of an older base and stay as they are.
- **FR-005**: No finding, register plan, window, band text or other result may change.
- **FR-006**: The change MUST NOT add any module edge that is not already recorded.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 0 files of the analysis module include the arrange module (1 before).
- **SC-002**: The edge table has 1 row fewer and 1 recorded loop fewer; 0 new rows.
- **SC-003**: 0 existing tests or callers outside the analysis module need an edit to compile.
- **SC-004**: The windows of all track roles are equal by both names.

## Assumptions

- The ledger names the test `governance.r8_dep_graph_fixture`. That test checks another tool on a made-up project. The
  check that reads the recorded edges is `governance.r8_module_edges`; this feature is verified with that one.
- "Loop" means the two modules including each other directly, which is what the recorded table marks. A longer path
  remains: analysis includes the song language module, whose register planner uses arrange. It was there before, the
  table does not mark it, and removing it is separate work.
- The other direction (arrange uses analysis in two files) may stay.

## Dependencies

None.
