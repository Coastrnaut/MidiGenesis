# Feature Specification: Deep-path archive export works or refuses up front

**Feature Branch**: `feat/mg-1246-1283-portability-export` (group G-G)

**Created**: 2026-12-12

**Status**: Draft

**Input**: MG-1282 (source group PG-59; G-R8-10 shard2 diagnosis, cand/g-r8-10-fix a9ca8b445). `studio export --format
archive` on a deep project path either works or refuses up front with one named code before writing anything.
Nearest: MG-355, MG-624, MG-676, MG-1139 (archive staging beside the target or in the temporary folder).

## Clarifications

### Session 2026-12-12

Autonomous run (lead standing rule): each question resolved with the recommended default.

- Q: Which branch of the acceptance ("works" or "refuses up front") is taken? → A: Refuses up front with `ws.archive.path_too_long`; long-path support depends on a machine-wide setting the product does not control (Assumptions).
- Q: How is "byte-identical to the short-path archive" verified when the archive id and time differ per export? → A: With the request's fixed clock (`--clock`, as the MG-752 parity tests pin it) the manifest entries (names, sizes, sha256) are compared; the archive id has a random part by design (MG-353), so whole-file bytes are not compared.
- Q: Where is the planted deep project test run? → A: A CTest (`cli.archive_deep_path`) that creates a project below a working folder padded to about 130 characters with TEMP/TMP pointed at an equally deep folder, runs `midigenesis_ws studio export --format archive`, and lists the target and temporary folders afterwards; on Linux and macOS it asserts the export succeeds (no limit).
- Q: What exit code does the refusal use? → A: The studio refusal class (`kExitRefused`), mapped explicitly; the code is new so no existing caller changes.

## Background

