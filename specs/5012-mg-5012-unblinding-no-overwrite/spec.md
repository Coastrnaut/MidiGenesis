# Feature Specification: A second unblinding never replaces a listening result (MG-5012)

**Feature Branch**: `feat/mg-5012-unblind-no-overwrite`
**Created**: 2026-12-26
**Status**: Draft
**Input**: Lead brief 2026-12-25 (research, ruling 363): "A second unblinding overwrites results.csv and counts.json without
asking (studio_listen_sheet.cpp:347-348) ... refuse when either file exists and differs, name the file, and write under a
new name only when asked. Both files are written, or neither. Test, plant, made-up sheets only; no real listening folder is
opened. It comes before MG-3980."

## Background

`studio listen unblind` reads the person's returned listening sheet, joins it with the packet's key and writes two files into
the key folder: `results.csv` (one line per item) and `counts.json` (the counted result). Today a second unblinding (for
example with a wrong or edited sheet, or a sheet of another session) replaces both files without a word, so the owner's real
listening result can be lost. There is no copy elsewhere.

## Clarifications

### Session 2026-12-26

- Q: MG-4917 lets `--overwrite` replace earlier results of `listen unblind`; which rule counts for this command? → A: Ruling 363 (lead, 2026-12-26): a different result is never replaced. `listen unblind` is the named exception to `--overwrite`: it refuses the option (`listen.usage`, exit 2) and points to `--save-as`. The one refusal code for a different result is MG-4917's `studio.output.exists` (exit 7), and MG-4917's check that no result file is one of the run's own inputs (`studio.usage.output_is_input`, exit 2) stays.
- Q: What is left when putting the files in place fails half way (judge, 2026-12-26)? → A: Nothing of this run. Both files are first written in full beside their targets and then put in place as one set; when that fails, what was put in place gets its earlier content back and new files are removed, the refusal (`listen.io`) says that no file was changed, and an earlier pair stays byte for byte. A folder with a result file's name is refused as "not a file", and an existence check that cannot answer refuses; neither writes anything.
- Q: When one result file already holds this run's exact bytes and the other is missing, is the missing one written? → A: Yes; it completes the pair (FR-003). Only a file with different bytes refuses.
- Q: Does the command's JSON parameter form (the catalog's `params`, used by `studio run` steps; there is no MCP tool for it) get the same new-name choice? → A: Yes; `save_as`, with the same refusal code and sentence as `--save-as`.
- Q: If the first file of a pair was written and the second write fails, and removing the first also fails, what is said? → A: The refusal names both files and says the first one must be removed by hand; nothing is retried.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A different result is refused and the kept files are named (Priority: P1)

