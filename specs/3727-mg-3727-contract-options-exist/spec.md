# Feature Specification: Every contract option exists in the tool (MG-3727)

**Feature Branch**: `feat/mg-3728-import-fidelity`
**Created**: 2026-12-19
**Status**: Draft
**Input**: Research proposal P7 (owner decision 305). Evidence: the MG-3713 T015 run, whose contract named
`fidelity-report --members members.json` while the tool read only members.tsv.

## Clarifications

### Session 2026-12-19

- Q: Which code blocks count? → A: every fenced block opened by three backticks or three tildes, whatever its language
  tag; inline code spans in prose are not read.
- Q: Are options inside optional brackets (`[--jobs N]`) checked? → A: yes; brackets, `|` alternatives and `...` do not
  change that an option is named.
- Q: Does the check itself decide whether a contract's folder is gated before accepting a known entry? → A: no; the
  check reads only the specs folder and the list. FR-010 is kept by review: each entry's reason names the gate or record
  of the folder, or the pending id whose planned command is not built yet.
- Q: What does the check print? → A: the mg_evidence result document (counts, findings, known, stale); without `--json`
  one line per finding `contract: mg_evidence COMMAND --OPTION is not an option of the tool`.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A contract cannot name an option the tool lacks (Priority: P1)

A researcher reads a feature's contract and runs the command it shows. Every option the contract names for
mg_evidence is one the tool accepts, because a check compares them and fails otherwise.

**Independent Test**: run the check on a planted specs folder: a contract with a correct line passes; one naming a
missing option fails, and the message names the contract, the tool, the command and the option.

**Acceptance Scenarios**:

1. **Given** a contract whose code block shows `mg_evidence fidelity-run --members m.tsv --no-such-option`, **When** the
   check runs, **Then** it exits 5 with `evidence.validation.contract_option` naming `mg_evidence`, `fidelity-run` and
   `--no-such-option` (AC-2).
2. **Given** a contract naming a command mg_evidence does not have, **Then** the check reports it as a finding.
3. **Given** contracts whose options all exist, **Then** the check exits 0.

### User Story 2 - The current tree passes (Priority: P1)

The check runs on the repository's specs folder in CTest and passes (AC-1). Drift is fixed in code where the option is
meant to exist; historical contracts in gated spec folders, which are frozen and never edited, are listed in a known
list with a reason.

**Independent Test**: CTest runs the check on `specs/` with the known list; exit 0.

**Acceptance Scenarios**:

1. **Given** the current specs folder and the known list, **When** the check runs, **Then** it exits 0.
2. **Given** a known-list entry whose finding no longer occurs, **Then** the check reports it as stale and still exits 0.

### Edge Cases

- Options in prose or tables outside fenced code blocks are not read (contracts describe, code blocks show usage).
- A command line may wrap: indented lines after it in the same code block belong to it.
- Global options `--json` and `--help` are valid for every command.
- Commands that parse their own words (raw commands) are counted but their options are not checked.
- `mg_evidence --help` and `mg_evidence --version` lines are not command lines.
- An option written as `--name=value` or followed by `]`, `,`, `)` or `|` is read as `--name`.
- A missing `--specs` option is a usage error (exit 2); a missing or unreadable folder or known list is an io error
  (exit 3), never a pass.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: mg_evidence MUST provide `contract-options --specs <dir> [--known <file>]`.
- **FR-002**: It MUST read every `<dir>/*/contracts/*.md` and, inside fenced code blocks, every line whose first word
  (after an optional `$ `) is `mg_evidence`, with its indented continuation lines.
- **FR-003**: The command is the longest registered command name (one or two words) after `mg_evidence`; a word that is
  not a command and does not start with `--` MUST be a finding "unknown command".
- **FR-004**: Every `--option` on the line MUST be in that command's value, list or flag options, or be `--json` or
  `--help`; otherwise it is a finding.
- **FR-005**: A finding MUST name the contract path (relative to `--specs`), the tool `mg_evidence`, the command and the
  option.
- **FR-006**: The known list holds one entry per line: contract path, command, option (tab separated) and a reason;
  `#` lines are comments. A finding matching an entry is reported as known; an entry matching no finding is reported as
  stale. Neither fails the check.
- **FR-007**: The check MUST exit 5 with `evidence.validation.contract_option` when any finding is not known, and 0
  otherwise (2 usage, 3 io as in Edge Cases); the result lists contracts read, lines checked, findings, known and
  stale entries.
- **FR-008**: CTest MUST run the check on the repository's specs folder with `tools/evidence/contract_options_known.txt`.
- **FR-009**: A planted test MUST cover a good line, a missing option and an unknown command.
- **FR-010**: Drift in contracts of features not yet gated MUST be fixed (in code when the option is meant to exist);
  the known list holds only (a) gated spec folders' historical drift and (b) commands or options a pending feature's
  contract plans and that feature has not built yet, the reason naming that pending id (the entry turns stale when the
  feature lands and is then removed).

### Key Entities

- **Command line**: contract path, line number, command, options named.
- **Finding**: contract path, tool, command, option (or unknown command).
- **Known entry**: contract path, command, option, reason.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: On the repository, 0 unknown findings.
- **SC-002**: A planted missing option is found in 100% of runs, and the message names the tool and the option.
- **SC-003**: The members.json drift of MG-3713's contract is gone without a known-list entry (MG-3720 made it real).
- **SC-004**: Every known entry carries a reason naming a gated folder or a pending id; stale entries are reported.

## Assumptions

- midigenesis contracts are out of scope here: its option tables live in the CLI program, which mg_evidence cannot
  link. A follow-up id can add them (noted in the ledger).
- mg_evidence's command table is the single source of its options.
