# Feature Specification: One rule for a repeated option on every command line

**Feature Branch**: `feat/w1-g023-studio-song-cli`

**Created**: 2026-12-18

**Status**: Draft

**Input**: MG-1646 AC-4: Every CLI command treats a repeated option the same way: it is refused with a message naming the
option, except options documented as repeatable, and `--brief` and `--prompt` follow the same rule. Test
`backlog.cap_0232.ac04_repeated_option_rule` [fail: The last value wins on some commands and the first on others.] AC-5 is
merged into AC-4 and has no separate acceptance.

## Clarifications

### Session 2026-12-18

Answered with documented, reversible defaults (no owner question needed).

- Q: Is a repeated option refused before the command reads any file or checks any other value? → A: Yes. The command line
  is checked first, so the refusal never depends on the state of a song or a file (FR-002).
- Q: Which programs are "every CLI command"? → A: The song command lines: `midigenesis`, `midigenesis_ws` and the studio
  command family in both programs that host it. Developer tools and test programs are out of scope (Assumptions).
- Q: Are options documented as repeatable outside the studio catalogue? → A: Yes, three: `midigenesis_ws library --root`,
  `midigenesis factory record event --file`, and the per-catalogue options of `midigenesis factory parity` (`--catalogue`,
  `--status`, `--profile`, `--overrides`, `--reason-map`, `--prints`). They are listed in `docs/cli/README.md` (FR-007).
- Q: Is `-h` treated as `--help`? → A: This feature does not change how `-h` is read; only words that start with two
  dashes are options here.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A typed-twice option never chooses silently (Priority: P1)

A musician runs a command and, by mistake, gives the same option twice (for example `--tempo 90 ... --tempo 140`, or
`--prompt "dark funk" --prompt "bright funk"`). Today one command keeps the last value, another the first, and a third
refuses. The musician cannot tell which value made the song. After this feature every command refuses the line, names
the option, and does nothing.

**Why this priority**: a silently chosen value makes a song the musician did not ask for, and the difference only shows
after listening.

**Independent Test**: give one option twice to a command of each command-line program and check the exit code, the
message and that nothing was written.

**Acceptance Scenarios**:

1. **Given** any command of the song command lines, **When** an option that is not documented as repeatable is given
   twice, **Then** the command exits with the usage code 2, the message names the option (`--tempo`), and no file is
   written.
2. **Given** a command that takes `--brief` or `--prompt`, **When** either is given twice, **Then** the same refusal
   happens, naming `--brief` or `--prompt`.
3. **Given** the same option twice with the same value, **When** the command runs, **Then** it is still refused: the rule
   does not depend on the values.
4. **Given** a flag that takes no value (for example `--json`) given twice, **When** the command runs, **Then** it is
   refused the same way.

### User Story 2 - Documented lists keep working (Priority: P2)

Some options are lists by design: `--root` of the workspace library, `--file` of a factory record event, the per-catalogue
options of `factory parity`, and every studio option whose parameter is a list (for example `part add --section`,
`song create --accept-plan-value`, `lab rank --compile-seed`, `range gate --set`). The musician can still give them more
than once, and every value is used.

**Why this priority**: refusing these would break commands that work today.

**Independent Test**: give a documented repeatable option twice and check that the repetition is not what is refused.

**Acceptance Scenarios**:

1. **Given** `midigenesis_ws library` with `--root A --root B`, **When** it runs, **Then** no repeated-option refusal
   is printed.
2. **Given** a studio command whose parameter is a list, **When** its option is repeated, **Then** no repeated-option
   refusal is printed and every value reaches the command.

### Edge Cases

- `--help` given twice: help is shown; asking for help twice is not a choice between values.
- An option written `--name=value` is an unknown option today and stays one; this feature does not change it.
- An option that is unknown and also repeated: the line is refused with exit 2 and the message names the option, either
  as unknown or as given more than once; both are usage errors and nothing runs.
- Program-wide studio options (`--json`, `--project`, `--input`, `--seed`, `--clock`, `--request`, `--params`,
  `--base-revision`) follow the rule like any other option.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Every command of `midigenesis`, `midigenesis_ws` (workspace, library, album and factory commands) and the
  studio command family (`midigenesis_ws studio`, `midigenesis_studio_core studio`) MUST refuse a command line that gives
  an option more than once, unless that option is documented as repeatable for that command. The check runs on the command line before
  anything else is read.
- **FR-002**: The refusal MUST exit with the usage code 2, name the option with its two dashes, name the command, say that
  it was given more than once, and run nothing (no file written, no workspace change).
- **FR-003**: The rule MUST apply in the same way to value options, flags and yes/no options, and MUST NOT depend on
  whether the values are equal.
- **FR-004**: `--brief` and `--prompt` MUST follow FR-001 to FR-003 on every command that takes them (for example
  `midigenesis generate --prompt`, `midigenesis analyze --brief`, `midigenesis adherence --brief|--prompt`,
  `midigenesis factory prompt --brief`).
- **FR-005**: An option is repeatable only where it is documented as such: in the studio catalogue, a parameter whose
  type is a list; elsewhere, an option named as repeatable in the command's usage text or in `docs/cli/README.md`. Every
  value of a repeatable option MUST be used as the command already does.
- **FR-006**: `--help` given more than once MUST still show the help.
- **FR-007**: The command-line reference MUST state the rule and list the repeatable options outside the studio
  catalogue.

### Key Entities

- **Repeatable option**: an option of one command that may appear more than once; each value is kept in order.

## Success Criteria *(mandatory)*

- **SC-001**: For each of the three command-line programs, at least one command with a repeated value option, one with a
  repeated flag, and the `--brief` and `--prompt` commands are refused with exit 2 and a message naming the option; 0
  commands keep the first or last value silently.
- **SC-002**: Every documented repeatable option checked by the test is accepted when repeated (0 repeated-option
  refusals).
- **SC-003**: The refusals write nothing: the output files named on the refused lines do not exist afterwards.

## Assumptions

- Developer and evidence tools (`mg_ledger`, `mg_evidence`, the test programs) are not song command lines and keep their
  own rules; the GUI programs take no options of this kind.
- The usage code 2 is the shared exit table's code for bad input; no new exit code is added.
- Scripts that relied on the last value winning will now be refused and must give the option once. This is the purpose of
  the rule; the frozen bin-root binaries and their recorded commands are not affected, since they are not rebuilt.
