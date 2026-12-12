# Feature Specification: MG-1205 CLI fake executable and flag check

**Feature Branch**: `feat/mg-1205-1209-cli-adapter` (group A of the Claude Code CLI experiment backend, MG-1205..1209)

**Created**: 2026-12-11

**Status**: Draft

**Input**: Owner 2026-12-11 ~17:00 EST, verbatim: "no i want to be able to execute my experiments with either claude api
like we have been, or add new support to execute them with claude code cli when we run out of spending credits." Owner
~17:10 EST via the PM: "have engineering add this to the ledger". Ledger entry MG-1205 (scope: a fake claude executable
for tests plus a check of the installed `claude --help` for every flag the backend uses; acceptance: the fake replays
recorded stream-json; the flag check fails when a used flag is missing from the help text). Sources: gap analysis
docs/lab/engineering/claude-api-parity/cli-backend-gap-analysis.md (feature A1) and the research amendment v2
(research/paper f663de224, docs/lab/claude-code-arm/cli-backend-amendment-v2.md, read only).

## Background

The CLI backend runs experiment cells through Claude Code in print mode (`claude -p`) instead of the Claude Messages API.
Every later feature of the backend (MG-1206 invoker, MG-1207 stream parser, MG-1208 provider, MG-1209 auth preflight and
the groups B..D) must be tested without contacting any model and without spending anything. That needs two things first:

1. a **fake claude executable** that behaves like `claude -p --output-format stream-json` from the outside: it reads the
   prompt, prints a recorded stream of JSON lines, and records exactly how it was started, so tests can check the
   command line, working folder and environment a caller used;
2. a **flag check** that reads the help text of the installed Claude Code and states, for every command-line flag the
   backend depends on, whether that version has it. The gap analysis marked many flags "(verify)"; this check is where
   they are verified, and a missing flag fails the check instead of silently changing what a cell does.

Recorded real finding (captured once on 2026-12-11 with `claude --help`, no prompt sent, no model contacted): Claude
Code 2.1.332 lists every flag the backend requires, but it does not list `--max-turns` or `--system-prompt-file`.
`--max-turns` is therefore an optional flag here: it is passed only when the help text lists it, and otherwise the
turn cap is enforced by MidiGenesis and the cell records `max_turns: not_controlled_by_cli`.

Names used below:
- **fake**: the test-only executable that stands in for `claude`; never a real model, never evidence.
- **flag table**: the fixed list of flags the backend uses, each marked required, optional or forbidden.
- **flag report**: the result of the flag check for one help text: one row per flag (present or absent), the list of
  missing required flags, an overall pass or fail, and a `mock` marker.
- **recorded stream**: a fixture file of stream-json lines (one JSON object per line) in the test fixture folder.

## Clarifications

### Session 2026-12-11

Autonomous run (CLAUDE.md "never stop a run to ask"): each question was resolved with the recommended default as a
reversible lead decision.

- Q: Should the fake's record hold environment values, or only names? → A: Names and values, except that the value of
  any credential-named variable (a name containing API_KEY, AUTH_TOKEN, OAUTH_TOKEN, SECRET or PASSWORD, or starting
  with ANTHROPIC_) is replaced by `[redacted]`, so a test can see that such a variable reached the child without the
  record ever holding its value (Q6).
- Q: What exactly counts as a flag being "listed" in the help text? → A: A whole option token: the flag text preceded by
  the start of a line, a space or a comma, and followed by the end of the line, a space, a comma, `=`, `<` or `[`. The
  short form `-p` counts through `-p,` or `--print`.
- Q: Who runs the flag check against the real installed `claude`? → A: Not this feature. MG-1205 provides the check as a
  library function and tests it on the fake's help text and on edited copies of it. Running it on the real CLI before a
  lane's first cell belongs to the preflight (MG-1209) and the runbook (MG-1224); the one manual capture of 2026-12-11 is
  recorded in research.md.

## Owner rulings that apply (2026-12-11 ~17:40 EST via the PM, verbatim "yea approved as recommended")

- **Q2**: the CLI is allowed only for experiment lanes started explicitly with `--backend cli`; the in-app path never
  uses the CLI. This feature adds no product entry point; the fake and the flag check are test and tooling pieces.
- **Q5 (strict)**: CLI cells are a separate arm, never pooled with API cells; the CLI version is recorded per cell. The
  flag report records the version text it was made from.
- **Q6**: Claude Code's stored credentials are never read, copied or logged. The fake and the flag check open no
  credential file and print no environment value of a credential variable.
