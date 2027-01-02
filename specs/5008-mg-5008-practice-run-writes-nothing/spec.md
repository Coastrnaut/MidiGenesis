# Feature Specification: A practice run writes nothing, and an option without effect is refused

**Feature Branch**: `feat/mg-4868-4870-files-true` (ledger id MG-5008, spec folder `specs/5008-mg-5008-practice-run-writes-nothing`)

**Created**: 2026-12-26

**Status**: Draft

**Input**: MG-5008, "`mgl compile --dry-run` and `mgl format --dry-run` write nothing", from research run R302 (25 December 2026, section 5),
widened by the lead: an option that has no effect is refused, and `--dry-run` writes nothing on every command that offers it.

## Background (what the programs do today)

| Line | Result today |
|---|---|
| `midigenesis mgl format PLAN --out FILE --dry-run` | FILE is replaced, exit 0. |
| `midigenesis mgl compile PLAN --out FILE` with `--dry-run`, `--brief missing.json`, `--json`, `--lint`, `--check`, `--seeds abc`, `--iterations abc` or `--value-ranges` | FILE is replaced, exit 0, and nothing says that the option was ignored. |
| Six commands of `midigenesis_ws studio` that write their own files, with `--dry-run` | The files are written, and the output says "(dry run: nothing was written)". Found while this specification was written. |
| `factory pause`, `stop`, `usage`, `consent` and others with `--dry-run` | The option is accepted and ignored: the run is paused, the reading is stored. |

**Words.** A *practice run* is a command line with `--dry-run`. *Offers it* means that the usage or the command's description names `--dry-run`; the `studio` commands all
offer it. *Without effect* means that the command neither reads the option nor says anything about it.

## Clarifications

### Session 2026-12-26

Answered by the lead or, where marked, by the author with a documented default; each default can be changed.

- Q: Do `mgl compile` and `mgl format` get a practice run? (author) → A: No. They never named one. `--dry-run` is refused there like any other option without effect, so nothing is
  written and the person sees why.
- Q: Which commands of `mgl` refuse options without effect? (lead) → A: All. Each has its own list of options.
- Q: What does `factory plan`, `factory run --dry-run` and `factory interleave --dry-run` write? (author) → A: The plan in the run's folder, as today. The person approves exactly
  that plan with `factory consent`, and `interleave` has no other command that makes it. It sends nothing and starts nothing. The help says so. The lead is told, because the sentence
  "writes nothing" does not hold for this file.
- Q: What do the other `factory` commands do with `--dry-run`? (author) → A: They refuse it and change nothing.
- Q: Which commands stay out? → A: `real_validation` (MG-4538) (lead). The tools of this repository (`mg_ledger`, `mg_evidence`, `mg_repo_check`) have tests of their own practice
  runs (author).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - An older file survives a line that asked for a practice run (Priority: P1)

A person has a finished MIDI file and types `mgl compile` or `mgl format` with `--dry-run`, to see what would happen. The file stays.

**Why this priority**: Work is lost without a word.

**Independent Test**: Run both lines over a folder with older files and compare the folder before and after.

**Acceptance Scenarios**:

1. **Given** an existing FILE, **When** `mgl compile PLAN --out FILE --dry-run` or `mgl format PLAN --out FILE --dry-run` runs, **Then** the exit code is 2, the message names
   `--dry-run` and says that nothing was written, and FILE has its old bytes.
2. **Given** an existing FILE, **When** `mgl compile` gets one of the other options of the table, with a good or a bad value, **Then** the same happens, and the message names that option.
3. **Given** `mgl patch` or `mgl fill` with `--dry-run`, **When** it runs, **Then** its report is today's and no file changes.
4. **Given** any `mgl` command with the options that its usage names, **When** it runs, **Then** its output, files and exit code are today's.

---

### User Story 2 - "Nothing was written" is true (Priority: P1)

A person tries a `studio` command with `--dry-run`. The output says that nothing was written, and that is so.

**Why this priority**: The sentence is false today for six commands, among them the one that opens a blind listening test.

**Independent Test**: Run each `studio` command that writes with `--dry-run` and compare the folder before and after.

**Acceptance Scenarios**:

1. **Given** a `studio` command that writes files, **When** it runs with `--dry-run`, **Then** no file or folder is made, changed or removed, neither in the song's folder nor where an
   option points to, and every check that the real run makes before it writes still refuses with the same code.
2. **Given** the same line without `--dry-run`, **When** it runs, **Then** its files are today's, byte for byte.
3. **Given** `studio listen packet` with `--dry-run`, **When** it runs, **Then** it does not make the key folder, and the result does not contain which song is on which side.

---

### User Story 3 - The factory's switches are not moved by a practice run (Priority: P2)

A person adds `--dry-run` to `factory stop`, `pause`, `usage` or `consent`. The command refuses.

**Why this priority**: The approval of a paid run would be stored by a line that was meant as a trial. It takes an unusual line to meet it.

**Independent Test**: Run each of these commands with `--dry-run` over a planned mock run.

**Acceptance Scenarios**:

1. **Given** a planned run, **When** a `factory` command other than `plan`, `run` and `interleave` gets `--dry-run`, **Then** it exits with 2, names the option, and the run's folder
   is unchanged.
2. **Given** `factory run --dry-run` or `factory interleave --dry-run`, **When** it runs, **Then** the plan is written as today, nothing is sent, and the help says that the plan is written.

### Edge Cases

- `--dry-run` twice: as any repeated option of the command.
- `--help` beside an option without effect: the help (MG-4144).
- `mgl format --check --out FILE`: refused as today.
- A practice run whose output folder doesn't exist: refused as the real run refuses it. `studio proof-d record` makes its own folder in a real run; the practice run names no folder as missing.
- A practice run over an existing file without `--overwrite`: refused as the real run refuses it.
- A practice run that needs a scratch copy of the song: the copy lies in the system's folder for temporary files and is removed.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Each `mgl` command MUST accept only the options that it uses. Any other option MUST be refused with exit code 2 before a file is written; the message MUST name the option
  and the command and say that nothing was written.
- **FR-002**: The options that the usage of an `mgl` command names MUST work as today.
- **FR-003**: A `studio` command with `--dry-run` MUST NOT make, change or remove a file or folder, except its scratch copy, and MUST make the checks of the real run.
- **FR-004**: A practice run of `studio listen packet` MUST NOT say which song is on which side.
- **FR-005**: The `factory` commands MUST refuse `--dry-run` with exit code 2, except `plan`, `run` and `interleave`.
- **FR-006**: The help MUST say that the practice run of `factory run` and `factory interleave` writes the plan and sends nothing.
- **FR-007**: A practice run MUST NOT contact a provider.
- **FR-008**: The guide MUST say these rules.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: One check runs a practice run of every command that offers one and compares the whole folder before and after: no difference, apart from the named plan of the factory.
  A command that is missing in the check's list makes it fail.
- **SC-002**: All lines of the research run (R302, section 5) are refused, and the older file has its bytes.
- **SC-003**: The existing tests of these commands pass without a change to an expected output.
- **SC-004**: A plant that brings back the shared option list of `mgl`, and one that brings back a writing practice run, each make a named test fail.

## Assumptions

- No tracked script or test uses an option without effect (searched on 26 December 2026).
- The output of a practice run of the six commands is the one of the real run, with "written" set to false or to nothing where it has such a field.

## Dependencies

- MG-4144 (help first), MG-4870 and MG-4917 (output rules), MG-4538 (`real_validation`), MG-5012 (a second unblinding; the same command, another rule).
