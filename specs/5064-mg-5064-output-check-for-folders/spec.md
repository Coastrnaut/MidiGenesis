# Feature Specification: The two commands that write folders keep the output rules (MG-5064)

**Feature Branch**: `feat/mg-5064-output-check-everywhere`

**Created**: 2026-12-26

**Status**: Draft

**Input**: User description: "MG-5064: range variants and theory fixtures (generate, write-manifest) use the shared output check of MG-4917: never replace an input, never write in the project folder, nothing written in a dry run, every refusal before the first write."

## Background

MG-4917 gave the studio commands one check for the files they write. Two commands write whole folders with code of their own and pass it by:
`studio range variants` and `studio theory fixtures` (`generate` and `write-manifest`). Shown with the build c3c9a59fe9:

- `range variants --dry-run` prints "dry run: nothing was written" and writes every variant file and the table.
- `theory fixtures generate --definitions fx/dev/FILE --out fx --overwrite` replaces the definitions file it has just read, with exit 0.

Read in the code: `range variants` doesn't refuse a folder inside the project; `write-manifest` can replace the manifest that it reads, and writes
its files before it knows that all of them may be written; a replaced file is emptied first, so an interruption leaves half a file.

## Clarifications

### Session 2026-12-26 (answered by the build agent with the recommended option; the lead can reverse each)

- Q: May `write-manifest` renew the manifest that it reads, in its own folder? → A: No, not even with `--overwrite`, unless the content stays the same. An input is never replaced (MG-4917); the person writes to another folder and copies.
- Q: What does a dry run of `range variants` report? → A: The same rows, counts and table hash, with 0 files written.
- Q: Does a folder that holds files still need `--overwrite` as a whole for the theory fixtures? → A: Yes, as today.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A dry run writes nothing (Priority: P1)

A researcher tries `range variants` with `--dry-run` to see the counts. No file appears.

**Why this priority**: today the message is false and files appear.

**Independent Test**: a dry run into an empty folder.

**Acceptance Scenarios**:

1. **Given** an empty folder, **When** `range variants --dry-run` runs, **Then** it exits 0, reports 0 written and the folder is still empty.
2. **Given** a folder whose table exists, **When** the dry run comes without `--overwrite`, **Then** it is refused as the real run would be.

### User Story 2 - A file that is read is never replaced (Priority: P1)

A person's definitions file or manifest lies where the command would write. The command says so and changes nothing.

**Why this priority**: it is the person's only copy.

**Independent Test**: the definitions file has the name of a fixture in the output folder.

**Acceptance Scenarios**:

1. **Given** a definitions file under the name of a fixture, **When** `theory fixtures generate` runs with `--overwrite`, **Then** it exits 2, names the file, and no file in the folder has changed.
2. **Given** a root folder whose manifest would change, **When** `write-manifest` writes into the folder of that manifest with `--overwrite`, **Then** it exits 2 and no file has changed.
3. **Given** an unrelated earlier set, **When** the command runs with `--overwrite`, **Then** the set is replaced as before.

### User Story 3 - Nothing is written into the project (Priority: P2)

With `--project DIR`, an output folder inside DIR is refused by `range variants`, as every other command does.

**Why this priority**: the project folder belongs to the store.

**Independent Test**: an output folder inside a project.

**Acceptance Scenarios**:

1. **Given** an open project, **When** `range variants --out` names a folder inside it, **Then** the command exits 7 and writes nothing.

### Edge Cases

- A file with the same content is left alone, also when it is an input.
- A link or another spelling of an input counts as the input.
- A file that is replaced is either the earlier one or the new one, never half of it, also when the command is stopped.
- A set of 36,264 new files takes longer than before, because each file is now confirmed by the disk (MG-4760). The look for files of stopped saves is
  left out for a set of 5,000 files or more, because it reads the whole folder for each file.
- When a write fails in the middle, the message says that the files written so far are left, as today.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: `range variants`, `theory fixtures generate` and `theory fixtures write-manifest` MUST refuse, with exit 2 and `studio.usage.output_is_input`, to replace a file that they read with other content, with or without `--overwrite`. The files read are those named by an option, those of the list, and those read under `--root`.
- **FR-002**: Every refusal MUST come before the first write.
- **FR-003**: With `--dry-run` every check MUST run and no file or folder may be made; `range variants` MUST then report 0 written.
- **FR-004**: `range variants` MUST refuse an output folder inside the project folder, with exit 7 and `studio.output.inside_project`.
- **FR-005**: An existing file MUST be replaced whole or not at all; one with the same content MUST be left alone.
- **FR-006**: Every other result MUST stay: file contents, folder names, exit codes, hashes, and the need for `--overwrite`.

### Key Entities

- **Input**: a file whose content the running command reads.
- **Output set**: the files that one run writes under its output folder.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: A dry run of each of the three commands leaves the output folder with the same files as before.
- **SC-002**: In each refused case the hash of every file in the folder is the same before and after.
- **SC-003**: The existing tests of the three commands pass unchanged.
- **SC-004**: Each protection has a plant that restores today's fault and turns the test red.

## Assumptions

- The feature builds on MG-4917 and joins after it.
- The rows, counts and hashes of a set don't depend on whether it is written.
- The refusals use the messages of the shared check. One failure text of `theory fixtures` is new: it names the file, `<file> could not be written; files
  written so far are left in place`. It is a default for the owner.
