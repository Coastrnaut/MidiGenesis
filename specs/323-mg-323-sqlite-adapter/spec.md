# Feature Specification: MG-323 SQLite adapter

**Feature Branch**: `worktree-agent-a96623e3bc1ab1894` (spec directory `323-mg-323-sqlite-adapter`)

**Created**: 2026-11-30

**Status**: Draft

**Input**: User description: "MG-323 SQLite adapter: Implement local database adapter in service layer using audited Qt Sql or SQLite build. Define prioritized user journeys, functional and nonfunctional requirements, non-goals, error states, data ownership and acceptance: Core remains Qt/network-free, prepared statements, foreign keys and native tests. Preserve existing functionality and approved Round 3 decisions."

**Design basis**: ADR R3-0001 (docs/round3/adr/0001-workspace.md) decision B: Qt Sql with the SQLite bundled in the
pinned Qt distribution, in a separate service library; schema MG-319; storage port MG-322.

## Clarifications

### Session 2026-11-30

Autonomous run: documented reversible defaults under the owner's standing instruction, not owner approvals. No owner
blocker: alternative A (vendored SQLite) stays an open owner decision and is not needed here.

- Q: What path does the adapter take - the workspace directory or the database file? → A: The database file path
  (UTF-8); the `.mgworkspace` directory layout and the lock file belong to MG-325.
- Q: How do several threads read while one writes? → A: Each thread opens its own store object (its own connection);
  one store object is bound to the thread that opened it. The writer thread queue (MG-324) owns the write store.
- Q: Can one store hold a read snapshot and a write transaction at the same time? → A: No; a second concurrent
  transaction on the same connection is refused with `ws.store.busy` (the service never needs both).
- Q: How is "prepared statements" demonstrated? → A: A hostile-text round-trip test plus a static check that the
  adapter source never builds SQL by concatenating values (only fixed SQL text constants and migration DDL).
- Q: Which independent oracle checks the produced file? → A: Python's sqlite3 module (test-time only), opening the
  file read-only via a URI, never a runtime dependency (ADR R3-0001).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - The song survives closing the app (Priority: P1)

A musician creates a song workspace, makes changes, closes the app and opens the workspace again. Every committed
version, branch, checkpoint and event is still there, with exactly the same content.

**Why this priority**: Without persistence the workspace service is only a test double.

**Independent Test**: Create a workspace file, commit several versions through the service, close it, reopen it in a
new store object and compare snapshots and history.

**Acceptance Scenarios**:

1. **Given** a new workspace file, **When** versions are committed and the file is reopened, **Then** the head,
   history, branches and checkpoints read back identically.
2. **Given** the same commit sequence, **When** the produced file is read by an independent SQLite reader, **Then**
   integrity and foreign-key checks pass and every stored object matches its content hash.

---

### User Story 2 - Durable settings are proven, not assumed (Priority: P1)

Every time the adapter opens a workspace it switches on write-ahead logging, full synchronous commits and
foreign-key enforcement and then reads the settings back. If the engine does not report the required values, or is
older than the minimum version, the workspace is refused with a clear error instead of running unsafely.

**Acceptance Scenarios**:

1. **Given** a workspace opened by the adapter, **When** its effective settings are inspected, **Then** they report
   write-ahead logging, full synchronous mode, foreign keys on, the MidiGenesis application id and schema version 1.
2. **Given** a row that references a missing object, **When** it is inserted on an adapter connection, **Then** the
   engine rejects it (foreign keys are effective, not just declared).

---

### User Story 3 - Hostile or damaged input never corrupts or crashes (Priority: P1)

Titles, reasons and branch names containing quotes, semicolons or SQL fragments are stored verbatim and never
executed. Files that are not workspaces, workspaces from a newer version, corrupted stored objects, busy databases,
read-only files and missing directories produce typed, actionable errors.

**Acceptance Scenarios**:

1. **Given** text with SQL fragments, **When** stored and read back, **Then** it is unchanged and the schema is intact.
2. **Given** a non-workspace file, a newer-schema workspace or a corrupted stored object, **When** opened or read,
   **Then** a typed error is reported and nothing is modified.
3. **Given** another connection holding the write lock, **When** a commit is attempted with a short busy timeout,
   **Then** a typed busy error is reported and nothing is half-written.

---

### User Story 4 - Read-only access for a second viewer (Priority: P2)

A workspace can be opened read-only (for a second app instance, MG-325): snapshots and history are readable, every
mutation is refused, and the file is never modified by opening it.

