# Feature Specification: The factory passes the arm's effort to Claude Code, or refuses (MG-3915)

**Feature Branch**: `integ/music-drop-3907`

**Created**: 2026-12-22

**Status**: Draft

**Input**: Lead, 2026-12-22 (top priority; all song sending waits on it): the factory's Claude Code CLI route drops the
arm's effort. The program finder only asks for the version, so the route never learns that the CLI takes `--effort`; the
command line leaves it out and the cell records "not_controlled_by_cli". Fix it, refuse an effort the CLI cannot take,
and record the effort passed.

## Background

A factory arm names a model and an effort (low, medium, high, xhigh or max). Music compares arms by effort, so a cell
sent without the arm's effort is a cell of a different arm. Today every CLI cell is sent without it. This changes
passed features MG-3588 (the CLI studio backend) and MG-3656 (the song factory), so it has its own id.

## Clarifications

### Session 2026-12-22

Autonomous run: each answer is the recommended default (reversible lead decision), recorded here.

- Q: Should each failure reason get its own refusal code? → A: No; one code, `factory.cli_effort_unavailable`, with the
  reason in the message ("could not be read", "does not list --effort", "does not list that level").
- Q: Should an unreadable help listing make the program "not found"? → A: No; the program is still found (the studio
  keeps working), the listing is marked unread, and only a factory arm that names an effort is refused.
- Q: Does the help question run for an arm without effort? → A: For the real program it always runs inside the program
  finder; for the test fake it runs only when the arm names an effort. Either way an arm without effort is never refused.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - An effort arm's cells carry the effort (Priority: P1)

Music runs a factory batch with an arm that names effort high (or xhigh, or max). Each cell is sent to Claude Code with
`--effort <level>` exactly once, and each cell record says the effort was passed and which level.

**Independent Test**: with the fake Claude Code, run one cell per level through `midigenesis_ws factory run` and read
the fake's recorded argument list and the cell record.

**Acceptance Scenarios**:

1. **Given** an arm with effort high, xhigh or max and a CLI whose help lists `--effort` with that level, **When** the
   cell is sent, **Then** the full argument list is the fixed list plus `--effort <level>` once, and that pair is its
   only difference from the same cell under an arm without effort.
2. **Given** the high and the max arm, **When** both send the same cell, **Then** their recorded argument hashes differ
   and both records hold effort_control "passed" and the level.
3. **Given** an arm without effort, **When** the cell is sent, **Then** no `--effort` is passed and effort_control is
   "not_requested".
4. **Given** any of these runs, **Then** the request bytes and the system text are the same as without effort, and the
   plan and its hash do not change.

### User Story 2 - An effort the CLI cannot take is never sent silently (Priority: P1)

**Independent Test**: plant a help listing without the flag, without the level, empty, or failing; run; zero sends.

**Acceptance Scenarios**:

1. **Given** an arm that names an effort, **When** the CLI's help does not list `--effort`, does not list the level,
   prints nothing or fails, **Then** `factory run`, `factory rerun` and `factory interleave` refuse with
   `factory.cli_effort_unavailable` and a reason, before consent is checked and before any send.
2. **Given** an interleave of a run whose effort is listed and a run whose effort is not, **When** it starts, **Then** it
   refuses before its first position, and no cell of either run is sent (re-check 2026-12-22, G1).
3. **Given** an arm without effort, **When** the help cannot be read, **Then** the run is not refused.

### User Story 3 - No other path carries the effort (Priority: P2)

**Acceptance Scenarios**:

1. **Given** a parent environment that sets `CLAUDE_CODE_EFFORT_LEVEL`, **When** a cell is sent, **Then** the variable is
   not in the child's environment; extra variables cannot add it either.

### Edge Cases

- A help listing with CRLF line endings reads the same.
- Unknown words in the level list are ignored; only low, medium, high, xhigh and max count.
- `factory run --dry-run` and `factory plan` start no program, so they are unchanged.
- In the studio, a CLI without `--effort` still sends and records "not_controlled_by_cli", as today.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: When it finds the program, the CLI route also asks it for its option listing (`--help`). This is a local
  listing: no prompt and nothing sent to a model. It follows the same live-call refusal, time limits and process rules
  as the version question.
- **FR-002**: From the listing, the route learns only whether `--effort` is offered and which levels are listed after
  it (on its line or the next, in parentheses, e.g. "(low, medium, high, xhigh, max)"). Max-turns behaviour is unchanged:
  the route still does not take max-turns support from the listing.
- **FR-003**: The factory (run, rerun, interleave) refuses with `factory.cli_effort_unavailable`, before consent and any
  send, when the arm names an effort and the listing could not be read, does not offer `--effort`, or does not list the
  level. The message names the reason and says nothing was sent. An interleave checks the arm of every run that still
  has a cell to send before its first position, so a refusal of one run means no cell of any run was sent.
- **FR-004**: When the arm's effort is offered, each send passes `--effort <level>` exactly once.
- **FR-005**: Each cell record holds effort_control ("passed", "not_controlled_by_cli" or "not_requested") and the new
  field effort: the level passed, or empty when none was passed.
- **FR-006**: `CLAUDE_CODE_EFFORT_LEVEL` never reaches the child, neither from the parent environment nor from extra
  variables.
- **FR-007**: The fake Claude Code's help lists `--effort` as Claude Code 2.1.355 does, and a test setting plants a
  listing without the flag, without the higher levels, empty or failing.
- **FR-008**: The plan, its hash, the request bytes and the system text do not change.

### Key Entities

- **Option listing support**: whether the CLI offers `--effort`, its listed levels, and whether the listing was read.
- **Cell record**: gains the field effort beside effort_control.

## Success Criteria *(mandatory)*

- **SC-001**: For high, xhigh and max, 100% of fake cells carry exactly one `--effort <level>` and the matching record.
- **SC-002**: Each of the 4 planted listings (no `--effort`, no level, empty, failing; tested as 5 listing and level pairs)
  refuses with zero sends, through run, rerun and interleave, and before consent.
- **SC-003**: The test `cli.factory_cli_effort` passes, with the full argument lists printed in its log.
- **SC-004**: The existing factory and CLI tests still pass with unchanged request hashes.

## Assumptions

- Claude Code 2.1.355's help is the reference format; a later format that moves the level list is a new follow-up.
- The GUI factory views use the same program finder and therefore pass the effort when offered; their own refusal is
  outside this feature (the lead named the CLI factory commands).
- The real Claude Code is never run by any test; only the fake.
