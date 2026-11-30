# Feature Specification: MG-317 Workspace ADR

**Feature Branch**: `worktree-agent-abdf3ed4e67dba437` (spec directory `317-mg-317-workspace-adr`)

**Created**: 2026-11-30

**Status**: Draft

**Input**: User description: "MG-317 Workspace ADR: Choose one persistent authoritative workspace database and Qt-free score contracts. Define prioritized user journeys, functional and nonfunctional requirements, non-goals, error states, data ownership and acceptance: ADR compares alternatives and specifies no competing mutable score copies. Preserve existing functionality and approved Round 3 decisions. Divergence: moved ahead of MG-302..316 research phase per autocreator.md section 7 (shared storage/revision/provider contracts first). Deliverable docs/round3/adr/0001-workspace.md comparing SQLite C API (pinned/vendored, public domain), Qt Sql (QSQLITE bundled), files+journal; local availability finding: no SQLite amalgamation on disk, Qt 6.11.1 qsqlite plugin bundles SQLite 3.53.0, Windows SDK winsqlite3 (OS 3.53.4, unpinned), Python sqlite3 3.49.1 test oracle. Sources S360-S377."

**Sequencing divergence**: The ledger lists MG-316 as the conservative predecessor of MG-317. The lead moved the
P0 workspace contracts MG-317..MG-321 ahead of the research phase MG-302..MG-316 under autocreator.md section 7
("prioritize shared storage, revision and provider contracts before broad UI"; P0 = research and architecture
contracts). Nothing in this feature depends on an output of MG-302..MG-316; the human-factors research there informs
UI features, not the storage decision. The divergence is recorded here and in the ADR.

## Clarifications

### Session 2026-11-30

Autonomous run: documented reversible defaults chosen under the owner's standing instruction, not owner approvals.

- Q: Which storage alternative should the ADR select, given that no pinned SQLite amalgamation is on disk and
  downloads need approval? → A: Qt Sql with the SQLite driver bundled in the project's pinned Qt distribution, in a
  separate service library; the Qt-free contracts stay in the core behind a storage port so a pinned vendored SQLite C
  build can replace the adapter later (owner approval of the vendoring download is the only blocker for that path).
  The Windows SDK system SQLite is rejected as primary because its version follows Windows updates (not pinned).
- Q: How do the CLI and MCP server reach the workspace when the adapter needs Qt? → A: The existing Qt-free
  `midigenesis` and `midigenesis_mcp` targets stay unchanged (legacy .mgproj paths); workspace access is added later
  through separate workspace-enabled targets that link the service library (autocreator.md section 5 rule).
- Q: What minimum effective SQLite version does the ADR require? → A: 3.37.0 (STRICT tables); the adapter verifies
  `sqlite_version()` and the effective pragmas at open and refuses with a typed error otherwise.
- Q: Which backup method does the ADR mandate when the C online-backup API is not reachable through Qt Sql? → A:
  `VACUUM INTO` a new file followed by integrity and hash verification; never a copy of the live database file.
- Q: How is "ADR compares alternatives and specifies no competing mutable score copies" demonstrated? → A: A Python
  checker (`scripts/workspace_adr_check.py`, CTest `governance.workspace_adr`) validates required sections, a table
  of at least 3 alternatives x 8 criteria, cited source IDs present in the register, the ownership table, the decision
  line and the divergence note; a negative fixture must fail (CTest `governance.workspace_adr_negative`, WILL_FAIL).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - One place where the song lives (Priority: P1)

A musician edits notes by hand, asks a composer role for a proposal, compiles an MGL plan and approves a change. Days
later they reopen the project. Every one of those paths read and wrote the same authoritative song record; none of
them kept a private mutable copy that could silently overwrite another path's work.

**Why this priority**: Competing mutable score copies are the root cause of stale overwrites flagged in autocreator.md
section 2 (studio document, composer session, workbench). The decision record is what every later workspace feature
(MG-318..MG-336) builds on.

**Independent Test**: The ADR names exactly one authoritative store, lists every current owner of a mutable score
(studio document, composer session, coordinator state, workbench, CLI, MCP workspace) and states for each how it
becomes a reader of published snapshots or a requester of commits. An executable checker fails when that ownership
table, the decision or the "no competing mutable copies" rule is missing.

**Acceptance Scenarios**:

1. **Given** the ADR, **When** a reviewer looks for the authoritative store of musical state, **Then** exactly one is
   named (the project database inside the workspace directory) and every export (.mgproj, MIDI, JSON, WAV) is labelled
   a derivative.
2. **Given** the ownership table, **When** any listed component is checked, **Then** it is either a reader of
   immutable published snapshots or submits changes through the single compare-and-commit path.

---

### User Story 2 - A storage choice that keeps the composition core Qt-free and network-free (Priority: P1)

A maintainer building the Qt-free core preset must still be able to build and test the music, MGL, orchestration and
workspace contracts. The ADR compares at least three storage alternatives with evidence and records which library owns
the database adapter so the core never links Qt or network code.

**Why this priority**: Constitution principle II and the MG-009 boundary; an architecture violation would fail the
existing CMake guard.

**Independent Test**: The checker requires an alternatives table with at least three options, each with cited
source IDs from the S360..S379 range, and a dependency rule stating where the adapter lives; the existing core-only
build still passes.

**Acceptance Scenarios**:

1. **Given** the alternatives section, **When** read, **Then** it compares a pinned SQLite C API build, Qt Sql with the
   bundled SQLite driver and plain files with a journal on durability, transactions, foreign keys, backup, bounds,
   licensing, pinning, Qt dependence and offline availability.
