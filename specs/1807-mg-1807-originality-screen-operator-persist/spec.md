# Feature Specification: Copy-only private backup with listed exclusions

**Feature Branch**: `feat/g-originality-perf`

**Created**: 2026-12-20

**Status**: Draft

**Input**: MG-1807 (CAP-0310; actor operator, artifact originality screen, "persist"; nearest MG-567). Ledger AC-1: "The
backup copies only and never mirrors, purges or deletes at the destination. It excludes key and token files by name and
type, files over 90 MB, the sealed set and key paths, matching by path without opening sealed folders, and lists each
exclusion. Tests use stand-ins. Committing and pushing the private repository stays the owner's step".

## Clarifications

### Session 2026-12-20

- Q: Are version-control folders (such as a .git folder) inside the source copied? → A: No; any folder named .git is left out as `vcs` without being entered, so the backup never writes into the destination's repository data (FR-005).
- Q: Does a run that finds conflicts end with an error? → A: No; conflicts are listed and the run ends normally (exit 0); only refusals (bad paths, sealed source) and copy failures end with an error (FR-002, Edge Cases).
- Q: Where does the result go? → A: To standard output (plain text, or the tool's JSON envelope with --json); the backup writes no report file into either folder (FR-006).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Persist working files into a private checkout without losing or leaking anything (Priority: P1)

The operator keeps screening reports, run records and other working files in a working folder and wants a copy in a
local checkout of a private repository. They run one backup command naming the source folder and the destination
checkout. It copies new files, leaves identical ones alone, never deletes, purges or overwrites anything at the
destination, and never copies key or token files, files over 90 MB, the sealed set or key folders. It lists every file
or folder it left out and why. It does not commit or push: that stays the owner's step, and the result says so.

**Why this priority**: it is the whole AC; a mirror-style backup can delete the only copy of work, and a careless copy
can put keys or sealed material into a repository.

**Independent Test**: plant a source folder with ordinary files, stand-in key and token files, a stand-in large file, a
stand-in sealed folder and a stand-in key folder, and a destination with an extra file and a differing file; run the
backup; the destination keeps its extra and differing files, gains only the ordinary new files, and the result lists
each exclusion and the conflict.

**Acceptance Scenarios**:

1. **Given** a destination holding a file that the source lacks, **When** the backup runs, **Then** that file is still
   there afterwards (no mirror, purge or delete).
2. **Given** a destination file with the same path as a source file but different content, **When** the backup runs,
   **Then** the destination file is unchanged and the result lists it as a conflict.
3. **Given** a destination file identical to the source file, **When** the backup runs, **Then** it is left alone and
   counted as unchanged.
4. **Given** source files whose name or type marks them as a key or token, **When** the backup runs, **Then** none is
   copied and each is listed with the reason `key_or_token`.
5. **Given** a source file over the size limit (90 MB by default), **When** the backup runs, **Then** it is not copied
   and is listed with the reason `over_size_limit` and its size.
6. **Given** a source folder whose path marks it as part of the sealed set, or as a key folder, **When** the backup runs,
   **Then** the folder is listed once (`sealed` or `key_path`), nothing inside it is copied, and it is not entered (no
   file in it is listed, read or opened).
7. **Given** a completed backup, **When** the result is shown, **Then** it states that committing and pushing the
   private repository is the owner's step, and no repository command was run.
8. **Given** the dry-run option, **When** the backup runs, **Then** the same lists are produced and nothing is written.

### Edge Cases

- Destination equal to the source, inside it, or containing it: refused before anything is copied.
- Destination does not exist: refused (the checkout must exist; the backup never creates a repository).
- Source path itself inside the sealed set or a key folder: refused before anything is read.
- Symbolic links or other non-regular entries: not followed or copied; listed with reason `not_regular`.
- A copy that fails part way: the partial file is not left behind; the failure is listed and the run ends with an error
  after listing what was done.
- Size limit option: may only lower the limit (1 to 90 MB), never raise it.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The backup MUST only add files at the destination; it MUST NOT delete, move, purge, rename or overwrite any
  destination file.
- **FR-002**: A source file whose destination path exists with identical bytes MUST be counted as unchanged; with
  different bytes it MUST be listed as a conflict and left as it is.
- **FR-003**: Files MUST be excluded as `key_or_token` by name and type: the key and certificate types (.key, .pem,
  .pfx, .p12, .ppk, .jks, .keystore, .kdbx, .gpg, .asc), environment files (.env and .env.*), SSH identity names
  (id_rsa, id_dsa, id_ecdsa, id_ed25519 and their .pub forms) and any name containing token, secret, password,
  credential, apikey, api_key or api-key (letter case ignored).
- **FR-004**: Files over the size limit (default 90 MB = 94,371,840 bytes; option may lower it to 1..90 MB) MUST be
  excluded as `over_size_limit`, with the size listed.
- **FR-005**: Folders MUST be excluded by path, without being entered: any folder whose name contains "holdout" (the
  sealed set) as `sealed`, and any folder named .ssh, .gnupg, keys, secrets or credentials (letter case ignored) as
  `key_path`, and any folder named .git as `vcs`.
- **FR-006**: Every exclusion and conflict MUST be listed with its path relative to the source and its reason; the
  result also gives counts of copied, unchanged, conflicts and excluded. The result goes to standard output only; no report file
  is written. Conflicts do not make the run fail. A file that matches more than one rule is listed once, with
  the first reason in this order: not_regular, key_or_token, over_size_limit.
- **FR-007**: The backup MUST NOT run any repository command; the result MUST state that committing and pushing stays
  the owner's step.
- **FR-008**: A dry run MUST produce the same lists and write nothing.
- **FR-009**: The backup MUST be offline and make no network connection; tests MUST use planted stand-ins only (no real
  keys, no sealed data, no dataset).

### Key Entities

- **Backup result**: source and destination, dry_run, counts, copied list, conflicts list, excluded list
  [{path, reason, bytes?}], owner_step note.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: In the planted test, 0 destination files are deleted or changed, and every ordinary new file is copied.
- **SC-002**: 100% of planted stand-in keys, tokens, large files, sealed folders and key folders are excluded and listed
  with the right reason; 0 of them reach the destination.
- **SC-003**: No file inside a planted sealed or key folder appears in any list.
- **SC-004**: The result always carries the owner-step statement.

## Assumptions

- The destination is an existing local checkout of the owner's private repository; the owner commits and pushes.
- "Sealed set" means the holdout folders (any folder name containing "holdout"), as for the evidence tool's other
  refusals.
- The originality screen's working outputs are ordinary files in the source folder; no screening logic changes here.