The owner (or research on the owner's behalf) has unblinded a sheet once. Later an unblinding runs again in the same key
folder with a result that differs. Nothing in the key folder changes; the refusal names the file that already holds a
different result and says how to keep the new one under its own name.

**Why this priority**: The listening result is the only record of the owner's listening; losing it cannot be undone.

**Independent Test**: In a temporary folder with a made-up packet and two made-up sheets that give different counts: unblind
sheet 1, then unblind sheet 2. The second run is refused with a named file; both files keep the bytes of the first run.

**Acceptance Scenarios**:

1. **Given** a key folder whose `results.csv` and `counts.json` came from sheet 1, **When** sheet 2 (a different result) is
   unblinded there, **Then** the command is refused with the code `studio.output.exists`, the message names
   `results.csv` (the first file that differs) and says that nothing was written and that `--save-as NAME` keeps the new
   result under its own name, and both files keep their earlier bytes.
2. **Given** a key folder that holds only `counts.json` from sheet 1 (results.csv removed by hand), **When** sheet 2 is
   unblinded, **Then** the command is refused, the message names `counts.json`, and no `results.csv` is written (both or
   neither).
3. **Given** a key folder that holds only a `results.csv` whose bytes equal what sheet 2 gives and a `counts.json` that
   differs, **When** sheet 2 is unblinded, **Then** it is refused naming `counts.json`, and nothing is written.

---

### User Story 2 - The same result again changes nothing (Priority: P1)

Unblinding the same sheet again (for example to check it) gives the same two files. That run succeeds, reports the same
hashes and leaves the files' bytes and modification times as they are.

**Why this priority**: Re-checking a result is routine and must not look like a failure, nor rewrite the record.

**Independent Test**: Unblind sheet 1 twice; the second run succeeds with the same `counts_sha256` and `results_sha256`, and
the files' bytes are unchanged.

**Acceptance Scenarios**:

1. **Given** a key folder holding sheet 1's two files, **When** sheet 1 is unblinded again, **Then** the command succeeds,
   reports the same two hashes and says the result was already there (`"written": false`), and neither file is rewritten.

---

### User Story 3 - A new result kept under its own name, only when asked (Priority: P2)

The person asks to keep the new result beside the old one: `--save-as NAME` writes `results-NAME.csv` and `counts-NAME.json`
in the key folder. The same rules hold for those names: a different result already under that name is refused, the same
result changes nothing, and both or neither are written. The plain `results.csv` and `counts.json` are never touched by a
run with `--save-as`.

**Why this priority**: It is the only way to keep a second result; without it the refusal would block real work.

**Independent Test**: After sheet 1, unblind sheet 2 with `--save-as second`; both new files exist with sheet 2's result,
the plain files keep sheet 1's bytes. A third run with sheet 1 and `--save-as second` is refused naming
`results-second.csv`.

**Acceptance Scenarios**:

1. **Given** sheet 1's files in the key folder, **When** sheet 2 is unblinded with `--save-as second`, **Then**
   `results-second.csv` and `counts-second.json` hold sheet 2's result, the plain files keep their bytes, and the output
   names the two files written.
2. **Given** that state, **When** sheet 1 is unblinded with `--save-as second`, **Then** it is refused with
   `studio.output.exists` naming `results-second.csv`, and nothing changes.
3. **Given** any key folder, **When** `--save-as` names something other than 1 to 40 letters, digits, `-` or `_` (for
   example `../x`, `a b`, empty or `results`), **Then** it is refused with `listen.usage` before anything is read or written.

### Edge Cases

- The first unblinding in an empty key folder writes both plain files as today (unchanged behaviour and bytes).
- Putting the files in place fails half way (for example the disk is full when the second file goes in): nothing of this
  run is left (no cut-off file, no working file), an earlier pair stays byte for byte, and the refusal (`listen.io`) says
  that no file was changed; the next run with the same sheet then writes both. If giving a file its earlier content back
  fails too, the refusal says which files are new, which are as before, and where the earlier content is kept; nothing
  is retried.
- A folder with a result file's name is refused as "not a file", and an existence check that cannot answer is refused;
  nothing is written in either case.
- `--overwrite` is refused (`listen.usage`, exit 2) before anything is read and points to `--save-as`; this command is the
  named exception to MG-4917's `--overwrite`.
- A result file that is one of the run's own inputs (for example the sheet saved as `results.csv`) is refused with
  `studio.usage.output_is_input` (exit 2), as MG-4917 defined.
- All refusals that exist today (forbidden path, changed sheet, packet id, of-record with a synthetic sheet, sheet errors,
  changed limitation text) keep their codes and come before this check, so they still write nothing.
- The comparison is by exact bytes; a file that differs only in line endings differs.
- The command never opens any folder other than the given key folder and sheet; tests use made-up packets and sheets in a
  temporary folder only.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Before writing, the unblinding MUST compare each of its two result files with any file of the same name in
  the key folder. If either exists with different bytes it MUST refuse with code `studio.output.exists`, name the first
  differing file (results file first, then counts file), say that nothing was written and how to keep the result under
  another name, and write nothing.
- **FR-002**: If both target files exist with exactly the bytes this run would write, the run MUST succeed without
  rewriting either file and MUST report `"written": false` with the same two hashes as before.
- **FR-003**: Otherwise it MUST write the files that are missing so that afterwards both exist with this run's bytes
  (both or neither: all are prepared beside their targets and put in place as one set; when that fails nothing of this
  run is left and the refusal says no file was changed) and report `"written": true`.
- **FR-003a**: `--overwrite` (parameter `overwrite`) MUST be refused with `listen.usage` before anything is read, pointing
  to `--save-as`; MG-4917's own-input refusal (`studio.usage.output_is_input`) MUST stay for this command.
- **FR-004**: An optional `--save-as NAME` (parameter `save_as`) MUST direct the two files to `results-NAME.csv` and
  `counts-NAME.json` in the key folder, with FR-001..003 applied to those names; it never touches the plain names.
  NAME MUST be 1 to 40 characters of letters, digits, `-` and `_`, and not `results` or `counts`; anything else is refused
  with `listen.usage` before anything is read.
- **FR-004a**: The command's parameter schema (catalog `params`) MUST take the same choice as `save_as` and give the same
  refusal code and sentence as `--save-as`; the catalog output schema gains `written`, `results_file` and `counts_file`.
- **FR-005**: The output MUST name the two result files of the run (`results_file`, `counts_file`, names only, inside the
  key folder).
- **FR-006**: All existing refusals keep their codes, exit statuses and order, and the first unblinding into an empty key
  folder writes the same bytes as before.
- **FR-007**: The checks are proven with made-up packets and sheets in a temporary folder only; no real listening folder
  is opened by any test.

### Key Entities

- **Key folder**: the packet's key folder given by `--key-dir`; holds the key and the result files.
- **Result pair**: `results[-NAME].csv` and `counts[-NAME].json`, written together.

## Success Criteria *(mandatory)*

- **SC-001**: In the made-up test, 0 bytes of the first result change after any refused or repeated unblinding (every
  refused case of US1 and US3 compared byte for byte).
- **SC-002**: A refusal names the differing file in 100% of the refused test cases.
- **SC-003**: A repeated identical unblinding succeeds and rewrites 0 files.
- **SC-004**: With `--save-as`, the earlier result stays and the new one is kept, both readable afterwards.

## Assumptions

- The refusal uses exit status 7, like the other state refusals of `listen unblind` (`listen.sheet_changed`,
  `listen.packet_id`).
- New visible wording (the refusal sentence, the `--save-as` help) is a default listed for the owner; it is neither consent
  nor privacy wording.
- MG-3980 builds on this behaviour and is not part of this feature.
- The plain-name first write keeps today's bytes, so no frozen or golden hash changes.
