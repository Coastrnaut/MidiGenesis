# Feature Specification: Export refuses a format that does not match the file name (MG-1787)

**Feature Branch**: `feat/spec-ahead-9`

**Created**: 2026-12-22

**Status**: Draft

**Input**: MG-1787 (source CAP-0300, actor operator, artifact exported MIDI or package). AC-1: refuse an export format that does
not match the file extension: a mismatched extension exits 2 and the target is absent. Test
`backlog.cap_0300.ac01_refuse_export_format_not_matching_fi` (fail, planted `cli-ws-export-output`: the refuse step is skipped,
so "mismatched extension exits 2; target absent" does not hold).

Context found in the code: `midigenesis_ws export DIR --out FILE [--format mid|mgproj|json|archive]` (src/cli_ws/ws_cli.cpp
`cmdExport`) guesses the format from the extension when `--format` is missing, and refuses an archive whose name does not end
with `.mgarchive`. With `--format mid --out song.mgproj` it writes MIDI bytes into a file named `.mgproj` today.

## Clarifications

### Session 2026-12-22

Answered with documented, reversible defaults (autonomous spec-ahead run, no owner question).

- Q: Is a missing or unknown extension refused, or only another format's extension? → A: Refused: the rule is "the last
  extension is one of the format's own", which is simpler to read and leaves no misleading names; a script that wants another
  name renames the file afterwards.
- Q: How many mismatched pairs does the test cover? → A: All 15: for each of the four formats, every accepted extension of the
  other three (mid 3, mgproj 4, json 4, archive 4), plus the no-extension and `.txt` cases.
- Q: What exactly is the planted fault `cli-ws-export-output`? → A: The test holds the acceptance verdict as a function of
  (format, target, exit, target-after); it judges the real command, and a planted run of the same cases where the refuse step
  is skipped (the bytes are written as the command did before this feature, by `--format` without the check, simulated in the
  test). The verdict must pass on the first and fail on the second. No switch in the product.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A wrong extension is refused before anything is written (Priority: P1)

An operator scripts `midigenesis_ws export ws --format mid --out take.mgproj` by mistake. The command refuses with exit 2,
names the format and the extensions it accepts, and writes nothing, so no file holds bytes of another format under a misleading
name.

**Why this priority**: a MIDI file named `.mgproj` (or the reverse) opens as a broken project or a broken MIDI file later, far
from the command that made it.

**Independent Test**: run the export with each format against each other format's extension; every run exits 2 and the target
does not exist afterwards; matching pairs still write.

**Acceptance Scenarios**:

1. **Given** a workspace and no file at `out/take.mgproj`, **When** `export ws --format mid --out out/take.mgproj` runs,
   **Then** it exits 2, prints `ws.cli.usage` with the accepted extensions `.mid, .midi`, and `out/take.mgproj` does not exist.
2. **Given** an existing `out/take.json` and `--overwrite`, **When** `export ws --format mid --out out/take.json --overwrite`
   runs, **Then** it exits 2 and `out/take.json` keeps its bytes.
3. **Given** `--format mid --out out/take.MID`, **When** the export runs, **Then** it writes the MIDI file (extensions match
   without regard to letter case).
4. **Given** no `--format`, **When** the export runs with a known extension, **Then** it behaves as before (the format is taken
   from the extension).
5. **Given** `--json`, **When** a mismatch is refused, **Then** stdout holds `{"ok": false, "error": {"code": "ws.cli.usage", ...}}`
   and the exit status is 2.

### Edge Cases

- No extension (`--format mid --out take`): refused with exit 2 (the name does not end with an accepted extension).
- An unknown extension (`--format json --out take.txt`): refused with exit 2.
- A name with several dots (`take.v2.mid`): only the last extension counts; accepted for mid.
- The mismatch check runs before the exists, inside-workspace and missing-folder checks, so its result never depends on the disk.
- `--format archive` with a non-`.mgarchive` name keeps its current refusal text and exit 2.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: When `--format` is given, `midigenesis_ws export` MUST refuse with exit 2 (`ws.cli.usage`) a target whose last
  extension (case-insensitive) is not one of that format's extensions: mid `.mid`/`.midi`, mgproj `.mgproj`, json `.json`,
  archive `.mgarchive`.
- **FR-002**: The refusal MUST name the format and its accepted extensions, and MUST say nothing was written; the one exception
  is the existing archive refusal, which keeps its text ("the name of an archive must end with .mgarchive") so its output does
  not change.
- **FR-003**: A refused export MUST leave the target path absent, or, when it existed, byte-identical.
- **FR-004**: The check MUST run before any file system access for the target (exists, folder, workspace open).
- **FR-005**: Matching pairs and exports without `--format` MUST behave and write exactly as before (same bytes, same output).
- **FR-006**: The test MUST include the planted fault `cli-ws-export-output`, a copy of the decision with the refuse step
  skipped, and show that the acceptance verdict fails on it.

### Key Entities

- **Format extension table**: format name → accepted extensions; one table used both to guess a format and to check one.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: All 15 mismatched format/extension pairs of the four formats, plus no extension and `.txt`, exit 2 with the target
  absent (17 of 17).
- **SC-002**: All 5 matching pairs (`.mid`, `.midi`, `.mgproj`, `.json`, `.mgarchive`) still write (5 of 5).
- **SC-003**: With the planted fault, at least 1 mismatched pair writes a file, so the verdict fails (1 of 1 runs).
- **SC-004**: 0 exported bytes change for matching pairs.

## Assumptions

- Only `midigenesis_ws export` takes a file name and a format; `studio export`, `album export` and the bundle exports take a
  folder and choose file names themselves, so they are not in scope.
- Exit 2 is the existing usage exit code (`kExitUsage`) of the workspace CLI.
- Stored projects and songs are not touched by this feature.