2. **Given** the decision, **When** the core-only preset is configured and built, **Then** it succeeds and no new
   dependency of the composition core on Qt or network code exists.

---

### User Story 3 - Honest record of what is actually available offline (Priority: P2)

The owner wants to know what was found on this machine without any download: which SQLite builds are present, which
version each reports and which are pinned.

**Why this priority**: Prevents an unapproved download and makes the later adapter feature (MG-323) reproducible.

**Independent Test**: The ADR's availability section lists each candidate with location class (Qt distribution,
Windows SDK, Python runtime, vendored), the observed version and how it was observed, and states that no amalgamation
was downloaded.

**Acceptance Scenarios**:

1. **Given** the availability section, **When** read, **Then** it records the Qt-bundled SQLite version, the Windows
   SDK system SQLite version, the Python test-oracle version and the absence of a vendored amalgamation, each with the
   observation method.

### Edge Cases

- The bundled SQLite in a future Qt update is older than the minimum required feature level: the adapter must verify
  the effective version and refuse to open with a typed error (recorded as a rule for MG-323).
- The workspace is placed on a network share or a sync folder: the ADR records the warning and the archive transfer
  path (WAL requires same-host shared memory).
- A second application instance opens the same workspace: project lock and read-only second instance.
- Storage becomes unavailable (disk full, permissions, corruption): save failure is sticky and pauses billable work.
- An owner later approves vendoring a pinned SQLite amalgamation: the ADR states the migration path without changing
  the Qt-free contracts.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The ADR MUST name exactly one authoritative persistent store for all musical state, plan, constraints,
  locks, revision graph, tasks, candidates, proposals and decisions of a project.
- **FR-002**: The ADR MUST compare at least three alternatives (pinned SQLite C API, Qt Sql with the bundled driver,
  files plus append-only journal) against at least eight criteria, each cell supported by a cited source ID or a local
  observation.
- **FR-003**: The ADR MUST record the decision, its consequences and the rejected alternatives with reasons.
- **FR-004**: The ADR MUST specify the module placement: Qt-free contracts (identifiers, schema text, revision
  envelope, blob interface, service API) in the composition core; the database adapter in a separate service library;
  how the CLI and MCP reach the workspace without breaking their existing Qt-free targets.
- **FR-005**: The ADR MUST contain an ownership table listing every existing component that holds a mutable score
  today and its migration to reader/requester, and MUST state the rule "no competing mutable score copies".
- **FR-006**: The ADR MUST specify the commit path rule: manual edit, lock, MGL compile, undo, agent patch, merge and
  approval use one compare-and-commit path keyed by the exact revision token; manual edits not representable by the
  plan mark the plan detached, never silently recompiled.
- **FR-007**: The ADR MUST record the durability configuration (WAL, synchronous FULL, foreign keys ON, effective
  pragma verification, busy handling, single serialized writer, thread-owned connections) and the backup method that
  is available with the chosen adapter.
- **FR-008**: The ADR MUST record the offline availability findings and state that nothing was downloaded.
- **FR-009**: The ADR MUST state that hashes are integrity identifiers, never authorization.
- **FR-010**: The ADR MUST record the sequencing divergence (moved ahead of MG-302..MG-316).
- **FR-011**: An executable checker registered in CTest MUST validate FR-001..FR-010 structurally (required sections,
  alternatives table size, source IDs in range and present in the source register, ownership rows, decision line,
  divergence note) and MUST fail on a negative fixture missing them.
- **FR-013**: The ADR MUST state the minimum effective SQLite version 3.37.0, the open-time verification of version
  and pragmas, and the backup method `VACUUM INTO` plus verification.
- **FR-014**: The ADR MUST state that the existing Qt-free CLI and MCP targets stay unchanged and that workspace access
  arrives through separate workspace-enabled targets.
- **FR-015**: The ADR MUST state that the workspace stores opaque provider profile IDs only, never credentials, API
  keys, account e-mail or personal paths, and that raw transcripts stay outside the portable archive by default.
- **FR-012**: Every cited source MUST be registered in docs/research/sources.json and source-register.md with the
  required fields and the register check MUST pass.

### Key Entities

- **Workspace**: the project directory holding the authoritative database, manifest and optional caches/exports.
- **Authoritative store**: the single project database; all other representations are derivatives or indexes.
- **Alternative**: a candidate storage technology with criteria assessments and cited evidence.
- **Ownership row**: a component that today owns a mutable score, and its migration.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 100% of the components that hold a mutable score today appear in the ownership table with a migration.
- **SC-002**: At least 3 alternatives x 8 criteria are assessed, and every cited source ID resolves in the register.
- **SC-003**: The ADR checker passes on the ADR and fails on the negative fixture (both in CTest).
- **SC-004**: The Qt-free core build and its tests still pass after the feature.
- **SC-005**: Zero downloads and zero network connections were made by the build or tests of this feature.

## Assumptions

- The ADR is a design decision; MG-323 implements and measures the adapter. No runtime durability is claimed here.
- Research uses only official documentation (SQLite, Qt, RFCs, NIST, Git) read on 2026-11-30, source IDs S360..S379.
- The proposed `.mgworkspace`/`.mgarchive` extensions remain proposals subject to the compatibility ADR (MG-324 or
  later) and do not change .mgproj v1 import/export.
- Python's sqlite3 module is a test-time oracle only, never a runtime dependency.
