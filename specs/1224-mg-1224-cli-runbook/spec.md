# Feature Specification: CLI backend runbook (MG-1224)

**Feature Branch**: `feat/mg-1220-1224-cli-lanes` (group D of the Claude Code CLI experiment backend)

**Created**: 2026-12-11

**Status**: Clarified

**Input**: Ledger MG-1224 (cli-runbook): "The runbook's commands match the help output of the built tools (docs check)."
Source: `docs/lab/engineering/claude-api-parity/cli-backend-gap-analysis.md` feature D5. Owner rulings Q2-Q8 (PM relay
17:40 EST 2026-12-11, "yea approved as recommended") and the CLAUDE.md offline-default amendment of 2026-12-11.

**Dependency note (pipelined)**: MG-1209 (group A, the auth preflight) and MG-1215 (group C, `mg_real_run --backend cli`)
are not on this branch. The runbook describes them in plain sentences and gives no command line for them until they
land; the docs check covers only the commands that exist on this branch (`mg_evidence`, `mg_repo_check`).

## Clarifications

### Session 2026-12-11

- Q: Which tool binaries does the docs check run? → A: The ones CTest passes in (`$<TARGET_FILE:mg_evidence>` and
  `$<TARGET_FILE:mg_repo_check>`), only with `--help`; never a binary from a gate worktree or the frozen
  bin-root.
- Q: Are lines starting with other tools (`mg_real_run`, `claude`) checked? → A: No; they must not appear in the
  runbook's code blocks at all until their features land (FR-005), and the check fails if a code block line starts with
  `claude ` (the runbook never shows a real CLI command to copy).
- Q: Does an option have to appear in the command's own usage text or anywhere in the help? → A: In the command's own
  usage text, so an option moved to another command is caught.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - An operator runs a CLI lane from one page (Priority: P1)

An operator (the lead, the PM or a driver author) needs one short page that says, in plain English, when a lane may use
the Claude Code CLI, which checks run before and during the lane, which commands to type, and what the records mean.

**Why this priority**: the owner's rulings are spread over CLAUDE.md, the research amendment and several specs; an
operator who misses one can pool cells, switch silently or touch credentials.

**Independent Test**: a reader with basic programming skills follows the page without needing regex knowledge; every
command line on it is accepted by the built tools' help.

**Acceptance Scenarios**:

1. **Given** the runbook, **When** a reader looks for the owner's rules, **Then** the page names each of Q2-Q8 in one
   sentence each, with the source.
2. **Given** the runbook, **When** a reader looks for the switch, the guard, the field check, the pooling check and the
   repo check, **Then** each has one command block.

---

### User Story 2 - The page cannot drift from the tools (Priority: P1)

A docs check reads the runbook's command blocks and compares every `mg_evidence` and `mg_repo_check` line with the help
output of the built tools; a renamed command or option makes the check fail with the line named.

**Independent Test**: the real runbook passes; a planted runbook with an unknown command, an unknown option or an
unknown repo check fails, each naming the line.

**Acceptance Scenarios**:

1. **Given** the real runbook and the built tools, **When** the check runs, **Then** it prints
   `cli-runbook: OK commands=N` with N equal to the number of checked command lines (at least 6).
2. **Given** a planted line `mg_evidence lane-switch announce --lane T1 --bogus x`, **When** the check runs on it,
   **Then** it fails naming the line and `--bogus`.
3. **Given** a planted `mg_evidence no-such-command`, or `mg_repo_check no-such-check`, **When** the check runs,
   **Then** it fails naming the line.

### Edge Cases

- A command line continued over several lines with a trailing `\`: the parts are joined before checking.
- Placeholder values in capitals (`FILE`, `DIR`, `L`) are values, not options; only words starting with `--` are options.
- `--json` is accepted for every `mg_evidence` command (global option).
- A runbook with no checked command lines fails (a check over nothing proves nothing).

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The runbook MUST live at `docs/lab/engineering/runs/cli-backend-runbook.md`, be at most about 150 lines, and
  use plain English that needs no regex knowledge.
- **FR-002**: It MUST state the owner rules Q2 (explicit CLI lanes only; in-app path never), Q3 (weekly usage +5 points or
  85%; per-cell turn and time caps), Q4 (switch only when named in advance, announced, attempt 2 of the same cell), Q5
  (separate arm, never pooled, CLI version per cell), Q6 (never read, copy or log Claude Code credentials), Q7
  (transcripts only in out/ run folders, hashes recorded), Q8 (isolation flags recorded per cell), plus never `--bare`
  and refusal when an API-key variable is set.
- **FR-003**: It MUST give one command block each for `lane-switch announce`, `lane-switch guard`, `backend-fields`,
  `backend-check` and `mg_repo_check cli-auth`, and name what each refusal means.
- **FR-004**: It MUST list what the cell record fields mean and the four minimum cannot-match items.
- **FR-005**: It MUST describe the MG-1209 preflight and the MG-1215 `--backend cli` run in sentences, marked pending,
  with no command line until they land.
- **FR-006**: A docs check MUST read every fenced code block of the runbook, take each line (joining `\` continuations)
  that starts with `mg_evidence ` or `mg_repo_check `, and for `mg_evidence` find the longest command name from
  `mg_evidence --help` that the line's words start with and require every `--option` on the line to appear in that
  command's usage text (or be `--json`); for `mg_repo_check` require the subcommand to appear on the `subcommands:` line of `mg_repo_check --help`
  and every option to appear in `mg_repo_check --help`.
- **FR-007**: The check MUST print `cli-runbook: OK commands=N` on success and, on failure, one line per defect naming
  the runbook line number and the unknown word; it MUST fail when no command line is found, and when a code
  block line starts with `claude ` (no real CLI command is shown to copy).
- **FR-008**: The check MUST be a CTest test `docs.r8_cli_runbook` (label docs) with a planted-defects self-test
  `docs.r8_cli_runbook_selftest`; it runs the built tools' help only, never a lane, a provider or the real `claude`.

### Key Entities

- **Runbook**: the Markdown page.
- **Checked command line**: one `mg_evidence` or `mg_repo_check` line inside a fenced block.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: The real runbook passes with at least 6 checked command lines.
- **SC-002**: 3 of 3 planted defects (unknown command, unknown option, unknown repo check) fail with the line named.
- **SC-003**: The page states all 7 owner rulings Q2-Q8 and the two auth rules.

## Assumptions

- The tools' help output is the source of truth for names (MG-1023 help contract for mg_evidence; mg_repo_check usage
  and its `subcommands:` line).
- The page is engineering-owned (docs/lab/engineering/).