Gate G-R8-10 measured the portable-archive export from a project below a padded working folder (WORK): up to 116
characters it ran; at 118..124 it failed midway on Windows, at different steps depending on the exact depth (the
backup snapshot write, `ws.store.permission`, or an extracted read-back file, `ws.archive.io`), because some file the
export writes crossed the 260-character Windows path limit even after MG-1139 moved the staging folder to the
temporary folder (the test's temporary folder was itself below WORK).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A deep export is refused before anything is written (Priority: P1)

A person exports a song workspace as a portable archive from a deeply nested folder. If the export cannot write every
file it needs within the platform's path limit, it stops before writing anything and says, with one named code, that
the path is too long and how many characters are needed.

**Why this priority**: A midway failure with a misleading I/O or permission message wastes time and may leave
half-written files.

**Independent Test**: Plant a project at a working folder of about 130 characters (temporary folder also deep), export
an archive; the command refuses with `ws.archive.path_too_long`, and no staging folder, partial file or archive is
left.

**Acceptance Scenarios**:

1. **Given** a planted project whose target folder and temporary folder are both so deep that the deepest export file
   would reach 260 characters, **When** `studio export --format archive` runs on Windows, **Then** it exits with the
   refusal code for `ws.archive.path_too_long`, and the message names the path length, the limit and the folder.
2. **Given** that refusal, **When** the target folder and the temporary folder are listed, **Then** no
   `.mgarchive-staging-*`, `.partial-*`, `.mga-*` entry and no `.mgarchive` file exists, and the workspace is unchanged.
3. **Given** the same project below a short working folder, **When** exported, **Then** the export succeeds as before.

---

### User Story 2 - Export still works wherever it can (Priority: P1)

**Independent Test**: A project whose target folder is deep but whose temporary folder is short exports successfully
(MG-1139), and its archive reads back the same as an archive of the same project from a short path.

**Acceptance Scenarios**:

1. **Given** a deep target folder and a short temporary folder, **When** exported, **Then** the export succeeds and the
   archive's manifest entries (names, sizes, hashes of the snapshot database and renders) equal those of the same
   project exported from a short path, except the archive id and creation time, which are per-export by design.

### Edge Cases

- On Linux and macOS (no 260-character limit) the up-front check never refuses.
- The limit check counts the deepest file the export writes: the backup snapshot's journal in staging, the read-back
  copies (snapshot, renders, assets) and the partial file beside the target; asset names and renders are included.
- The archive name itself being too long is covered by the same code.
- A depth just under the limit exports; one just over refuses (boundary pinned in the test).
- Other failures (disk full, a real permission failure on a short path) keep their codes and the existing staging
  cleanup; only path-length causes use the new code.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Before creating any staging folder or partial file, the archive export MUST compute the longest path it
  will write (target folder or temporary folder for staging, as MG-1139 chooses; partial file beside the target) and,
  when that would reach the platform path limit, refuse with `ws.archive.path_too_long`.
- **FR-002**: The refusal message MUST name the cause in plain words: the path would be N characters, the limit is 259,
  and the folder to move the project or archive to a shorter path.
- **FR-003**: On refusal nothing is written: no staging folder, partial file, archive or backup folder.
- **FR-004**: Every export that passes the check MUST complete without a path-length failure at any later step (the
  check's depth bound covers every file the export writes).
- **FR-005**: `ws.archive.path_too_long` MUST map to the refusal exit class of the studio command family.
- **FR-006**: Exports that succeed today MUST give the same archive content as before (no format change).

- **FR-007**: With `--overwrite` an existing archive MUST stay byte for byte as it was until the new archive has been
  written beside it and read back; only then is it replaced, in one step. Every refusal or failure before that step,
  and a process killed before it, leaves the old archive in place.
- **FR-008**: When the archive is in place but its export manifest was not saved (the save failed), the command MUST fail, say that the archive was written but its manifest was not,
  and remove an old manifest that describes the replaced archive; if that removal fails the message says so. The old
  manifest is never removed before the replace.
- **FR-009**: A failed replace MUST carry the system's reason (for example that another program has the file open).
- **FR-010**: The help text of exit 7 and the contract MUST name the too-long-path refusal.
- **FR-011**: A save that put its file in place but could not flush the folder (Linux and macOS only) MUST have its own
  code, distinct from a failed replace, in the shared save routines for text and for MIDI files.
- **FR-012**: The export MUST NOT remove a manifest unless its bytes are those that were there before the export wrote
  anything. When the manifest found is not the old one, it stays and the message says so.
- **FR-013**: The message of FR-008 MUST name the manifest by its file name only, never by a full path, and MUST NOT
  say that the original was preserved.
- **FR-014**: FR-008, FR-012 and FR-013 MUST hold for every `studio export` format, also when
  a written package cannot be read back, and for `studio album export`,
  also when only some of its files were written before a failure (the message then says part of the album).
- **FR-015**: An archive export without `--overwrite` MUST NOT replace a file, also one that another program writes just
  before the archive gets its name: the check and the naming are one system step. On a disk that has no such step the
  export MUST refuse with a message that says so, and leave nothing behind.
- **FR-016**: A new archive MUST be flushed to the device before it gets its name, and the naming itself after that, on
  Windows, Linux and macOS, also without `--overwrite`. When the file cannot be flushed, it gets no name and the export
  fails.
- **FR-017**: A folder that cannot be opened or flushed MUST NOT fail a `studio` command whose file is in place, nor stop
  the files that follow: the export writes its manifest, succeeds, and gives one warning that the files may be missing
  after a power loss, with the system's reason. The studio window says the same after an archive export.
- **FR-018**: A disk that does not support a folder flush counts as flushed, without a warning. The system errors that
  mean this are named one by one: EINVAL, ENOTSUP, EOPNOTSUPP and ENOSYS. Every other error is FR-017.
- **FR-019**: On a disk that can name a file neither by a rename that never replaces nor by a hard link (FR-015), the
  export MUST refuse before it builds the archive, and the command's message MUST name `--overwrite` as a way out.

### Key Entities

- **Deepest export path**: the longest absolute path among the files an archive export writes.
- **ws.archive.path_too_long**: the one refusal code for a path-length limit.

## Success Criteria *(mandatory)*

- **SC-001**: The planted ~130-character project refuses with exactly one code, `ws.archive.path_too_long`, 0 leftover
  entries.
- **SC-002**: Short-path and deep-target-with-short-temporary exports succeed with equal manifest entries.
- **SC-003**: Over a sweep of working-folder depths, every run either succeeds or refuses up front; 0 midway I/O or
  permission failures.
- **SC-004**: After a refused `--overwrite` export the old archive and its manifest have their old bytes and the folder
  has no new entry; after one that fits, the archive is the new one and nothing else is left.
- **SC-005**: With a planted folder-flush failure on the manifest save, the manifest in the folder lists the new file's
  SHA-256 and is still there after the command. With the old manifest held open by another program (Windows), the
  message says it could not be removed, names no folder and does not say that the original was preserved.
- **SC-006**: A planted file that appears just before the archive gets its name has its own bytes after the command, on a
  disk with and without hard links.
- **SC-007**: With a planted folder-flush failure on the archive, on a song file, on every album file or on a manifest,
  the command exits 0 with exactly one warning, and the manifest in the folder lists the new files.

## Assumptions

- "Works (Windows long paths)" is not taken: long-path support depends on a machine-wide setting and an application
  manifest the product does not control, so the deterministic up-front refusal is the chosen branch of the acceptance.
- The 259-character limit (MAX_PATH without the terminator) applies only on Windows, as in MG-1139.
