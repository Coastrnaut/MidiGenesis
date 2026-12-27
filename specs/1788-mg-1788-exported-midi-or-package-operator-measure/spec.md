# Feature Specification: One folder rule for every export command (MG-1788)

**Feature Branch**: `feat/spec-ahead-9`

**Created**: 2026-12-22

**Status**: Draft

**Input**: MG-1788 (source CAP-0301 part 1, actor operator, artifact exported MIDI or package; part 2, the note-level revision
compare, is MG-1789). AC-1: every export command creates a missing destination folder and refuses an existing destination with
exit 7. Test `backlog.cap_0301.ac01_export_folder_rules_aligned` (fail: one command fails on a missing folder, or overwrites an
existing one).

Context found in the code (2026-12-22):

| Command | Missing folder today | Existing destination today |
|---|---|---|
| `midigenesis_ws export DIR --out FILE` | refused, `ws.cli.io`, exit 3 ("create it first") | refused, `ws.cli.exists`, exit 7, unless `--overwrite` |
| `midigenesis_ws album export DIR --out FOLDER` | refused, `ws.cli.io`, exit 3 | refused, `ws.cli.exists`, exit 7, unless `--overwrite` |
| `studio export --out DIR` | refused, `studio.io.output`, exit 3 | refused per file (`studio.output.exists`, exit 7) unless `--overwrite`; production never replaced |
| `studio album export --out DIR` | refused, `studio.io.output`, exit 3 | as studio export |
| `studio album export-lanes --out DIR` | refused, `studio.io.output`, exit 3 | as studio export |
| `midigenesis export`, `midi-export`, `export-planned` (older CLI) | mixed (`midi-export` creates them since MG-1520, the others refuse) | mixed exit codes (3 or 5); the older CLI's exit table has no 7 |

## Clarifications

### Session 2026-12-22

Answered with documented, reversible defaults (autonomous spec-ahead run, no owner question).

- Q: Is folder creation the default or behind a flag? → A: The default for the five in-scope export commands, as the AC says
  "every export command creates"; no flag is added.
- Q: For commands whose `--out` is a container folder (the studio exports), what is "an existing destination"? → A: Any file or
  folder the export would write inside `--out` (as `checkTargets` decides today); an existing but empty `--out` folder is not a
  destination and is used as before.
- Q: Which exit does a folder that cannot be created give? → A: Exit 3 with the command's existing `*.io` code (`ws.cli.io`,
  `studio.io.output`); exit 7 is kept for existing destinations only.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A script exports into a new folder without a mkdir step (Priority: P1)

An operator scripts exports into `out/2026-12-22/take-1/`, a folder that does not exist yet. Every export command of the
workspace and studio CLIs creates the missing folders and writes, so the script needs no separate step and works the same with
every command.

**Why this priority**: today the same script line works for one command and fails for another.

**Independent Test**: run each export command into a folder path two levels deep that does not exist; each writes its files and
exits 0.

**Acceptance Scenarios**:

1. **Given** `out/a/b` does not exist, **When** any of the five in-scope export commands runs with its destination under
   `out/a/b`, **Then** it creates `out/a/b`, writes its output and exits 0.
2. **Given** an export into a missing folder fails after creating it (planted write fault), **When** the command ends,
   **Then** the folders it created are removed again and the exit is the failure's exit, not 0.

### User Story 2 - An existing destination is never replaced by accident (Priority: P1)

An operator runs the same export twice. The second run refuses with exit 7 and leaves the first run's files byte-identical,
unless the operator passes the command's explicit replace option.

**Why this priority**: an export that silently replaces a delivered file loses work.

**Independent Test**: export twice into the same destination; the second run exits 7, the first files keep their sha256.

**Acceptance Scenarios**:

1. **Given** the destination of a previous export, **When** the same command runs again without `--overwrite`, **Then** it exits
   7 with the command's `*.exists` code and every existing file keeps its bytes.
2. **Given** `--overwrite` where the command offers it, **When** it runs again, **Then** it replaces as today (unchanged rule).
3. **Given** a production MIDI export (`studio export --format production`), **When** its folder exists, **Then** it is refused
   with exit 7 even with `--overwrite` (unchanged rule: never replaced).

### Edge Cases

- The destination path names an existing file where a folder is needed: refused with exit 7 (`*.exists`), nothing changed.
- A missing folder inside the workspace or project directory: still refused (`inside_workspace` / `inside_project`) before any
  folder is created, with their current codes and exits (unchanged).
- A folder that cannot be created (permission, invalid name, a part of the path is an existing file, a missing drive): exit 3 with the command's `*.io` code; nothing is left behind.
- Non-export commands that take `--out` (validity, theory fixtures, audit) keep their current missing-folder refusal.
- `--dry-run` never creates folders.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The in-scope export commands (`midigenesis_ws export`, `midigenesis_ws album export`, `studio export`,
  `studio album export`, `studio album export-lanes`) MUST create every missing folder of their destination before writing.
- **FR-002**: Folders an export created MUST be removed again when that export fails, so a failed export leaves the disk as it
  found it.
- **FR-003**: An existing destination (file, or for folder outputs any file the export would write) MUST be refused with exit 7
  and the command's existing `*.exists` code, and left byte-identical, unless the command's explicit replace option is given.
- **FR-004**: The inside-workspace and inside-project refusals MUST run before any folder is created.
- **FR-005**: `--dry-run` (offered by the three studio commands; the two workspace commands have none) MUST NOT create folders.
- **FR-006**: Commands that do not export (validity, theory fixtures, audit and others using `--out`) MUST keep their current
  behaviour.
- **FR-007**: The help text and the command catalog MUST state the rule once for the export commands.
- **FR-008**: Bytes written by a successful export MUST be unchanged.

### Key Entities

- **Destination**: the file (`midigenesis_ws export`) or folder (others) an export writes; its missing parents are created.
- **Created-folder record**: the folders one export created, removed if it fails.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 5 of 5 in-scope commands write into a missing two-level folder.
- **SC-002**: 5 of 5 refuse a second run with exit 7 and leave the first run's files unchanged.
- **SC-003**: With a planted write fault, 0 created folders remain.
- **SC-004**: 0 exported bytes change.

## Assumptions

- The older `midigenesis` CLI (`export`, `midi-export`, `export-planned`) has its own exit table without 7; aligning it changes a
  public exit contract and is proposed as split MG-1788b (needs the lead's placement; noted, not planned here beyond the list).
- Tests that expect the old missing-folder refusal of the in-scope commands change with this feature and are named in the plan.
- Stored projects and songs are untouched.

## Notes

- Proposed split: **MG-1788a** (the five workspace and studio export commands, this plan, about 3 h) and **MG-1788b** (the older
  `midigenesis` export commands: folder creation and an exit 7 for an existing destination, a public exit-code change for that
  CLI; about 2 h, to be allocated).
