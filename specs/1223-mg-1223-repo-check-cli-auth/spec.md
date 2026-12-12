# Feature Specification: Repo check for CLI auth (MG-1223)

**Feature Branch**: `feat/mg-1220-1224-cli-lanes` (group D of the Claude Code CLI experiment backend)

**Created**: 2026-12-11

**Status**: Draft

**Input**: Ledger MG-1223 (repo-check-cli-auth): "A repo check that fails on --bare or API-key reads in CLI backend code.
Acceptance: Planted --bare and key-read lines fail; clean tree passes." Source:
`docs/lab/engineering/claude-api-parity/cli-backend-gap-analysis.md` §2.6 and feature D4.

Owner rulings cited (CLAUDE.md offline-default bullet, amendment 2026-12-11, ~17:25 EST, and PM relay 17:40 EST "yea
approved as recommended"):

- Never `--bare` (it forces API-key authentication and would bill an API account).
- The run refuses to start when any API-key variable is set (names are checked, values are never read).
- **Q6**: Claude Code's stored credentials are never read, copied or logged.

## Clarifications

### Session 2026-12-11

Autonomous run (CLAUDE.md overnight standing authorization): recommended defaults, recorded as reversible lead decisions.

- Q: In C++ code, which occurrence of `--bare` counts as passing it? → A: only the exact string literal `"--bare"` (or
  `"--bare=`) on a line with an argument-building call; messages such as `"--bare is never passed"` are text, not the
  flag.
- Q: Should the check scan group C's `tests/tools/real_validation.cpp`, which reads API keys for the API backend? → A: No;
  it is outside the CLI scope by file name. Group C keeps its CLI code in files whose names match the scope, or marks
  reviewed lines.
- Q: Are stale allow markers (a marker on a line that would pass anyway) defects? → A: No; only a marker without a
  reason is a defect.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Catch `--bare` and key reads before they land (Priority: P1)

An engineer changes the CLI backend code. The repository check suite runs a CLI auth check over that code and fails,
naming the file and line, when the change passes `--bare` to Claude Code, reads the value of an API-key variable, or
copies such a variable into the child process environment.

**Why this priority**: the ledger acceptance; one slip bills an API account or leaks a key.

**Independent Test**: a planted tree with one line passing `--bare` and one line reading `ANTHROPIC_API_KEY`'s value
fails with two defects; the same tree without those lines passes.

**Acceptance Scenarios**:

1. **Given** a CLI backend file with a line that appends `"--bare"` to the argument list, **When** the check runs,
   **Then** it fails naming that file and line.
2. **Given** a CLI backend file with a line that reads the value of `ANTHROPIC_API_KEY` from the environment, **When**
   the check runs, **Then** it fails naming that file and line.
3. **Given** a CLI backend file that inserts `ANTHROPIC_AUTH_TOKEN` into the child environment, **When** the check runs,
   **Then** it fails.
4. **Given** the real repository tree, **When** the check runs, **Then** it passes.

---

### User Story 2 - Legitimate safety code passes (Priority: P1)

The CLI adapter must name `--bare` in order to refuse it, and the auth preflight must list API-key variable names to
check that none is set. Those lines must not trip the check.

**Why this priority**: a check that fails on the safety code itself would be switched off.

**Independent Test**: planted lines in the shape of the adapter's refusal check, its forbidden-flag table entry, an
error message, a comment, and a preflight name list all pass.

**Acceptance Scenarios**:

1. **Given** a line that searches an argument for `--bare` in order to refuse it, a flag-table entry marking `--bare`
   forbidden, a comment or an error message naming it, **When** the check runs, **Then** none is a defect.
2. **Given** a list of API-key variable names used only to test presence, **When** the check runs, **Then** it passes.
3. **Given** a reviewed line carrying `cli-auth: allow <reason>`, **When** the check runs, **Then** it passes; the same
   marker without a reason is itself a defect.

---

### User Story 3 - No credential-file reads (Priority: P2)

CLI backend code never opens Claude Code's credential store (owner Q6).

**Independent Test**: a planted line naming `.credentials.json` fails.

**Acceptance Scenarios**:

1. **Given** a CLI backend file naming `.claude/.credentials.json` or `.credentials.json`, **When** the check runs,
   **Then** it fails.

### Edge Cases

- Files outside the CLI backend scope (for example the API key ring, which legitimately reads keys) are not scanned.
- Shell scripts in scope: any non-comment line with the `--bare` word is a defect (a script has no refusal tables).
- `--bare` as part of a longer word (`--bare-metal`) is not the flag.
- The check's own source and its planted fixtures are not scanned.
- An empty scope (no CLI backend file yet, before group A merges) passes and says how many files were scanned (0).

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: `mg_repo_check cli-auth [--root DIR] [--files LIST] [--self-test]` MUST scan every repository file in the
  CLI backend scope: paths whose file name contains `claude_cli`, `cli_bridge`, `cli_lane`, `cli-lane` or `lane_switch`,
  or that lie under a `cli_bridge/` folder, excluding `tools/repo_check/` and `tests/repo_check/`.
- **FR-002** (`--bare` passed): a C++ line is a defect when it holds the string literal `"--bare"` (or `"--bare=`) and
  an argument-building call on the same line (`push_back(`, `emplace_back(`, `append(`, `<<`, `+=`, `insert(`, `args.`, `argv`), unless the line compares against the literal (`== "--bare"` or
  `!= "--bare"`), which is a guard that refuses or filters the flag; a shell line in
  scope is a defect when it holds the word `--bare` outside a comment.
- **FR-003** (API-key read or copy): a line is a defect when it names an API-key variable (`ANTHROPIC_API_KEY`,
  `ANTHROPIC_AUTH_TOKEN`, `CLAUDE_CODE_OAUTH_TOKEN`, `AWS_BEARER_TOKEN_BEDROCK`, or any `ANTHROPIC_` name ending in `_KEY`
  or `_TOKEN`) together with a value read or copy on the same line: `getenv(`, `qgetenv(`, `qEnvironmentVariable(`,
  `.value(`, `insert(`, `setenv(`, `putenv(` or an env entry (`env[`, `environment[`); in a shell file in scope, an
  API-key name with `$`, `export ` or `=` on the same line (a presence check in a driver uses the C++ preflight instead).
- **FR-004** (credential files, Q6): a line naming `.credentials.json` is a defect.
- **FR-005**: comment lines (`//`, `#`, `*` first) and lines carrying `cli-auth: allow <reason>` with a non-empty reason
  are not defects; the marker without a reason is a defect.
- **FR-006**: The check MUST print one `DEFECT <file>:<line> <rule>` line per defect and exit 1 when any exists, else
  print `cli-auth: OK files=N` and exit 0.
- **FR-007**: `--self-test` MUST run planted cases (each failing rule, each legitimate shape of User Story 2, the
  marker) and print `cli-auth self-test: OK` when all hold.
- **FR-008**: The check reads only repository text files; it never opens a credential file, reads an environment
  variable, starts a program or uses a network (repo_check rules).
- **FR-009**: Two CTest tests register it: the self-test and the real tree, label `governance`.

### Key Entities

- **Scope**: the set of CLI backend files of FR-001.
- **Defect**: file, line, rule (`bare_passed`, `api_key_read`, `credential_file`, `allow_without_reason`).

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: The planted `--bare`, key-read, key-copy and credential-file lines are each reported (4 of 4).
- **SC-002**: The 6 legitimate planted shapes (refusal search, flag table, message, comment, name list, marked line)
  give 0 defects.
- **SC-003**: The real tree passes, including group A's adapter code once merged.

## Assumptions

- Group A (MG-1205..1209) owns the CLI adapter and its preflight; this check guards it without editing it. Its current
  shapes (a `find("--bare")` refusal, a forbidden-flag table entry, a name list for the presence check) were read from
  `feat/mg-1205-1209-cli-adapter` and are planted as legitimate cases.
- A text check cannot prove semantics; FR-002/FR-003 target the common ways of passing a flag or reading a value, and
  the marker covers reviewed exceptions. The unit tests of group A remain the behavioural proof.
