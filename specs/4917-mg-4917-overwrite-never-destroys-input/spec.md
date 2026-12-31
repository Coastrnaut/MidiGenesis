# Feature Specification: --overwrite never destroys what is being read

**Feature Branch**: `feat/mg-4917-overwrite-never-destroys-input`

**Created**: 2026-12-25

**Status**: Draft

**Input**: The four rows that MG-4755 left open in its table of commands. "`--overwrite` naming an input: the flag says yes to replacing an output, not to
destroying what is being read. Then the listening results on a repeated run, the audibility job folders and the range variant."

## Background

MG-4755 made the `midigenesis` commands refuse an output that is one of their inputs. The `studio` commands refuse an existing output without
`--overwrite`. With the flag they replace it, also when it is the song, a list or a song of the list that the same command reads. Three
commands write files under fixed or derived names without any question: `studio listen unblind`, `studio audibility plan` and
`studio range variants`. A person's own file under such a name is replaced.

## Clarifications

### Session 2026-12-25

- Q: What does an output that is an input give without `--overwrite`? → A: The new refusal as well. The earlier one advised `--overwrite`, which would now be refused.
- Q: Does a repeated run with the same result need `--overwrite`? → A: No for the three commands with fixed names: a file that already has the right content
  is left alone, so a repeated run works as before.
- Q: Does `audibility plan` get `--overwrite`? → A: No. A cell id fixes the content of its job files, so a file with other content is not the command's own. The person moves
  it away or chooses another root.
- Q: May `range gate --append FILE --out FILE` name one file? → A: Yes. The command adds a record and keeps the others; this is how the gate file grows.

### Session 2026-12-26

- Q: Does `--overwrite` replace earlier results of `studio listen unblind`? → A: No (lead 2026-12-26, research ruling 363, MG-5012): `listen unblind` is the named
  exception. `--overwrite` is refused there with `listen.usage` (exit 2) before anything is read; `--save-as NAME` keeps a second result as `results-NAME.csv` and `counts-NAME.json`.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - The file a studio command reads survives --overwrite (Priority: P1)

A person repeats a command from the history with `--overwrite` and puts the name of the song, or of the list, into `--out`.

**Why this priority**: the input can be the only copy, and nothing can bring it back.

**Independent Test**: run the commands with an output that is an input; compare every file byte for byte.

**Acceptance Scenarios**:

1. **Given** `song.mid`, **When** `studio snapshot --input song.mid --out song.mid --overwrite` is run, **Then** it exits 2, names both, writes nothing.
2. **Given** a list that names `song.mid`, **When** `studio metrics batch --list list.txt --out song.mid --overwrite` is run, **Then** the same, before the
   scoring; also when only the second output (`--coverage`) is an input.
3. **Given** a hard link to the song, **When** the output names the link, **Then** the same.
4. **Given** a script for `studio run`, **When** a line of it names the script as its output, **Then** the line is refused and the script stays.
5. **Given** an unrelated older table, **When** the command is run with `--overwrite`, **Then** the table is replaced as before.

### User Story 2 - Notes in the listening results survive (Priority: P1)

**Why this priority**: the results of a listening session are read and annotated by a person; the session cannot be repeated.

**Independent Test**: join a sheet with its key twice, with an edit in between.

**Acceptance Scenarios**:

1. **Given** the results of an earlier run, **When** the same run is repeated, **Then** it succeeds and the files are unchanged.
2. **Given** results with other content, **When** the command is run, **Then** it exits 7, names the file, and both files are unchanged.
3. **Given** the same, **When** it is run with `--overwrite`, **Then** it is refused with `listen.usage` (exit 2), points to `--save-as`, and both files are unchanged (the named exception, MG-5012).
4. **Given** the returned sheet kept as `results.csv` in the key folder, **When** it is run, **Then** it exits 2 with `studio.usage.output_is_input` and the sheet stays.

### User Story 3 - My files in a job folder or a variant folder survive (Priority: P2)

**Why this priority**: private research tools; the files can mostly be made again.

**Independent Test**: put a file under each derived name, run the command, compare.

**Acceptance Scenarios**:

1. **Given** other content under the name of a job file or a mix copy, or a file that is no plan under `plan.json` or `jobs.tsv`, **When** `studio audibility plan` is run, **Then** it exits 7, names the
   file and writes nothing.
