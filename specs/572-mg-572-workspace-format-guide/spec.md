# Feature Specification: MG-572 Workspace format guide

**Feature Branch**: `572-mg-572-workspace-format-guide`

**Created**: 2026-12-01

**Status**: Draft

**Input**: User description: "MG-572 Workspace format guide: Document schema, transactions, recovery, archive and migration with examples. Define prioritized user journeys, functional and nonfunctional requirements, non-goals, error states, data ownership and acceptance: Examples verified by CLI/tests and restore procedure. Preserve existing functionality and approved Round 3 decisions."

**Sequencing divergence**: the ledger names MG-571 (release readiness gate) as the formal predecessor. MG-571 is not
recorded yet. This guide documents the song workspace as it is built today and consumes no output of MG-571; if the
release gate later changes a documented behaviour, the guide and its check are updated by a new feature.

## Clarifications

### Session 2026-12-01

Resolved autonomously with documented, reversible defaults (owner rule: work autonomously); no owner blocker found.

- Q: How are command-line examples verified? → A: As `mg-verify` blocks run by the existing documentation check
  (docs.check), which gains the workspace command line as an allowed product tool; generated ids and times are matched
  with `...`.
- Q: Should the guide be a new file or an extension of the workspace command-line guide? → A: A new file
  `docs/guides/workspace-format.md` for the format; `docs/guides/workspace-cli.md` keeps the command reference and the
  two link to each other (no duplicated command tables).
- Q: How are studio-only steps (backup, restore, archive) verified without driving the studio? → A: Each step cites the
  registered automated test that exercises it; the guide check fails when a cited test name is not registered.
- Q: Which checker verifies schema tables, menu names, cited tests and links? → A: One new standard-library checker
  `scripts/round3_guides_check.py --feature MG-572` (shared by MG-573/MG-574), registered in CTest as
  `docs.round3_guide_mg572`, with a negative self-test.
- Q: Does the restore procedure promise in-place repair? → A: No; the product never repairs in place. The procedure
  restores into a new folder and leaves the damaged folder untouched.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Restore a song from a backup (Priority: P1)

A musician whose song workspace reports damage (or who wants an older state back) follows one written procedure:
check the workspace, keep the damaged folder untouched, pick a verified backup or portable archive and restore it as a
new workspace, then confirm the restored song opens with its versions.

**Why this priority**: losing musical work is the worst failure; the acceptance names the restore procedure.

**Independent Test**: the procedure's steps each name the command or menu entry and the automated test that exercises
it; the documented health and validation commands run against a fresh workspace and print the documented output.

**Acceptance Scenarios**:

1. **Given** a workspace that `health` reports as damaged, **When** the reader follows the restore procedure, **Then**
   every step names an existing menu entry or command, the damaged folder is never modified, and the result is a new
   workspace folder.
2. **Given** a backup folder whose manifest or content was altered, **When** restore is attempted, **Then** the guide
   states that it is refused with nothing left behind, matching the tested behaviour.

---

### User Story 2 - Understand what is stored and where (Priority: P1)

A power user, archivist or support person reads which files a workspace folder holds, which tables the database has,
which migration added each table, what is never stored (credentials, keys, personal paths) and which data is derived
or excluded from portable copies.

**Why this priority**: data ownership and privacy must be transparent before people trust the format.

**Independent Test**: an executable check compares every table and migration number listed in the guide with the
schema migration files and fails on any missing, extra or misnumbered entry.

**Acceptance Scenarios**:

1. **Given** the guide's schema tables, **When** the check runs, **Then** every table of every migration is listed with
   the migration that created it, and no table is listed that does not exist.
2. **Given** a new migration added later without a guide update, **When** the check runs, **Then** it fails naming the
   missing migration.

---

### User Story 3 - Script and inspect a workspace from the command line (Priority: P2)

A technical user creates a workspace, inspects it, validates it, lists history and exports a copy using the workspace
command line, with examples whose output is verified automatically.

**Why this priority**: the acceptance requires examples verified by the command line or tests.

**Independent Test**: every example block marked for verification runs with the built workspace command line in a
scratch folder and its documented output lines appear in order.

