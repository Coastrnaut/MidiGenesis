# Feature Specification: Concurrent exports never overwrite each other (MG-2114)

**Feature Branch**: `feat/spec-ahead-9`

**Created**: 2026-12-22

**Status**: Draft

**Input**: MG-2114 (CAP-0499 split, actor system, artifact exported MIDI or package). AC-1: when two exports write to the same
folder at once, neither overwrites the other's files and each reports its own status. Test
`backlog.cap_0499a.ac01_concurrent_exports_do_not_overwrite` (fail: the second export overwrites the first one's files with no
status).

Context found in the code (2026-12-22): the studio folder exports (`studio export`, `studio album export`, `studio album
export-lanes`) check whether a planned file exists and then write it. Two runs started at the same moment can both pass the
check, and the later writer replaces the earlier one's files while both report success. A machine-wide named lock and a
"place only if the name is free" file step already exist in the product.

## Clarifications

### Session 2026-12-22

Answered with documented, reversible defaults (autonomous spec-ahead run, no owner question).

- Q: Does the second export wait for the folder or refuse at once? → A: Refuse at once with exit 7 (`studio.output.busy`); no
  silent wait, the caller decides whether to retry.
- Q: Are the workspace CLI exports in scope? → A: No. `midigenesis_ws export` writes one file and already refuses an existing
  one; `midigenesis_ws album export` is a follow-up candidate. Only the three studio folder exports are in scope.
- Q: Does `--overwrite` change the rule? → A: No; with `--overwrite` the guard still lets one export at a time, and the
  existing replace step is used as today.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Two exports into one folder at the same moment (Priority: P1)

A script, or a person and an agent, start two exports into the same output folder at once. One export writes its files; the
other is refused at once with "another export is writing to this folder; nothing was written" and exit 7. Each reports its own
status, and the first export's files are exactly its own.

**Why this priority**: a silent overwrite delivers a file that belongs to a different song or version.

**Independent Test**: while one export holds the folder, start a second; the second exits 7 with the busy code, and the first
export's files keep their bytes.

**Acceptance Scenarios**:

1. **Given** export 1 is writing into folder F, **When** export 2 into F starts, **Then** export 2 exits 7 with
   `studio.output.busy`, writes nothing, and export 1 finishes with exit 0 and its own files.
2. **Given** export 1 has finished, **When** export 2 into F runs, **Then** the existing rules apply (refused as an existing
   output without `--overwrite`, replaced with it).
3. **Given** two exports into different folders at once, **When** both run, **Then** both succeed (the guard is per folder).

### Edge Cases

- `--overwrite` given to both: still one at a time; the second is refused as busy, never interleaved.
- A crashed export: the guard is released when its process ends, so the next export is not blocked forever. A temporary file it
  left (`<name>.mgtmp-<pid>`) is never taken for an output: the next export ignores it and replaces it only under its own pid.
- `--dry-run`: takes no guard and writes nothing.
- A disk that can neither rename without replacing nor hard-link: the file is written as today under the guard, and the result
  says so (`"placed": "replace"`).
- The same folder named two ways (relative and absolute, different letter case on Windows): treated as one folder.
- The guard cannot be created (system refuses): the export is refused with exit 3 and `studio.io.output`, never run unguarded.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The studio folder exports MUST hold an exclusive per-folder guard, shared by all processes of the user on the
  machine, from the existing-output check to the last file written.
- **FR-002**: An export that finds the guard held MUST exit 7 with `studio.output.busy` at once, write nothing, and say another
  export is writing to that folder.
- **FR-003**: Without `--overwrite`, each planned file MUST be placed only if its name is still free at that moment, so even a
  writer outside the guard cannot be overwritten silently.
- **FR-004**: The folder's identity for the guard MUST be its full normalized path (letter case folded where the file system
  ignores case).
- **FR-005**: Exports into different folders MUST NOT wait for each other.
- **FR-006**: The bytes written by an export that is not refused MUST be unchanged by this feature.

### Key Entities

- **Folder guard**: one per output folder, held by at most one export at a time, released when the export ends or its process
  stops.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: With the folder held, 3 of 3 studio export commands exit 7 with `studio.output.busy` and change 0 files.
- **SC-002**: After release, the same command succeeds on its first try.
- **SC-003**: Two exports into two different folders while one guard is held: the other folder's export succeeds.
- **SC-004**: 0 exported bytes change for a successful export.

## Assumptions

- Scope: the three studio folder exports (see Clarifications); `midigenesis_ws album export` is a follow-up candidate.
- Waiting for the folder instead of refusing is not offered (a refusal is announced and immediate; no silent wait).
- Stored projects and songs are untouched; no provider is involved.