2. **Given** an earlier plan, **When** the same plan is made again, **Then** it succeeds and changes nothing; with only a new permit it succeeds and keeps no copy; when an
   earlier `plan.json` or `jobs.tsv` was edited or names other cells, it succeeds, keeps that file under a new name and tells the name.
3. **Given** a variant file with other content, and the table named by `--out` does not exist yet (an existing one is refused with exit 7 as before), **When** `studio range variants` is run, **Then** it exits 7 and writes nothing; with `--overwrite` the
   variant is made again.
4. **Given** a source of the list that lies under the name of a variant, **When** it is run with `--overwrite`, **Then** it exits 2 and the source stays.

### Edge Cases

- Several outputs: all are compared before the first is written.
- An option whose text is no existing file (a title, a prompt) is never taken for an input.
- Two options with the same text, one an output: refused. Whether an option is an output depends on the command: `metrics batch` writes `--coverage`, `range gate` reads it.
- A person edits the `plan.json` or `jobs.tsv` of an earlier plan and keeps its form: the next plan is written, and the edited file stays as `plan-earlier-1.json` or `jobs-earlier-1.tsv` (then 2, 3, ...);
  the command names it. When nothing but the sha256 of the permit differs, nobody edited it, and it is replaced without a copy.
- `NAME=FILE`, `NAME=FILE,FILE,...` and `FILE,FILE,...` options: each file counts as an input, however many there are.
- A folder that a command searches (`--root`, `--sources`, `--receipts`) is not compared file by file: a limit. The songs that `chart manifest` found in its folders are.
- A mix file that a title no longer has: its earlier copy in the job folder is named, not removed.
- A program that is stopped between two files can leave the first one new (MG-4759 names the same limit).

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Every studio command that writes a file named by one of its output options (`--out`, `--plan-out`, `--labels-out`, `--json-out`, `--md`, `--cells`, `--transcript`, and
  `--coverage` of `metrics batch`) MUST refuse, with exit 2 and the code `studio.usage.output_is_input`, an output that is
  the song, a file that an option or a word names, a request file, or a file that its list names, with or without `--overwrite`.
- **FR-002**: The comparison MUST find another spelling, a hard link and a symbolic link, as MG-4755 does.
- **FR-003**: The refusal MUST come before the first write, before a long calculation where the list is known, and before anything is saved or sent.
- **FR-004**: No line of a script MUST be able to replace the script or the transcript that is being run.
- **FR-005**: `range gate --append FILE --out FILE` MUST stay allowed.
- **FR-006**: `listen unblind` MUST leave results with the same content alone, MUST refuse others with `studio.output.exists` (exit 7), MUST refuse `--overwrite` (MG-5012: `listen.usage`, exit 2, pointing to `--save-as`), and MUST write both files or none.
- **FR-007**: `audibility plan` MUST refuse with exit 7 when a job file or a mix copy has other content than the command would write, or when `plan.json` or `jobs.tsv` has not the form of an earlier plan; it
  MUST write nothing then. An earlier `plan.json` or `jobs.tsv` with other content than the new one MUST be kept under a new name that the command tells, before it is replaced, unless only the sha256 of the permit differs.
- **FR-008**: `range variants` MUST check every variant file before the first write: one with the same content is left alone, one with other content needs `--overwrite`, a
  source of the list is never replaced.
- **FR-009**: Every message MUST name the file and say what to do.
- **FR-010**: Replacing an unrelated earlier output with `--overwrite` MUST work as before.

### Key Entities

- **Input**: a file whose content the running command reads.
- **Earlier output**: a file under the name of an output that is no input.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: In every tested refusal 100% of the files have the same bytes afterwards.
- **SC-002**: Each of the four open rows of MG-4755's table is closed, or has a named rest.
- **SC-003**: The existing tests of these commands pass; none of their expected results changes.
- **SC-004**: With the earlier behaviour planted, the test of each story fails.

## Assumptions

- The part that all studio commands share is built here; MG-4870 takes the same commit and adds "cannot tell whether these are one file".
- `lanes copy` belongs to MG-4870, album exports to MG-4721, edited files in a song bundle to MG-4915.
- `midigenesis_ws` exports read only the song's own folder, where they never write.
