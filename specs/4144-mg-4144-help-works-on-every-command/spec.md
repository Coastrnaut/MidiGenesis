# Feature Specification: Asking for help never does anything else

**Feature Branch**: `feat/mg-4868-4870-files-true`

**Created**: 2026-12-25

**Status**: Draft

**Input**: MG-4144: "`--help` or `-h` anywhere must print the help and do nothing, on every command of every program, before a workspace, key or
provider is touched. Unknown options of `lifecycle` must be refused too, not stored. No listed command prints an overlong line." MG-4445 is
folded into this feature.

## Background

| Call | Today |
|---|---|
| `midigenesis lifecycle cancel W --help` | cancels the run in W; exit 0 |
| `midigenesis lifecycle run PLAN ... --help` | starts the run |
| `midigenesis lifecycle cancel W --dry-run`, or any unknown option | the option is stored and never read; the run is cancelled |
| `midigenesis experiment PLAN --help` | hands the plan on, and can start a run |
| `midigenesis review-stdio check --help` | takes `--help` as the name of a tool and waits for input |
| `midigenesis lanes --help` and nine more commands with a parser of their own | prints the usage, exit 2, some on the error channel |
| `midigenesis_ws factory VERB --help` | refused as an unknown option |
| `midigenesis_mcp --help`, `midigenesis_ws_mcp --help` | the help comes on the error channel; an option before it can be refused first |
| the studio window's program with `--help` | opens the window |
| `midigenesis --help` | doesn't list `recipes` and `nollm` |
| `occurrences join`, `occurrences lock-check`, `chart check --json`, `chart lint --json` | print one line of any length |

## Clarifications

### Session 2026-12-25

Answered with documented defaults in an autonomous run; each is reversible.

- Q: What do `--title --help` and `--title -h` do, where `--title` takes a value? → A: `--help` always prints the help: no option of these programs takes a value that begins with `--`, and showing help is the
  harmless reading. `-h` can be a value, so directly after an option that is known to take a value it stays that value; everywhere else it asks for help.
- Q: Which help does `COMMAND VERB --help` print? → A: The usage of the command, with all its verbs. The studio commands keep their own page for each command.
- Q: Which programs are meant? → A: The seven programs a person gets (`midigenesis`, `midigenesis_ws`, `midigenesis_mcp`, `midigenesis_ws_mcp`, `midigenesis_studio`, `midigenesis_studio_core`,
  `midigenesis_visualhost`) and the three tools of this repository with commands that write (`mg_ledger`, `mg_evidence`, `mg_repo_check`). `real_validation` belongs to MG-4538.
- Q: May the short output of the four JSON commands stay on one line? → A: Yes, when the line has at most 4096 bytes with its line end. A longer one is printed as indented JSON.
- Q: Does an unknown command with `--help` print help? → A: No. It stays a wrong call with exit 2, so that a mistyped name is seen.
- Q: Where does this differ from the sentence of the research session, "`--help` or `-h` anywhere must print the help and do nothing, on every command of every program"? (lead, 2026-12-26: fine) → A: In four places. (1) `-h` directly after an option that takes a value stays that value; `--help` never does. (2) An unknown command with `--help` stays a wrong call. (3) `studio --key X --help` keeps the refusal of the key. (4) `mg_job_run` and `mg_evidence op` hand `--help` on to the program that they start, and `real_validation` belongs to MG-4538.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Help never starts, stops or changes anything (Priority: P1)

A person adds `--help` to a line that is already typed, to look up an option. The program prints the usage. Nothing else happens.

**Why this priority**: Today this cancels a run or starts one.

**Independent Test**: Run every command with made-up arguments and `--help`, and compare the folder before and after.

**Acceptance Scenarios**:

1. **Given** a folder W with a run, **When** the person types `lifecycle cancel W --help` or `lifecycle cancel W -h`, **Then** the usage of `lifecycle` appears on standard output, the exit code is 0,
   and W has the same files with the same bytes.
2. **Given** a plan and a new folder name, **When** the person types `lifecycle run PLAN --workspace NEW --observations DIR --help` or `experiment PLAN --workspace NEW --observations DIR --help`, **Then** the usage
   appears, and NEW doesn't exist.
3. **Given** any command of any of the programs, **When** `--help` stands first, last or between its arguments, **Then** the usage appears on standard output, nothing appears on the error channel,
   the exit code is 0, no file is read or written, no program is started, no input is waited for, and no key or provider is touched.
4. **Given** `review-stdio check --help`, **When** it runs with an open input, **Then** it ends at once with its usage.
5. **Given** the studio window's program, **When** it is started with `--help` or `-h`, **Then** it prints its options and opens no window.

---

### User Story 2 - A mistyped option of a run is refused (Priority: P1)