**Acceptance Scenarios**:

1. **Given** a workspace opened read-only, **When** a commit is attempted, **Then** it is refused and the file's
   content is unchanged.

### Edge Cases

- Empty new file: schema migration 1 is applied in one transaction; a failure leaves no partial schema.
- A database whose recorded migration hash differs from the pinned migration: refused (`ws.schema.pin`).
- A connection used from a thread other than the one that created it: refused (`ws.store.thread`), never undefined
  behaviour.
- A path that is a symbolic link: refused.
- Disk full, permission denied, I/O and corruption errors: mapped to typed `ws.store.*` codes.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The adapter MUST implement the MG-322 storage port (read snapshot, single write transaction, rollback
  on drop) over one workspace database file, so `WorkspaceService` runs unchanged on it.
- **FR-002**: Opening MUST set journal_mode=WAL, synchronous=FULL and foreign_keys=ON outside any transaction and MUST
  read each back, refusing (`ws.store.pragma`) when the effective value differs.
- **FR-003**: Opening MUST refuse an effective SQLite older than 3.37.0 (`ws.store.engine`).
- **FR-004**: A new database MUST receive the embedded MG-319 migrations in one transaction, recording each in
  `schema_migrations` with its pinned SHA-256; existing databases MUST match application id, schema version and
  recorded migration hashes (`ws.store.not_workspace`, `ws.schema.newer`, `ws.schema.pin`).
- **FR-005**: Every statement carrying values MUST be a prepared statement with bound parameters; no value is ever
  concatenated into SQL text (enforced by a static source check and a hostile-text test).
- **FR-014**: One store object holds at most one open transaction (read or write); a second concurrent one is refused
  with `ws.store.busy`.
- **FR-006**: Write transactions MUST begin with BEGIN IMMEDIATE; read snapshots MUST be one read transaction.
- **FR-007**: Blobs MUST be stored and read through the MG-321 rules (verified on every read, dedupe byte-compared,
  size bound).
- **FR-008**: Engine errors MUST be mapped to typed codes: `ws.store.busy`, `ws.store.disk_full`,
  `ws.store.permission`, `ws.store.corrupt`, `ws.store.constraint`, `ws.store.io`, `ws.store.open`, `ws.store.sql`.
- **FR-009**: A connection MUST be used only by the thread that opened it; other threads get `ws.store.thread`.
- **FR-010**: A read-only open MUST never modify the file and MUST refuse every mutation (`ws.store.read_only`).
- **FR-011**: The adapter MUST expose diagnostics (engine version, effective settings, application id, schema version)
  and an integrity check (integrity_check, foreign_key_check, blob re-hash).
- **FR-012**: The adapter MUST live in a separate library that links only the core plus the GUI-free Qt Core and Qt
  Sql modules; the core MUST stay free of Qt, network and database code (build-time architecture check).
- **FR-013**: An independent SQLite reader (test oracle) MUST be able to open the produced file read-only and verify
  settings, schema, integrity, foreign keys and content hashes.

### Non-Goals

- Writer thread queue (MG-324), project lock file (MG-325), read models (MG-326), studio integration (MG-327).
- Online backup, archive export and WAL checkpoint scheduling (later features).
- Vendoring a pinned SQLite amalgamation (owner decision pending, ADR R3-0001 alternative A).
- Process-kill, simulated I/O fault and power-cut durability evidence (later recovery features); this feature claims
  only verified settings and round trips. Disk-full and permission mappings are unit-mapped from engine codes; they
  are not reproduced on a real full disk.
- UI and keyboard access (no UI in this feature).

### Key Entities

- **Workspace database file**: one file per workspace, schema MG-319.
- **Adapter connection**: one engine connection owned by one thread, read-write or read-only.
- **Diagnostics**: engine version, journal mode, synchronous level, foreign keys, application id, schema version.

## Success Criteria *(mandatory)*

- **SC-001**: 100% of committed versions read back identically after reopening, verified by an independent reader.
- **SC-002**: 0 constraint violations or integrity errors reported by the independent reader on produced files.
- **SC-003**: Every listed error condition produces its typed code in tests; 0 crashes.
- **SC-004**: The core-only build still builds and passes with no Qt available.

## Assumptions

- Qt 6.11.1's bundled SQLite (3.53.0 observed in ADR R3-0001) is the engine; it is re-verified at every open.
- The workspace file lives on a local filesystem (network shares are out of scope per ADR R3-0001).
- Busy timeout default 5000 ms, configurable per store.