**Acceptance Scenarios**:

1. **Given** the built tools, **When** the documentation check runs, **Then** every verified example in the guide runs
   with the documented exit code and output.
2. **Given** an example whose documented output no longer matches, **Then** the documentation check reports drift.

---

### User Story 4 - Understand transactions, recovery and migration (Priority: P3)

A reader learns how a change becomes a version (one atomic commit, stale requests refused, locks checked), what happens
after a crash (startup recovery, checkpoints, nothing resent automatically), how an older workspace is upgraded (safety
copy first, newer schemas refused) and how archives are built and imported (verified, never merged into an existing
song).

**Why this priority**: explains behaviour; the safety-critical parts are covered by P1 stories.

**Independent Test**: each behaviour statement cites the automated test that demonstrates it; the check verifies every
cited test name is registered.

### Edge Cases

- A workspace open in the studio while the command line reads it (reads take no lock; writes are refused with exit 7).
- A workspace from a newer MidiGenesis (refused, unchanged; no read-only guessing).
- A backup or archive with tampered manifest, truncated file or path-escaping entry names (refused before extraction).
- A restore target folder that already exists (refused).
- Disk full or read-only media during save (sticky save failure, billable work paused).
- Transcripts: excluded from backups and archives by default.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The guide MUST describe the workspace folder layout (database file, lock file, backup and migration
  safety-copy folders) using the names the product uses.
- **FR-002**: The guide MUST list every database table with the migration number that creates it and every migration
  file in order, with its purpose; an executable check MUST compare this with the schema migration files.
- **FR-003**: The guide MUST explain the commit path: one transaction per version, stale revision refusal, lock and
  scope checks, append-only history, and the single-writer project lock.
- **FR-004**: The guide MUST explain recovery after an unexpected exit, checkpoints and the no-automatic-resend rule.
- **FR-005**: The guide MUST document backups (layout, manifest fields, verification, rotation defaults) and the
  portable archive (entries, manifest, limits, import checks).
- **FR-006**: The guide MUST document schema migration safety (classification, safety copy layout, refusal of newer
  schemas).
- **FR-007**: The guide MUST contain a numbered restore procedure that names only existing menu entries, commands and
  tests.
- **FR-008**: Command-line examples MUST be runnable blocks verified by the existing documentation check against the
  built workspace command line; examples that need the studio MUST instead cite the automated test.
- **FR-009**: Every menu entry named in the guide MUST exist in the UX inventory and keyboard map; every relative link
  MUST resolve; every cited test name MUST be registered in CTest.
- **FR-010**: The guide MUST state what is never stored (credentials, keys, account e-mail, personal paths) and what is
  excluded from portable copies by default.
- **FR-011**: The guide MUST update, not duplicate, the existing workspace command-line guide (link both ways).
- **FR-012**: The guide MUST NOT claim power-cut, second-machine or third-party tool results that were not observed.

### Non-goals

- No change to the schema, the service or the command line behaviour.
- No new backup or archive command-line verbs (backup, restore and archive stay studio and library features).
- AI composer, privacy/security and developer architecture topics beyond links (MG-575..MG-577).

### Key Entities

- **Workspace folder**: database, lock file, backups, migration safety copies.
- **Migration**: numbered schema file; tables and indexes it adds.
- **Backup / archive / safety copy**: verified snapshot folders or files with manifests.
- **Guide check**: executable verification of the guide's facts.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 100% of tables and migrations in the schema files are listed in the guide with the correct number; 0
  listed tables are absent from the schema.
- **SC-002**: 100% of verified command-line examples pass the documentation check (0 drift defects).
- **SC-003**: The restore procedure has at most 8 steps and each step names one menu entry or command and the test
  that exercises it.
- **SC-004**: 0 unresolved links, 0 unknown menu names and 0 unregistered test names reported by the guide check.

## Assumptions

- The built Release tree provides the workspace command line used by the documentation check.
- Backup, restore and archive verification are exercised by existing automated tests; the guide cites them rather than
  driving the studio.
- The guide lives in docs/guides/ next to the workspace command-line guide.
