# Feature Specification: A failed second output puts the first one back

**Feature Branch**: `feat/mg-4846-second-file-puts-first-back` (ledger id MG-4846, spec folder `specs/4846-mg-4846-second-file-puts-first-back`)

**Created**: 2026-12-25

**Status**: Draft

**Input**: MG-4846, a lost-work fault that MG-4759 named and left open; allocated by the lead on 25 December.

## Background (facts at 6e68c75260)

Four commands of `midigenesis` can write more than one file and write them one after the other:

| Command | Files, in the order they are written | Exit code when a file cannot be written |
|---|---|---|
| `chart-import` | `--out` chart, `--report` | 6 |
| `midi-export` of a chart | `--out` MIDI, `--occurrences` | 6 |
| `recipes compose` | `--out` MIDI, `--manifest` | 3 |
| `preview` | `--manifest`, `--out` MIDI, `--fit-report` | 3 |

A fifth command, `additive-compare --out FOLDER`, writes several MIDI files into one folder, one after the other. It prints a "wrote" line for
each, so nothing happens without a word, and its files are made by the program and can be made again. It is left as it is.

When a later file of the four cannot be written, the command exits with an error that names only that file. An older file under an earlier output
name has already been replaced, without a backup and without a word. For `chart-import` that can be a chart edited by hand.

## Clarifications

### Session 2026-12-25

Answered by the author with documented defaults (autonomous run); each answer can be changed.

- Q: Is an older file kept as a backup after a successful run? → A: No. An unrelated older file is replaced as documented; only a failed run
  is changed.
- Q: How does the message name the files when nothing changed? → A: "no file was changed", followed by the names of all files of the command
  in brackets, in the order in which they are written.
- Q: Does a refused import still print its report on the standard output? → A: Yes. `chart-import` prints the report before it writes, as
  today; the report describes the import, not the written files.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A chart edited by hand survives a failed import (Priority: P1)

A person imports a MIDI file over an older chart and asks for a report. The report cannot be written. The older chart is as it was, and
the message says so.

**Why this priority**: the chart can hold hours of manual work, and nothing says that it is gone.

**Independent Test**: import over an older chart with a report name that is a folder; the command exits 6 and the chart has its old
bytes.

**Acceptance Scenarios**:

1. **Given** an older chart named by `--out` and a report that cannot be written, **When** `chart-import` runs, **Then** it exits 6, the
   chart has its old bytes, and the message names the report as the file that failed and both files as unchanged.
2. **Given** no file under the `--out` name, **When** the report cannot be written, **Then** no chart is left behind.
3. **Given** both files can be written, **When** it runs, **Then** both hold what they held before this feature and the exit code is 0.

---

### User Story 2 - The same for the three other commands (Priority: P2)

A person writes a MIDI file with its occurrence file, manifest or fit report. If one cannot be written, every older file is as it was.

**Why this priority**: the loss is the same, but these files are usually made by the program and can be made again.

**Independent Test**: for each command, an older first file and a later name that is a folder; the usual exit code and the old bytes.

**Acceptance Scenarios**:

1. **Given** older files under the names of `--out` and `--occurrences`, **When** `midi-export` of a chart cannot write the occurrence
   file, **Then** it exits 6 and the MIDI file has its old bytes.
2. **Given** the same for `recipes compose` with `--manifest`, **When** the manifest cannot be written, **Then** it exits 3, the MIDI file
   has its old bytes and the command does not print that it wrote a file.
3. **Given** `preview` with `--manifest`, `--out` and `--fit-report`, **When** any later file cannot be written, **Then** it exits 3 and the
   files before it have their old bytes.

### Edge Cases

- A file cannot be put back: the message lists the new files, the files that are as before and where the earlier content is kept.
- All files are in place but the disk does not confirm it: the message says so, says that all files are new and names them, and the exit code
  is that of a failed write, as today.
- One output only: it is written as before; the message after a failure says that no file was changed.
- The program is killed between two files: each name holds a whole file, old or new, as MG-4759 describes.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: `chart-import` MUST write its chart and its report together: when one cannot be written, an older file under either name has
  its old bytes and a file that did not exist is not left behind.
- **FR-002**: The same MUST hold for `midi-export` of a chart (`--out`, `--occurrences`), `recipes compose` (`--out`, `--manifest`) and
  `preview` (`--manifest`, `--out`, `--fit-report`).
- **FR-003**: The message MUST name the file that failed and the state of every file of the command: "no file was changed" with the names of
  all files in brackets, "all files are new" with the names when only the disk's confirmation is missing, or, when putting back
  failed, each file that is new, each that is as before and where the earlier content is kept.
- **FR-004**: The exit codes of a failed write MUST stay (6 for `chart-import` and `midi-export`, 3 for `recipes compose` and `preview`).
- **FR-005**: After a failed write a command MUST NOT print that it wrote a file.
- **FR-006**: The files, the standard output and the messages of a successful run MUST stay as they are. An unrelated older file is
  replaced without a question, as documented.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: For each of the four commands and each later file that cannot be written, 100% of the older files have their old bytes.
- **SC-002**: The message of every such run names all files of the command.
- **SC-003**: The existing tests of the four commands pass unchanged.
- **SC-004**: With today's order put back in one command, the test of that command fails; one planted fault for each command.

## Assumptions

- Depends on the way of writing a set of files that MG-4754 brings.
- The MIDI report that `recipes compose` printed although the manifest failed (MG-4193) described a written MIDI file. After this feature
  no such file exists then, so that report is not printed in this case.
- `render --ab` already puts both files back and is not changed. Inputs are protected by MG-4755.
- No network, provider or privacy behaviour is touched.
