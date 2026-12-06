# Feature Specification: End-user CLI paths left open by MG-835

**Feature Branch**: `feat/mg-740-886-replay-cli-fixes` (group branch, slot 8)

**Created**: 2026-12-06

**Status**: Draft

**Input**: MG-878 (engineering amendment followups1206; no research id). Three open product findings MG-835 reported
(.autonomy/evidence/MG-835/evidence.md): RP-178 F8-01 (`midigenesis_ws compose` and `album set` on a new or empty
folder leave `workspace.lock` and `workspace.sqlite` behind and a following `create` exits 7); `midigenesis midi-export
<missing file>` exits 4 although docs/cli/README.md and the R6-061 table give 3 for I/O; a legacy import that migrates a
song prints no migration note when nothing is dropped. Dependencies MG-835, MG-651, MG-652.

## Clarifications

### Session 2026-12-06

- Q: Which write commands must refuse a folder without a workspace? → A: Every `midigenesis_ws` write command that
  opens an existing workspace (compose, album set and the other album writes, merge/promote, command) refuses before
  opening; only `create` and `import` may start a new workspace (lead default, reversible: the conservative scope).
- Q: Which diagnostic codes and exit codes does the refusal use? → A: The read commands' existing ones: a missing path
  or a path that is not a directory gives `ws.cli.not_found`, a directory without `workspace.sqlite` gives
  `ws.cli.not_workspace`; both exit 3 (I/O); no new code or exit number.
- Q: What is the exact form of the migration note? → A: One text line `migration: <format> <version or "version not
  recorded"> -> workspace schema <N>; <nothing dropped | K items dropped>` on stdout after the import summary, and a
  JSON object `migration` {from_format, from_version (null when not recorded), to_schema, dropped}.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A guide-following compose never breaks the folder (Priority: P1)

A person follows the workspace guide and runs `midigenesis_ws compose out/song1 ...` (or `album set`) without first
running `create`.

**Why this priority**: today the folder is left unusable and nothing tells the person how to recover.

**Independent Test**: `cli.r6_compose_empty_folder` (compose and album set; the other write commands share the
same check, FR-001).

**Acceptance Scenarios**:

1. **Given** a folder that does not exist, **When** `compose` (or `album set`) runs on it, **Then** it is refused with
   an announced message naming `create`, the folder still does not exist, and a following `create` exits 0.
2. **Given** an empty folder, **When** `compose` (or `album set`) runs on it, **Then** it is refused with the same
   message, the folder is still empty, and a following `create` exits 0.
3. **Given** a folder created with `create`, **When** `compose` runs, **Then** it works as before.

---

### User Story 2 - A missing input file is an I/O error (Priority: P1)

**Why this priority**: exit codes are product-facing; the documentation is the contract.

**Independent Test**: `cli.midi_export_missing_input`, `cli.r6_exit_codes_exact`.

**Acceptance Scenarios**:

1. **Given** a path that does not exist, **When** `midigenesis midi-export <path> --dir D` runs, **Then** it exits 3
   (I/O) with "cannot read", and the docs, the R6-061 table and the pinned test agree (change note).
2. **Given** an existing file that is not a song, **When** midi-export runs, **Then** it still exits 4 (parse).

---

### User Story 3 - Every migration is announced (Priority: P2)

**Why this priority**: a silent migration hides that the stored song is no longer the source file.

**Independent Test**: `cli.r6_migration_note`.

**Acceptance Scenarios**:

1. **Given** a legacy project, MIDI file or plan imported with `midigenesis_ws import` with nothing dropped, **When**
   the import finishes, **Then** it prints a migration note naming the source format and version, the workspace schema
   version and "nothing dropped" (text and JSON outputs).
2. **Given** an import that drops items, **When** it finishes, **Then** the same note gives the number dropped and the
   existing "not imported" lines still follow.

### Edge Cases

- A path that exists but is not a directory: compose is refused as today ("not a directory"), nothing written.
- A folder holding unrelated files but no workspace: refused with the same message; nothing created inside it.
- Source version per format: a project gives its header `formatVersion` (`formatVersion 1`), a MIDI file its SMF
  format (`smf format 0|1|2`); a plan or journal has no version field, so the note says `version not recorded`.
- JSON output of import gains a `migration` object; existing fields are unchanged.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: `midigenesis_ws compose`, `album set` and every other write command except `create` and `import`, on a
  missing folder, an empty folder or a folder without a workspace, MUST refuse before opening or creating anything,
  with `ws.cli.not_found` (missing or not a directory) or `ws.cli.not_workspace` (no workspace inside), exit 3, and a
  message that says nothing was created and names `create` (both codes; the read commands keep their messages).
- **FR-002**: After such a refusal the folder MUST be exactly as before (missing stays missing, empty stays empty).
- **FR-003**: `midigenesis midi-export` MUST exit 3 when the input cannot be read (missing, not a file, no read
  access: an `io.*` error) and keep exit 4 when the file is read but is not a valid song (parse error).
- **FR-004**: tests/r6/end_user_paths/exit_codes.cmake MUST pin `midi_export_missing_input` at 3 with a change note;
  docs/cli/README.md MUST state 3 for a missing input.
- **FR-005**: `midigenesis_ws import` MUST print a migration note in every successful import, as the line
  `migration: <format> <version or "version not recorded"> -> workspace schema <N>; <nothing dropped | K items
  dropped>`; the JSON output carries `migration` {from_format, from_version (null when not recorded), to_schema,
  dropped}. The dropped count is the number of items the import reports as "not imported" (primary source plus
  journal).
- **FR-006**: The workspace guide (the `midigenesis_ws` section of docs/cli/README.md) MUST tell users to run
  `create` before `compose`, matching the new message, with a change note for the new exit 3 refusal.

### Key Entities

- **Migration note**: {from format, from version or none, to schema version, dropped count}.

## Success Criteria *(mandatory)*

- **SC-001**: 0 files left behind by compose and album set on missing and empty folders; `create` afterwards exits 0
  in 100% of the four cases.
- **SC-002**: midi-export on a missing file exits 3 in the test, the docs and the R6-061 table (3 places agree).
- **SC-003**: 100% of imports in the test print the migration note, including the nothing-dropped case.
- **SC-004**: `ctest --preset windows-msvc-release -R "^(cli\.r6_compose_empty_folder|cli\.midi_export_missing_input|cli\.r6_migration_note|cli\.r6_exit_codes_exact)$"`
  reports 4 tests, all passing; the run log is kept under `.autonomy/evidence/MG-878/`.

## Assumptions

- The "import or open that migrates a project" of the MG-878 entry is the legacy import (`midigenesis_ws import`, the
  path that reports dropped items); a workspace schema upgrade on open already publishes a migration backup and is out
  of scope (lead decision, reversible).
- Refusing compose on a folder without a workspace (rather than creating one) is the conservative choice: compose never
  creates a workspace implicitly, as the read commands already do.
- Offline only; no provider involvement.
