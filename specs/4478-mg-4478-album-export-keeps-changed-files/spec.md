# Feature Specification: `studio album export` keeps files the person changed (MG-4478)

**Feature Branch**: `feat/mg-4721-album-export-safe` (built after MG-4721 and MG-4458 on the same branch, lead order)
**Created**: 2026-12-25
**Status**: Draft
**Input**: Ledger MG-4478: "AC-1: a file that differs from the one the last export wrote is named and kept, exit 7, unless
the person names it [planted: name only compared] | AC-2: an unchanged one is replaced". Research (J.md item 1) placed it
on `studio album export` (src/cli/studio/studio_album_export.cpp), which writes file by file into an existing folder.

## Background

`studio album export --out DIR --overwrite` writes each album file (`NN-<track>.mid`, `.mgl`, `manifest.json`) and
`album.export.manifest.json` into DIR, replacing any file of the same name. If the person edited one of those files since
the last export (in a DAW, or by hand), `--overwrite` replaces their edit without a word. The export manifest of the last
export, `album.export.manifest.json`, lists each file it wrote with its SHA-256, so a changed file can be told apart from
one the export wrote.

## Clarifications

### Session 2026-12-25

- Q: Which files count as changed? → A: A file in DIR with the name of a file this export is about to write, whose SHA-256
  differs from the one the last export's `album.export.manifest.json` lists for that name, or that the manifest does not list
  (or there is no readable manifest). The comparison is by content (SHA-256), never by name alone (reversible lead decision).
- Q: How does the person replace a changed file anyway? → A: They name it: `--replace-changed NAME[,NAME...]`, file names as
  the refusal shows them; only the named files are let through (reversible lead decision).
- Q: Which shared rule is used? → A: MG-4915's `notAsWritten` (shared with MG-4721), restricted to the names this export
  writes, so files the export does not write (a DAW's own files) are neither checked nor touched (reversible lead decision).
- Q: What about `album.export.manifest.json` itself? → A: It is the export's own record and is not checked; MG-1282's
  rules for it stay as they are.

- Q: How do the JSON parameter form (studio's MCP and `--params`) and the studio window pass the names? → A: As the string
  parameter `replace_changed` (comma-separated file names); the window's album export panel does not set it, so a changed
  file there is refused and named like on the command line (reversible lead decision).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - An edited file is never overwritten silently (Priority: P1)

A person exported an album, then edited `01-ignition.mid` in a DAW. They export again with `--overwrite`.

**Why this priority**: their edit would be lost without warning.

**Independent Test**: export, change one byte of one exported file, export again with `--overwrite`; the command is refused,
names the file and every file in DIR is unchanged.

**Acceptance Scenarios**:

1. **Given** DIR holds an earlier export and `01-ignition.mid` was changed since, **When** the person runs
   `studio album export --out DIR --overwrite`, **Then** it exits 7 with `studio.output.exists` and the message (owner
   wording) "'01-ignition.mid' changed since the last export and was kept; nothing was written. Name it with
   --replace-changed to replace it", and every file in DIR keeps its bytes.
2. **Given** the same folder, **When** the person runs it with `--overwrite --replace-changed 01-ignition.mid`, **Then** the
   export replaces it and writes every file as before.
3. **Given** a file with an export's name that the last manifest does not list (or no manifest at all), **When** the
   person exports with `--overwrite`, **Then** it is treated as changed (refused, named, kept).

### User Story 2 - Unchanged files are replaced as before (Priority: P1)

**Independent Test**: export twice with `--overwrite` and no edit; the second export succeeds with the same output as today.

**Acceptance Scenarios**:

1. **Given** DIR holds an unchanged earlier export, **When** `--overwrite` is given, **Then** every file is replaced, the
   output and exit code are as before MG-4478.
2. **Given** DIR also holds files the export does not write (`mix.wav`, a DAW project), **Then** they are neither checked,
   named nor changed.

### Edge Cases

- More than three changed files: the first three (sorted) are named, then "and <N> more".
- A dry run (`--dry-run`) reports the same refusal and writes nothing.
- A name given to `--replace-changed` that is not changed or not written by the export is ignored.
- A link with an export's name counts as changed (links are not followed).
- Without `--overwrite` nothing changes: any existing name is refused as today.
- Saved under other letter case: on a drive that ignores letter case, a program saved a listed file under a name that
  differs only in letter case (`01-Ignition.MID` for `01-ignition.mid`). It is the same file the export would replace, so
  it counts as changed and is refused and kept until it is named with `--replace-changed`; a byte-identical file under
  other letter case is refused too (the conservative choice). On a drive that respects letter case the two names are two
  files and nothing changes (ALB-S5; outside reading of 12-28, finding 3).

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: With `--overwrite`, before writing anything, the export MUST compare each file in DIR whose name it is about to
  write (other than `album.export.manifest.json`) with the SHA-256 the last export's `album.export.manifest.json` lists for
  that name; a file that differs, is not listed, or is not a plain file is changed. A file whose name differs from a listed
  name only in letter case, and that is the same file (the drive ignores letter case), is changed as well (ALB-S5).
- **FR-002**: When any changed file is not named in `--replace-changed`, the export MUST refuse with `studio.output.exists`
  (exit 7), name the changed files (sorted, up to three, then "and <N> more") in the owner wording of Story 1, and write
  nothing, a dry run included. With more than one name the wording is (owner wording) "'<a>', '<b>' [and <N> more] changed
  since the last export and were kept; nothing was written. Name them with --replace-changed to replace them".
- **FR-003**: `--replace-changed NAME[,NAME...]` MUST let exactly the named changed files be replaced.
- **FR-004**: Files whose content equals the manifest's MUST be replaced as before; files the export does not write MUST not
  be read or changed.
- **FR-005**: The comparison MUST be the same shared rule MG-4721 and MG-4915 use (a folder compared with a list of written
  files and their SHA-256), limited to the export's own names, so the three commands cannot drift apart.
- **FR-006** (planted tests): (a, ALB-S1) a changed file is refused and kept; the plant that compares names only
  (a file listed in the manifest counts as unchanged whatever its content) turns it red; (b, ALB-S2) an unchanged export is
  replaced; (c, ALB-S3) `--replace-changed` lets the named file through; the plant that ignores the option turns it red;
  (d, ALB-S4) an unlisted file with an export's name is refused; (e, ALB-S5, Windows and macOS) a listed file saved under
  other letter case on a drive that ignores case is refused as changed and kept (red at 36e3411452, green at bf9b1a1734).

### Key Entities

- **Export manifest**: `album.export.manifest.json`, the last export's list of files with SHA-256 (MG-1282).
- **Changed file**: as FR-001.

## Success Criteria *(mandatory)*

- **SC-001**: In every planted case, 0 changed files lose their content without being named by the person.
- **SC-002**: An unchanged re-export gives the same files and exit code as before.
- **SC-003**: Each planted test goes red without its rule and green with it.

## Assumptions

- `midigenesis_ws album export` is covered by MG-4721 and MG-4458; this id is the studio command only.
- The studio window's album export panel (MG-1414) calls the same command code; its own wording is unchanged.
- The old manifest is read once, before the first write.
