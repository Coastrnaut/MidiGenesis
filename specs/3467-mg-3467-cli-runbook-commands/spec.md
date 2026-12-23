# Feature Specification: The CLI backend runbook lists the preflight and switch commands (MG-3467)

**Feature Branch**: `feat/mg-3437-3462-cli-messages`

**Created**: 2026-12-18

**Status**: Draft

**Input**: Ledger row MG-3467: MG-1224 (passed) describes the MG-1209 preflight and the MG-1215 `--backend cli` option in
prose, because they were not on its branch. AC-1: docs/lab/engineering/runs/cli-backend-runbook.md gives the command line
for the preflight and for `--backend cli`. AC-2: the runbook check compares every option in those lines with the `--help`
text of mg_real_run; a planted unknown option fails.

## Clarifications

### Session 2026-12-18

- Q: mg_real_run has no `--help` today; what does it print? → A: a `commands:` line and one `<command>: --opt ...` line per
  command, taken from the same option table that refuses unknown options, so the help cannot drift from what is accepted.
- Q: Which "preflight" line does the page show? → A: the no-send key-ring probe (`--preflight yes`, chore C27) as a
  command line, and the MG-1209 auth preflight as the first step of every `--backend cli` command (it has no command of
  its own).
- Q: May a test start mg_real_run (MG-1081: paid runs are never tests)? → A: only `mg_real_run --help`, as an argument of
  the cmake check script (the test's command stays cmake); `--help` reads no file, needs no authorization and sends
  nothing. Without the client built, its lines are skipped (lead decision, reversible).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Commands to type (Priority: P1)

A lane operator reads the runbook and copies the preflight and the `--backend cli` command lines instead of working them
out from prose.

**Independent Test**: the runbook shows both lines inside code blocks; `docs.cli_runbook` passes.

**Acceptance Scenarios**:

1. **Given** the runbook, **When** a reader looks for the preflight, **Then** a `mg_real_run aisong --preflight yes ...`
   line is shown in a code block.
2. **Given** the runbook, **When** a reader looks for the CLI backend run, **Then** a `mg_real_run aisong --backend cli
   ...` line is shown with the options the client requires.

### User Story 2 - The page cannot drift (Priority: P1)

**Acceptance Scenarios**:

1. **Given** a page line with an option mg_real_run does not take for that command, **When** the runbook check runs,
   **Then** it fails naming the option and the command.
2. **Given** a page line with an unknown mg_real_run command, **When** the check runs, **Then** it fails naming it.
3. **Given** the real runbook, **When** the check runs, **Then** it passes and counts the mg_real_run lines.

### Edge Cases

- A command line split over two lines with a trailing `\` is checked as one line (existing rule).
- When mg_real_run is not built, mg_real_run lines are skipped, not failed; the other checks still run.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The runbook MUST show the preflight command line and the `--backend cli` command line in code blocks.
- **FR-002**: `mg_real_run --help` MUST list every command with the options its option table accepts, and MUST read and
  send nothing.
- **FR-003**: The runbook check MUST fail on an mg_real_run line whose command or any `--option` is not in that
  command's help line.
- **FR-004**: The self-test MUST include a planted unknown option, a planted unknown command and a good fixture.
- **FR-005**: The existing mg_evidence and mg_repo_check checks are unchanged.

## Success Criteria *(mandatory)*

- **SC-001**: `docs.cli_runbook` passes on the updated page with 2 more checked lines than before.
- **SC-002**: `docs.cli_runbook_selftest` passes with the 3 new fixtures (2 planted failures named, 1 good fixture clean).

## Assumptions

- No score, metric or chart number changes. Documentation plus a help text and its check only.
