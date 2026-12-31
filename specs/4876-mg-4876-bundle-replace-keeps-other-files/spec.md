# Feature Specification: Replacing a song bundle never removes the person's other files

**Feature Branch**: `feat/mg-4876-bundle-keeps-other-files`

**Created**: 2026-12-25

**Status**: Draft

**Input**: The person's other files in a folder replaced by `export --dir --replace` are never lost: only files the manifest names are
replaced; anything else stays, or the command refuses and names it.

## Background

A song bundle is a folder with a `manifest.json` that lists the files the export wrote. When a bundle is replaced, the new one is
completed first; then the whole old folder is removed. A person who put a recording, a mix or notes into that folder loses them. The studio
says so in its question; the command line and `studio export` say nothing. MG-1041 names this as a limit. This feature removes it.

## Clarifications

### Session 2026-12-25

- Q: Does the export refuse, or does it replace its own files and leave the others in the folder? → A: It refuses and names them. A mixed folder would need a
  rule for files of the same name, and a refusal loses nothing.
- Q: What does an export without the replace choice say about such a folder? → A: The same refusal. "Add --replace" would be a way out that does
  not work.
- Q: Do files that the system makes when a person looks at a folder count? → A: No, `.DS_Store`, `Thumbs.db` and `desktop.ini` do not; without this
  every second export on a Mac would be refused.
- Q: Is a file that the manifest names, but that the person has edited, protected? → A: No. The replace choice is about these files, and MG-1041 has a
  test for it.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Files I put into the bundle survive (Priority: P1)

A person exports a song, records a vocal into the bundle folder, and exports the song again with the replace choice.

**Why this priority**: the recording cannot be made again.

**Independent Test**: export a bundle, add a file, export again with `--replace`; compare the folder byte for byte.

**Acceptance Scenarios**:

1. **Given** a bundle folder that also holds `vocal.wav`, **When** the person runs `export SONG --dir D --name N --replace`, **Then** the
   command exits 6, names `vocal.wav`, writes nothing, and every file in the folder is unchanged.
2. **Given** the same folder, **When** the file is moved away and the command is run again, **Then** the bundle is replaced as before.
3. **Given** a file of the person in a folder inside the bundle (`tracks/mine.mid`, `takes/one.wav`), **When** the bundle is exported again,
   **Then** the command refuses in the same way.
4. **Given** the same folder, **When** `studio export --format package --overwrite` is run, with or without a dry run, **Then** it refuses, names the
   file and writes nothing.

### User Story 2 - The studio tells me instead of asking (Priority: P1)

**Why this priority**: today the studio asks a question whose "Replace" removes the files.

**Independent Test**: export from the studio over a bundle that holds one more file.

**Acceptance Scenarios**:

1. **Given** a bundle with a file of the person in it, **When** the person exports the bundle from the studio, **Then** no question opens, the
   status line names the file and says what to do, and the folder is unchanged.
2. **Given** a bundle without other files, **When** the person exports, **Then** the question opens as before and no longer says that own
   files are removed.

### User Story 3 - A file that arrives during the export survives too (Priority: P2)

**Why this priority**: an export with audio can take minutes.

**Independent Test**: add a file while the export writes, and once more after the old folder was moved aside.

**Acceptance Scenarios**:

1. **Given** a running export with the replace choice, **When** a file is put into the old bundle before the folders are exchanged, **Then** the
   export refuses and the folder is unchanged.
2. **Given** the old folder was already moved aside, **When** a file is put into it, **Then** the new bundle is in place, and the old folder is
   kept and named.

### Edge Cases

- More than 10 other files: 10 are named and the number of the rest is given.
- A folder that cannot be read inside the bundle counts as another file and is named: what it holds is not known.
- An empty folder that the bundle did not make is named as well.
- A link to a file or folder is one entry; it is not followed.
- `.DS_Store`, `Thumbs.db` and `desktop.ini`, which the system writes when a person only looks at a folder, do not count.
- A file that the manifest names and the person has edited is replaced: the replace choice is about these files (MG-1041).
- Another file replaces one that the manifest names, under the same name: it is the bundle's file by its name and is replaced.
- The song itself lies in the folder: refused earlier, with exit 2 (MG-4755).
- An export that stopped between the two moves: the old folder goes back as it was, own files included (MG-1041); then the check applies.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: A replace MUST go ahead only when every entry in the old folder is `manifest.json`, a file the manifest names or one of the
  three system files; otherwise the export MUST refuse with the code `bundle.other_files`.
- **FR-002**: The check MUST be made before anything is written and again right before the folders are exchanged; a refusal MUST leave every
  file as it was and no working folder behind.
- **FR-003**: The message MUST name the other files by their place in the folder, at most 10 and the number of the rest, and say what to do.
- **FR-004**: The old folder MUST be checked once more before it is removed; when another file is in it, it MUST be kept and named.
- **FR-005**: The rule MUST hold for `export --replace` (exit 6), `studio export --format package --overwrite` (its exit for an output that exists,
  in a dry run too) and the studio.
  Without the replace choice the refusal MUST be the same; `studio export` without `--overwrite` too.
- **FR-006**: The studio MUST NOT ask when other files are there, MUST name them in the status line, and its question MUST NOT say that own
  files are removed.
- **FR-007**: Replacing a bundle without other files MUST give the same files, output and exit code as before.

### Key Entities

- **Other file**: an entry of the bundle folder, at any depth, that is not `manifest.json`, not named by the manifest, not a folder that leads to a
  named file, not one of the bundle's own folders `tracks` and `variations`, and not a system file.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: In every tested case with another file, 100% of the files in the folder have the same bytes after the refused export.
- **SC-002**: The message names every other file up to 10.
- **SC-003**: The existing tests of bundle exports pass; none of their expected results changes.
- **SC-004**: With today's behaviour planted, the test of each story fails.

## Assumptions

- Refusing is chosen over moving the files into the new folder: the program would have to decide which of two files of one name is the person's.
- Edited files that the manifest names are replaced, as the task words it. The manifest holds their hashes, so a later feature could name them.
- A program that writes into the old folder in the moment between the last check and its removal can still lose that file; the folder then has a
  working name that no program knows.
