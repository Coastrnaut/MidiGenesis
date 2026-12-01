# Feature Specification: MG-352 Migration safety

**Feature Branch**: `worktree-agent-a603427acd7d46769` (spec directory `352-mg-352-migration-safety`)

**Created**: 2026-12-01

**Status**: Draft

**Input**: User description: "MG-352 Migration safety: Backup before schema migration, transact migration and preserve original format. Define prioritized user journeys, functional and nonfunctional requirements, non-goals, error states, data ownership and acceptance: Interrupted/failed migration leaves readable original; future schema read-only or refusal. Preserve existing functionality and approved Round 3 decisions."

**Design basis**: autocreator.md section 5 ("Define constraints, indices, foreign keys, quotas, schema migration and
referential integrity"; item 5 "Backups use online backup/consistent snapshot, verify hashes and integrity, never copy
only live DB"; "no silent deletion of unique history"). Builds on MG-319 (pinned embedded migrations, `ws.schema.newer`),
MG-323 (the database adapter applies migrations at open), MG-337 (verified durability modes) and MG-347 (consistent
snapshot written by the engine, never a file copy; streaming file hash).

## Clarifications

### Session 2026-12-01

Autonomous run: documented reversible defaults under the owner's standing instruction, not owner approvals. No owner
blocker identified.

- Q: Where is the safety copy written, and why not in the MG-347 `backups/` folder? → A: `<folder of the database>/migration-backups/`;
  the MG-347/348 list and rotation read `backups/` and would show a different manifest schema as invalid or rotate
  it, so a separate root keeps safety copies out of rotation.
- Q: Is a newer schema opened read-only or refused? → A: Refused in both modes (`ws.schema.newer`) before any pragma
  is changed; a file-hash comparison proves zero modification.
- Q: How is "interrupted" demonstrated without a power cut? → A: A child process pauses inside the migration
  transaction (test hook) and is killed with TerminateProcess; the parent inspects the file through an independent raw
  engine connection (version, integrity, row content) and then opens it writable to finish the upgrade.
- Q: Which older version is used as the fixture? → A: The previous embedded version (5), built by running migrations
  1..5 from the embedded list on a new file; plus a version-1 fixture for a multi-step upgrade.
- Q: Does the safety copy scrub transcripts like MG-347? → A: No; it is a local, exact copy of the old layout kept
  next to the song (nothing leaves the machine); the archive export (MG-353) applies the exclusions.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A song from an older version is upgraded only after a verified safety copy exists (Priority: P1)

The musician opens a song workspace that an older MidiGenesis created. Before the new version changes the song's
storage layout, it writes a separate, verified safety copy of the song exactly as it was (old layout), and only then
upgrades the song in one all-or-nothing step.

**Why this priority**: An upgrade is the one moment the application rewrites the structure of every stored song; a
safety copy in the original layout is the only way back if anything goes wrong.

**Independent Test**: Build a workspace at the previous schema version with known content, open it with this build, and
check that a safety copy exists with the old version number, an intact integrity report, the recorded hash and the
same content, and that the song itself is now at the current version with the same content.

**Acceptance Scenarios**:

1. **Given** a workspace at an older schema version, **When** it is opened for editing, **Then** a pre-migration
   safety copy (old schema version, integrity clean, hash recorded in its manifest) is published before the upgrade
   starts, and the upgraded song keeps every stored record.
2. **Given** a workspace already at the current version (or a brand-new one), **When** it is opened, **Then** no
   safety copy is written (nothing to migrate).
3. **Given** the safety copy cannot be written (folder not writable, disk full, existing name), **When** the song is
   opened for editing, **Then** the upgrade is refused with a plain reason and the song file is byte-for-byte unchanged.

---

### User Story 2 - A failed or interrupted upgrade leaves the original readable (Priority: P1)

If the upgrade fails part-way (an error in a step) or the program is killed in the middle of it, the song stays at its
old version with all its content, and the next open simply tries again (with a new safety copy).

**Why this priority**: This is the feature's acceptance criterion: interrupted or failed migration leaves a readable
original.

**Independent Test**: Inject a failure at each statement of the upgrade; in a separate run, kill a child process while
it is inside the upgrade; afterwards check the song file's version, integrity and content and that a later open
completes the upgrade.

**Acceptance Scenarios**:

1. **Given** a failure injected at any statement of the upgrade, **When** the open fails, **Then** the song remains at
   the old version, integrity clean, with every record, and the safety copy remains.
2. **Given** the process is terminated inside the upgrade transaction, **When** the song is inspected afterwards,
   **Then** it is at the old version, integrity clean, with every record; a later open upgrades it.

---

### User Story 3 - A song from a newer MidiGenesis is never modified (Priority: P2)

Opening a song whose layout is newer than this build is refused (for editing and for reading) with a message saying a
newer MidiGenesis wrote it; the file is not changed in any way, not even its journal settings.

**Why this priority**: A downgrade attempt must never damage work saved by a newer version.

**Independent Test**: Set a workspace's schema version above the current one, try writable and read-only opens, and
compare the file hash before and after.

**Acceptance Scenarios**:

1. **Given** a workspace at version current+1, **When** opened writable or read-only, **Then** the open is refused with
   `ws.schema.newer` and the file's bytes are unchanged.

---

### User Story 4 - Original formats stay readable (Priority: P3)

The original layout survives as the safety copy, and imported legacy `.mgproj` files are never rewritten by an import
or upgrade.

**Independent Test**: Hash a `.mgproj` before and after it is imported into a workspace that is then upgraded; open the
safety copy's file and read its old version number and recorded migrations.

### Edge Cases

- A safety copy folder of the same name already exists: never overwritten; refused (`ws.migration.backup`).
- The song needs an upgrade but is opened read-only: refused as today (`ws.store.read_only`), no safety copy, nothing
  written.
- The pinned migration text does not match its hash: refused before any safety copy (`ws.schema.pin`).
- Several upgrades pending (e.g. version 3 to 6): one safety copy at the starting version, then one transaction for all
  steps.
- The song lives on a network share: the existing MG-337 durability rules apply unchanged; the safety copy is written
  next to the song.
- Safety copies are never deleted automatically (no silent deletion of unique history).

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Before applying any migration to an existing workspace (schema version 1..current-1), a writable open
  MUST write a consistent snapshot of the unchanged database (written by the engine, never a copy of the live file) into
  a new staging folder inside `<folder of the database>/migration-backups/`, hash it, run the engine integrity report
  on it, confirm it reports the starting schema version, write a manifest (`mg.migration-backup/1`: starting version,
  target version, file name, SHA-256, size, creation time) and publish it by renaming the staging folder.
- **FR-002**: The pre-migration snapshot MUST be taken before the open changes anything in the database (journal mode,
  limits or rows).
- **FR-003**: If the safety copy cannot be completed, the open MUST fail with `ws.migration.backup` (or the mapped
  engine error), remove its staging folder and leave the database byte-for-byte unchanged.
- **FR-004**: All pending migrations MUST be applied in one transaction together with their `schema_migrations`
  records; any failure MUST roll back to the starting version.
- **FR-005**: A database newer than this build MUST be refused for writable and read-only opens (`ws.schema.newer`)
  before any setting or content of the file is changed.
- **FR-006**: Fresh databases (no tables) and databases already at the current version MUST NOT produce a safety copy.
- **FR-007**: A safety copy folder name MUST be unique (`pre-v<from>-to-v<to>-<UTC time>-<8 hex>`); an existing folder
  is never overwritten.
- **FR-008**: A Qt-free check MUST verify a published safety copy folder: manifest parses, exactly the manifest and the
  file, file size and SHA-256 match.
- **FR-009**: A test-only hook MUST allow failing or pausing at each migration statement so failures and process
  termination can be injected at exact points.
- **FR-010**: Safety copies MUST NOT be removed by the application; the MG-348 rotation never touches them (separate
  root).
- **FR-011**: Error messages MUST NOT contain absolute paths.

### Non-goals

- Downgrading a newer workspace or reading it with an older layout.
- Restoring a safety copy through the user interface (MG-349 restore and the recovery browser cover restore; the copy
  is a plain database file).
- Hardware power-cut validation (MG-351 reports it separately).
- New user-interface surface: the behaviour happens at open; the existing open-failure message shows the plain reason
  (keyboard access unchanged).
- Adding a new schema migration (none is needed; tests build the previous version from the embedded migrations).

### Key Entities

- **Migration safety copy**: folder with `backup.sqlite` (old layout) and `manifest.json` (`mg.migration-backup/1`).
- **Migration plan**: the pending embedded migrations from the starting version to the current one (MG-319).

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: In 100% of injected-failure points (every statement of the upgrade) and in the process-kill test, the
  original remains at its old version with integrity clean and every record present.
- **SC-002**: 100% of upgrades of an existing older song publish a verified safety copy before the first upgrade step.
- **SC-003**: 0 bytes change in a song file whose layout is newer than this build, across writable and read-only opens.
- **SC-004**: 0 safety copies are written for current or brand-new songs.

## Assumptions

- The safety copy is the "original format" preserved for the user: it keeps the old schema version and recorded
  migrations; this build does not open it writable (doing so would upgrade a copy, which is allowed but not needed).
- "Read-only or refusal" for future schemas: refusal is chosen for both open modes, because this build cannot know the
  meaning of a newer layout.
- Data ownership: the safety copy belongs to the song's folder and the user; the application only creates it.
- Network/sync-folder warnings are a separate concern (MG-337 durability classification).