- **Q8**: research v2's isolation flags (no user settings or memory) are used and recorded on every cell. They are part
  of the required flags of the flag table, so a Claude Code version without them fails the check.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Test the CLI backend offline with a fake claude (Priority: P1)

An engineer writing a CLI backend test points the backend at the fake instead of the real `claude`. The fake prints a
recorded stream of JSON lines exactly as stored, then exits, and leaves a record of the command line, working folder,
environment and prompt size it received.

**Why this priority**: every other feature of the backend is tested this way; without the fake nothing can be tested
without a real model.

**Independent Test**: start the fake with a recorded stream and a record file path; compare its output with the fixture
byte for byte and read the record file.

**Acceptance Scenarios**:

1. **Given** a recorded stream fixture and a record file path, **When** the fake is started with print-mode arguments and
   a prompt on its input, **Then** its output equals the fixture lines in order and the record file lists every argument
   in order, the working folder, the environment variables it received and the prompt length.
2. **Given** the hang mode, **When** the fake is started, **Then** it prints the fixture lines and then waits without
   exiting (so a caller's timeout can be tested); in the silent hang mode it prints nothing and waits.
3. **Given** an exit-code mode with a value N, **When** the fake ends, **Then** its exit code is N.
4. **Given** a slow-lines mode with a delay D milliseconds, **When** the fake replays, **Then** it waits D milliseconds
   before each line.
5. **Given** `--help` or `--version`, **When** the fake is started, **Then** it prints its fixed help or version text and
   exits 0 without reading input or writing a record.

---

### User Story 2 - Check that the installed Claude Code has every flag the backend uses (Priority: P1)

Before a CLI lane is used, the operator (or a test) feeds the text of `claude --help` to the flag check. The check states
for each flag of the flag table whether the help lists it, and fails when a required flag is missing.

**Why this priority**: the backend's isolation and output format depend on these flags; running a cell on a version
that lacks one would silently change what the cell does.

**Independent Test**: run the check on the fake's help text (all flags present: pass), on the same text with one
required flag removed (fail, that flag named), and on a text without the optional `--max-turns` (pass, recorded absent).

**Acceptance Scenarios**:

1. **Given** a help text that lists every required flag, **When** the check runs, **Then** it passes and every required
   flag row says present.
2. **Given** a help text without one required flag (for example `--no-session-persistence`), **When** the check runs,
   **Then** it fails and the report names that flag as missing.
3. **Given** a help text without `--max-turns`, **When** the check runs, **Then** it still passes and the report records
   `--max-turns` as absent (optional), so a caller knows not to pass it.
4. **Given** a help text that lists `--bare`, **When** the check runs, **Then** the report records `--bare` as present but
   forbidden (never passed), and the result is unaffected.
5. **Given** the check runs on the fake's help text, **When** the report is written, **Then** it carries `mock: true`.

---

### User Story 3 - Know which flag a later feature may rely on (Priority: P2)

An engineer building the invoker (MG-1206) asks the flag report whether an optional flag may be passed. The answer comes
from the report, not from a hard-coded assumption.

**Why this priority**: keeps optional flags (turn cap, effort) honest across Claude Code versions.

**Independent Test**: query the report for `--max-turns` and `--effort` on help texts with and without them.

**Acceptance Scenarios**:

1. **Given** a report from a help text with `--effort` and without `--max-turns`, **When** a caller asks which optional
   flags may be passed, **Then** the answer is `--effort` only.

---

### Edge Cases

- A flag name that appears only inside another word or a description sentence (for example `--max-turns-foo` or the text
  "max turns") does not count as present: a flag counts only as a whole option token.
- A flag listed under an alias (for example `--allowed-tools` beside `--allowedTools`) counts when the name the backend
  passes is listed.
- An empty help text fails the check with every required flag missing.
- Help text with Windows line endings is read the same as with Unix line endings.
- The fake started without a fixture prints nothing and exits 0 after writing its record.
- The fake started with a fixture path that does not exist exits with code 3 and an error line on its error output.
- The record file is written before the replay starts, so a fake that is killed during a hang still leaves its record.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The project MUST provide a fake claude executable, built only as a test program, that replays the recorded
  stream named by the environment variable `FAKE_CLAUDE_FIXTURE` to its output, one line at a time, unchanged.
- **FR-002**: The fake MUST write a JSON record to the file named by `FAKE_CLAUDE_RECORD` before replaying, holding: the
  arguments it received in order (excluding the test-runner program name), its working folder, the names and values of
  the environment variables it received (credential-named variables with the value `[redacted]`, see Clarifications),
  and the length in bytes of the prompt read from its input.
- **FR-003**: The fake MUST support the modes, chosen by `FAKE_CLAUDE_MODE`: `replay` (default), `hang` (replay then wait
  without exiting), `silent_hang` (wait without output), `exit:N` (replay then exit with code N, an integer 0..255) and `slow:D` (wait D, an integer 0..60000,
  milliseconds before each line).
- **FR-004**: The fake MUST answer `--help` with a fixed help text that lists every flag of the flag table, and `--version`
  with the fixed text `0.0.0-fake (Claude Code fake)`, exiting 0 in both cases without reading input or writing a record.
- **FR-005**: The fake MUST NOT open any network connection, start any other program, or read any file other than the
  fixture it is given; it MUST NOT read any credential file.
- **FR-006**: The project MUST provide a flag table that lists each flag the backend uses with its class: required
  (`-p`/`--print`, `--output-format`, `--verbose`, `--include-hook-events`, `--model`, `--tools`, `--allowedTools`,
  `--disallowedTools`, `--strict-mcp-config`, `--mcp-config`, `--permission-mode`, `--no-session-persistence`,
  `--setting-sources`, `--settings`, `--disable-slash-commands`, `--system-prompt`), optional (`--max-turns`,
  `--effort`) or forbidden (`--bare`), with a one-line purpose each.
- **FR-007**: The flag check MUST read a help text and report, for every flag of the flag table, whether the text lists it
  as a whole option token (definition in Clarifications); it MUST NOT start any program or contact anything.
- **FR-008**: The flag check MUST fail when at least one required flag is absent and MUST name every absent required
  flag; absent optional flags and the presence of a forbidden flag MUST NOT change the result.
- **FR-009**: The flag report MUST answer which optional flags may be passed (exactly those present) and MUST state that a
  forbidden flag is never passed.
- **FR-010**: The flag report MUST be serialisable as JSON with the fields `schema`, `ok`, `mock`, `version_text`,
  `flags` (rows of `flag`, `class`, `present`, `purpose`) and `missing_required`; `mock` MUST be true when the help text
  came from the fake.
- **FR-011**: The flag table and the flag check MUST be free of Qt and network code (they live in the Qt-free core
  library beside the existing provider contract).
- **FR-012**: The recorded stream fixtures used by group A MUST be stored in one fixture folder for the CLI backend and
  MUST contain no real prompt, reply, account or credential data (hand-written examples in the documented stream-json
  shape only).

### Key Entities

- **Flag table entry**: flag name, class (required, optional, forbidden), purpose.
- **Flag report**: rows of (flag, class, present), missing required flags, ok, mock, version text.
- **Fake record**: arguments, working folder, environment (name to value), prompt length.
- **Recorded stream**: ordered JSON lines in the documented Claude Code stream-json shape.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: The fake's output for every group A fixture is byte-identical to the fixture (100% of fixtures).
- **SC-002**: The flag check on the fake's help text passes with 16 of 16 required flags present.
- **SC-003**: Removing any single required flag from the help text makes the check fail and name that flag (16 of 16
  cases).
- **SC-004**: The check on the recorded real finding (a help text like Claude Code 2.1.332's, without `--max-turns`)
  passes and records `--max-turns` absent.
- **SC-005**: Every flag report made from the fake's help text carries `mock: true` (100%).
- **SC-006**: All tests of this feature run offline in under 30 seconds in total and start no real `claude`.

## Assumptions

- The help text format is the one Claude Code prints today: options start with one or two dashes and appear as whole
  tokens, possibly with an alias after a comma. Descriptions in the text are ignored by the whole-token rule.
- The stream-json fixture shapes follow the gap analysis and the research amendment; exact key names are confirmed on
  the first dev-fixture cell (amendment v2 section 7), and fixtures are updated then as a new version.
- The real help text captured on 2026-12-11 is kept only as a recorded list of flags present and absent in research.md,
  not copied into the repository as a fixture.
- `--max-budget-usd` is not in the flag table: the owner's Q3 ruling sets no dollar cap.

## Out of Scope

- Starting the real `claude` (MG-1206), parsing streams into responses (MG-1207), the provider (MG-1208) and the auth
  preflight (MG-1209).
- Any real CLI cell; real cells wait on the owner's Q1 note in CLAUDE.md and a PM GO.
