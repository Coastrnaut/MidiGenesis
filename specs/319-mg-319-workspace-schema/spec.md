# Feature Specification: MG-319 Workspace schema

**Feature Branch**: `worktree-agent-abdf3ed4e67dba437` (spec directory `319-mg-319-workspace-schema`)

**Created**: 2026-11-30

**Status**: Draft

**Input**: User description: "MG-319 Workspace schema: Design tables for projects, revisions, blobs, branches, sessions, tasks, proposals, decisions, checkpoints and usage. Define prioritized user journeys, functional and nonfunctional requirements, non-goals, error states, data ownership and acceptance: Foreign keys, schema version, bounded payloads and migration fixtures. Tables per autocreator.md section 5 (workspace, blobs, revisions, branches, sessions, tasks, attempts, candidates, proposals, decisions, events, checkpoints, audit, viewPreferences) as a versioned .sql resource plus a Qt-free validator test; DDL execution tested by an independent SQLite oracle."

**Sequencing divergence**: Executed after MG-318 and ahead of the research phase MG-302..MG-316 (autocreator.md
section 7: shared storage and revision contracts first). No dependency on MG-302..MG-316 outputs. Design basis: ADR
R3-0001 (docs/round3/adr/0001-workspace.md).

## Clarifications

### Session 2026-11-30

Autonomous run: documented reversible defaults chosen under the owner's standing instruction, not owner approvals.

- Q: Where does the brief text of a session live, given that "brief" can be long? → A: As a `brief` blob referenced by
  `sessions.brief_hash` (bounded by the blob limit); prompt-text deletion later replaces the reference, never the
  musical history.
- Q: Are revision parents a column or a separate table? → A: A separate `revision_parents` table (ordinal 0..7) so
  merges have several parents and every parent is a checked foreign key.
- Q: How is "usage" modelled? → A: Per attempt: reserved budget (micro-units), usage_known flag and optional
  input/output tokens and cost; unknown usage keeps the numbers NULL (labelled unknown, never invented).
- Q: Should deletes cascade? → A: No. Every foreign key is ON DELETE RESTRICT; retention/deletion features (later)
  will delete explicitly in dependency order.
- Q: How are migration fixtures defined without a runtime engine? → A: The oracle applies migration 1 to an empty
  database (0 -> 1), proves re-applying fails without changing the version, proves a failing migration rolls back
  completely, and the C++ planner proves 0/1/newer/negative handling and the pinned hash.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Every piece of a song's history has a place and cannot dangle (Priority: P1)

A musician's revisions, branches, sessions, tasks, attempts, candidates, proposals, decisions, events and checkpoints
are recorded in one database whose structure refuses records that point at nothing, values outside their allowed set,
and deletion of anything that history still references.

**Why this priority**: Referential integrity is what lets the workspace survive restarts and partial failures without
orphaned candidates or broken history (autocreator.md section 5).

**Independent Test**: Apply the schema to an empty database with foreign keys enforced, load a valid seed covering
every table, then apply each negative fixture (orphan reference, deleting referenced history, unknown status, wrong ID
kind, oversize text, wrong type) and observe it refused.

**Acceptance Scenarios**:

1. **Given** an empty database, **When** the schema is applied, **Then** all required tables exist, the schema version
   is 1 and the file is identified as a MidiGenesis workspace.
2. **Given** the valid seed, **When** loaded, **Then** the integrity and foreign-key checks report no problem.
3. **Given** any negative fixture, **When** applied, **Then** it is refused and nothing it attempted remains.

---

### User Story 2 - Payloads stay within known bounds (Priority: P1)

Every stored text or binary value has an explicit size limit so a malformed or hostile input cannot bloat the
workspace or exhaust memory on load.

**Independent Test**: The structural validator reports any column without a bound; the oracle proves oversize values
are refused.

**Acceptance Scenarios**:

1. **Given** the schema text, **When** validated, **Then** no column is unbounded and every foreign key column has an
   index.
2. **Given** a blob whose declared size differs from its content, or larger than 64 MiB, **When** stored, **Then** it
   is refused.

---