**Why this priority**: `lifecycle cancel W --dry-run` cancels today, and `lifecycle run --budgett 60` runs without the limit.

**Independent Test**: Run each verb of `lifecycle` with an unknown option, an option without its value and an option given twice.

**Acceptance Scenarios**:

1. **Given** a verb of `lifecycle`, **When** an option is given that this verb doesn't have, **Then** the command ends with exit 2, names the option, and nothing is read or written.
2. **Given** an option that needs a value and has none, **When** the command runs, **Then** it ends in the same way.
3. **Given** a line with known options only, **When** the command runs, **Then** its result is today's.

---

### User Story 3 - The list of commands is complete (Priority: P2)

**Why this priority**: A person can't find a command that isn't listed, but it does no harm.

**Independent Test**: Read `midigenesis --help`, and ask each listed command for its help.

**Acceptance Scenarios**:

1. **Given** `midigenesis --help`, **When** the person reads it, **Then** every command that the program accepts is there, `recipes` and `nollm` too.
2. **Given** a command that is added later without a line of its own, **When** the list is printed, **Then** its name is there with the way to its usage.

---

### User Story 4 - Long results can be read by line-based tools (Priority: P3)

**Why this priority**: Only tools with a limit for a line are affected.

**Independent Test**: Run the four commands on a made-up song with some hundred notes.

**Acceptance Scenarios**:

1. **Given** a large result of `occurrences join`, `occurrences lock-check`, `chart check --json` or `chart lint --json`, **When** it is printed, **Then** no line has more than 4096 bytes, and the JSON
   value is the same as before.
2. **Given** a result that fits into such a line, **When** it is printed, **Then** the bytes are today's.
3. **Given** `--out FILE`, **When** the result is written, **Then** the file has today's bytes.

### Edge Cases

- `--help` given twice, or together with `-h`: the help, once.
- `--help` with a repeated or unknown option elsewhere in the line: the help.
- `midigenesis lanes help`, without dashes: as today.
- A call without arguments: today's text, channel and exit code.
- A wrong call: today's text, channel and exit code.
- `studio --help --json`: the catalogue as JSON, as today.
- `studio ... --key VALUE --help`: the refusal of a key on the command line stays first, because the key may already be in the history of the shell. Nothing is done.
- A song with private parts named in a line with `--help`: the song isn't read, and nothing about it is said.
- The studio window's program on Windows writes its help to the output it was given; a plain console window shows nothing, as with its other lines of text.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Every program named in the clarifications MUST look for `--help` and `-h` in the whole line before it reads a file, opens a workspace, touches a key or a provider, starts a program or waits for input.
- **FR-002**: When one of them is found and the command is known, the program MUST print that command's usage on standard output, nothing on the error channel, end with exit 0, and do nothing else.
- **FR-003**: `-h` directly after an option that the command table lists as taking a value MUST stay that value.
- **FR-004**: `lifecycle` MUST refuse, with exit 2 and before anything is read or written, an option that the verb doesn't have, a missing value and a repeated option.
- **FR-005**: The dispatcher of `midigenesis` and its general help MUST use one table of commands, so that no accepted command is missing from the list.
- **FR-006**: The four JSON commands MUST print no line above 4096 bytes, except where one single text of the result is longer; the JSON value and files written with `--out` MUST stay as they are.
- **FR-007**: A call without arguments and a wrong call MUST keep their exit codes and output, except for FR-004.
- **FR-008**: The guide MUST state the rule and name the commands whose exit code for `--help` changes.

### Key Entities

- **Command table**: the name of each command, what runs it, and what writes its usage.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: For 100% of the listed commands and verbs, help ends with exit 0 and leaves a made-up folder byte for byte as it was, shown by one test that takes the names from the programs themselves.
- **SC-002**: Bringing back today's parser of `lifecycle` makes that test fail.
- **SC-003**: Each verb of `lifecycle` refuses an unknown option, and the run stays as it was.
- **SC-004**: No line of the four JSON commands exceeds 4096 bytes on a song with at least 300 notes, and reading it gives the value of the `--out` file.

## Assumptions

- The repository has no separate release notes; the guide of the command line carries the list of changed exit codes, and the release text takes it from there.
- Programs and commands that take another program's line (`mg_job_run`, `mg_evidence_poll`, `mg_evidence op`) stay as they are, because `--help` in their line belongs to that other program. Test programs aren't meant.
- The generated lists of commands gain the verbs of `recipes` and `nollm`.

## Dependencies

- MG-3750 (help of the chart commands), MG-1646 (repeated options), MG-4870 (numbers of `lifecycle`).
- Neighbours: MG-4635 and MG-4479 change the dispatcher and the usage of `mgl` too. MG-4538 covers `real_validation`. MG-5008 covers practice runs.
