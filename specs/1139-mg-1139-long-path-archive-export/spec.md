# Feature Specification: MG-1139 Long-path archive export

**Feature Branch**: `feat/mg-1136-1142-kit-daw`

**Created**: 2026-12-11

**Status**: Draft

**Input**: User description: "`studio export --format archive` fails its verify step (ws.archive.io) when the working folder is longer than about 155 characters on Windows; the client/CLI parity case e057 failed in long worktree paths for this reason. Fix the archive write and verify paths for long working folders. Acceptance: export and its verify succeed with a working folder of 200 or more characters on Windows, proven by a test that creates such a folder; e057 passes in a long worktree path; short-path archives are byte-identical to today; client and CLI give the same result."

## Clarifications

### Session 2026-12-11

- Q: Should the fix use Windows long-path prefixes on every file call instead of moving the temporary folder? → A: No; the snapshot database and many file calls would all need the prefix and the snapshot store opener does not accept it everywhere. Moving only the temporary folder, and only when needed, keeps short paths unchanged (reversible lead default).
- Q: What limit does the depth estimate use? → A: 259 characters for the deepest file path (Windows MAX_PATH 260 including the terminator).
- Q: Does the long-folder test run on Linux and macOS? → A: Yes, it runs everywhere (the export must succeed there too); the temporary-location switch is only taken on Windows.
- Q: Is the temporary location disclosed to the user? → A: No new output; the report's fields are unchanged (the location is internal and removed at the end).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Export a portable archive from a deep folder (Priority: P1)

A musician (or an agent through the studio CLI or the client) exports a song workspace as a portable archive into a
folder whose path is long (200 or more characters, common in nested project and worktree folders). The export
completes, its built-in read-back check passes and the archive appears under the chosen name.

**Why this priority**: today the export fails with an I/O error only because of where its temporary files are written;
the user's own target path is valid.

**Independent Test**: a test creates a folder of at least 200 characters, exports an archive (with renders) into it,
and reads it back; the export reports success and the archive's manifest matches.

**Acceptance Scenarios**:

1. **Given** a target folder of 200 or more characters whose archive name keeps the full target path under the
   platform limit, **When** the archive is exported, **Then** the export and its verify step succeed and the archive
   exists under its name.
2. **Given** the same export, **When** it finishes, **Then** no temporary folder or partial file remains, either beside
   the archive or in the temporary location.
3. **Given** the parity case e057 (`studio export --format archive`) run through the client and through the CLI in a
   long working folder, **When** both run, **Then** both succeed with the same exit and the same normalised envelope.

---

### User Story 2 - Short paths behave exactly as before (Priority: P1)

Exports from ordinary (short) folders keep today's behaviour: the same temporary location beside the target, the same
archive entries and bytes, the same refusals.

**Why this priority**: archives already written and the existing tests must not change (acceptance: byte-identical).

**Independent Test**: the existing archive tests pass unchanged; an export from a short folder uses the temporary folder
beside the target as before.

**Acceptance Scenarios**:

1. **Given** a short target folder, **When** an archive is exported, **Then** the temporary folder is created beside the
   target as today and the archive entries are the same as before.
2. **Given** any refusal case (bad name, existing target, bad asset), **When** exported, **Then** the same error code
   as today.

### Edge Cases

- The target path itself (folder plus archive name) is longer than the platform limit: the export is refused or fails
  with the same diagnostic as today; this feature does not lift the user's own path limit.
- The temporary location is also too long or not writable: the export falls back to today's behaviour (temporary
  folder beside the target) and fails with today's diagnostic, never silently.
- Non-Windows platforms have no 260-character limit: their behaviour is unchanged.
- Assets with long names (up to 100 characters) are part of the depth estimate.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: On Windows, when the export's temporary working folder beside the target would make its deepest file path
  reach the 260-character limit, the export MUST place that temporary folder in the user's temporary location instead.
- **FR-002**: The decision MUST use the deepest path the export writes: the snapshot files, the read-back check's
  extracted files (renders when requested, assets by their longest name).
- **FR-003**: When the temporary folder beside the target stays within the limit, the export MUST behave exactly as
  today (same location, same archive bytes apart from the values that are random or time-based today).
- **FR-004**: The partial archive file and the final archive stay beside the target (the final rename never crosses
  volumes); on Windows, when the usual partial name would reach the 259-character limit, the partial takes a short
  name in the same folder. Every temporary file is removed on success and on failure.
- **FR-005**: An export that still cannot complete MUST fail with the same error code on the client and the CLI.
- **FR-006**: A test MUST create a target folder of at least 200 characters on Windows and prove the export (with
  renders and an asset) and its read-back succeed and leave no temporary files: `test_workspace_archive`
  (`longFolderExport`). The parity suite `cli.r6_studio_client_cli_parity` (e057) MUST keep passing.

### Key Entities

- **Temporary working folder**: the folder an export writes its snapshot and read-back files into before the archive is
  named.
- **Path budget**: the deepest file path the export writes, compared with the platform limit.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: An archive export into a 200-character folder succeeds in 100% of runs of the long-folder test.
- **SC-002**: 0 existing archive tests change their expectations.
- **SC-003**: 0 temporary files remain after a long-folder export.

## Assumptions

- The user's temporary location is short enough on supported Windows setups (typically about 40 characters); when it
  is not, today's behaviour and diagnostic remain.
- The snapshot written to the temporary location is the same data that today sits beside the target for the duration
  of the export; it is removed when the export ends. No transcript is decrypted or written in plain text (unchanged).