### User Story 3 - Upgrades are explicit and safe (Priority: P2)

A workspace written by an older version is upgraded by applying numbered migrations in one transaction; one written
by a newer version is never modified; a failed migration leaves the database exactly as before; a released migration
cannot be edited silently.

**Independent Test**: Migration planning from version 0, 1 and a future version; failed migration rollback fixture;
pinned hash of each migration file.

**Acceptance Scenarios**:

1. **Given** version 0, **When** planned, **Then** migration 1 is returned; **given** version 1, nothing; **given**
   version 2, a typed refusal.
2. **Given** a migration whose text no longer matches its pinned hash, **When** planned, **Then** a typed error.
3. **Given** a migration that fails midway, **When** applied in its transaction, **Then** the database is unchanged.

### Edge Cases

- Circular references (branch head -> revision -> branch) are allowed only as deferred constraints checked at commit.
- A revision with plan state "none" must have no plan hash; attached/detached must have one.
- Usage marked unknown must not carry token or cost numbers (unknown is labelled, never invented).
- No column may hold credentials: the provider column holds an opaque profile id of at most 64 characters.
- Connection settings (WAL, synchronous, foreign keys) are not part of the schema text; the adapter sets them.
- Different checkouts may convert line endings: the pinned hash is computed over LF-normalised text and the migration
  files are stored without line-ending conversion.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The schema MUST declare the tables schema_migrations, workspace, blobs, branches, revisions,
  revision_parents, sessions, tasks, task_dependencies, attempts, candidates, proposals, decisions, events,
  checkpoints, audit and view_preferences.
- **FR-002**: Every reference between tables MUST be a declared foreign key with ON DELETE RESTRICT and an index on
  the referencing column; branch head/fork and revision branch references MUST be deferrable to commit time.
- **FR-003**: Typed ID columns MUST check the MG-318 kind prefix and 40-character length; hash columns MUST check 64
  lowercase hex characters; timestamps MUST be the 24-character UTC form.
- **FR-004**: Every TEXT/BLOB column MUST have an explicit bound; blobs MUST check `length(data) = size` and
  `size <= 67108864`; status and kind columns MUST be closed value sets.
- **FR-005**: All tables MUST be STRICT; the schema MUST set application_id 1296520011 and user_version 1 and record
  its migration in schema_migrations (by the adapter).
- **FR-006**: Usage MUST be stored per attempt: reserved budget, usage-known flag, input/output tokens and cost, with
  unknown usage carrying no numbers.
- **FR-007**: The schema MUST be a versioned SQL resource embedded in the Qt-free core, each migration pinned by
  SHA-256; planning MUST refuse newer or negative versions and pin mismatches with typed errors.
- **FR-008**: A Qt-free structural validator MUST check required tables, STRICT, foreign-key targets and indexes,
  bounds and forbidden connection pragmas, and MUST report each violation on negative DDL fixtures.
- **FR-009**: An independent SQLite oracle test MUST execute the DDL with foreign keys enforced, load the valid seed,
  prove at least 12 negative fixtures fail, and prove migration fixtures (0 -> 1, re-apply refused, failed migration
  rolled back).

### Key Entities

Workspace, blob, branch, revision (+ parents), session, task (+ dependencies), attempt (usage), candidate, proposal,
decision, event, checkpoint, audit entry, view preference, schema migration. See data-model.md.

## Success Criteria *(mandatory)*

- **SC-001**: 17/17 required tables present, 100% STRICT, 100% of foreign keys indexed and RESTRICT.
- **SC-002**: 0 unbounded columns reported by the validator on the shipped schema; every negative DDL fixture reports
  its expected issue.
- **SC-003**: 100% of the negative data fixtures (at least 12) refused by the oracle; the valid seed passes integrity
  and foreign-key checks.
- **SC-004**: Migration planning and pin checks pass in both the full and the core-only build.

## Assumptions

- Python's sqlite3 (3.49.1 observed) is a test-time oracle only; runtime execution comes with the adapter (MG-323).
- Retention/quota policies and table-level encryption are later features; the schema reserves no columns for them.
