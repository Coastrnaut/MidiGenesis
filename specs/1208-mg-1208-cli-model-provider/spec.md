# Feature Specification: MG-1208 CLI model provider

**Feature Branch**: `feat/mg-1205-1209-cli-adapter` (group A of the Claude Code CLI experiment backend, MG-1205..1209)

**Created**: 2026-12-11

**Status**: Draft

**Input**: Ledger entry MG-1208 (predecessors MG-1206, MG-1207). Scope: a ModelProvider that runs single-turn requests
through the CLI; the provider factory gains backend=cli for experiment lanes only; cell records log backend: cli.
Acceptance: a fake single-turn request returns a parsed response through the provider factory; records carry
backend: cli. Sources: gap analysis docs/lab/engineering/claude-api-parity/cli-backend-gap-analysis.md (feature A4)
and research amendment v2 section 4 (per-cell record fields).

## Clarifications

### Session 2026-12-11

- Q: Should the CLI get its own provider kind, or count as Claude? → A: Claude. A new kind would bypass the consent and remote rules that key on Claude; the provider name `claude-code-cli` and the record's `backend: "cli"` keep the arm separate (Q5).
- Q: Which factory entry points may build a CLI chain? → A: Only the new `experiment_cli` entry point and `test`; every other entry point gets `factory.cli_entry` (Q2: the in-app path never uses the CLI).
- Q: Does the budget layer count Claude Code's cost estimate? → A: No. The chain is not billable per token, so no unpriced refusal applies; the estimate goes only into the stream record as `cost_estimate_usd` (Q3).
- Q: Where does the cell record live, and who writes it to disk? → A: The provider keeps the last record in memory (`lastCellRecord()`); the lane driver writes it into the run folder under out/ next to the transcript (Q7). This feature writes only the transcript, through the invoker.
- Q: What is allowed in a request's system prompt and user text? → A: The system prompt goes on the command line (at most 24,000 bytes, MG-1206 rule); the user text goes on standard input with no size limit beyond the 64 MiB output bound; neither is ever stored in the record.

## Background

MG-1206 starts one bounded `claude -p` run and MG-1207 parses what it wrote. This feature joins them behind the same
provider interface every MidiGenesis caller uses, so an experiment lane can send a single-turn request (one system
prompt, one user turn) to Claude Code exactly as it would to the Claude Messages API, and get back the same kind of
response. It also adds the CLI as a third adapter choice of the provider factory, so the CLI provider is wrapped in the
same validation, audit, privacy, budget and consent layers as the API adapter, and writes a per-cell record that marks
the cell as a CLI cell.

Names used below:
- **CLI provider**: the provider named `claude-code-cli`; provider kind Claude (so every remote and consent rule for
  Claude applies), never billed per token.
- **experiment entry point**: the new factory entry point `experiment_cli`; the only non-test entry point allowed to
  build a CLI chain.
- **cell record**: the JSON record of one CLI run (schema `mg.claude_cli.cell_record/1`): `backend: "cli"`, mock flag,
  CLI version, auth mode, isolation flags, command-line hash, output hash, transcript hash, the parsed stream record
  and the run limits.

## Owner rulings that apply (2026-12-11 ~17:40 EST via the PM, verbatim "yea approved as recommended")

- **Q2**: the CLI is used only by experiment lanes started explicitly with `--backend cli`; the cell record logs the CLI
  host and the auth mode; the in-app path never uses the CLI. Here: the factory builds a CLI chain only for the
  experiment entry point (and the test entry point); every studio, composer and check entry point is refused.
- **Q3**: no dollar cap; each cell has a turn cap and a time cap. Here: the provider passes the cell's turn cap and wall
  and idle limits to the invoker; the budget layer treats the CLI as not billable per token and never books Claude
  Code's cost estimate as spend. The weekly-usage stop rule (5 points or 85%) belongs to the lane driver (MG-1210+).
- **Q4**: the last-key refusal rule stays; a lane switches to the CLI only when its protocol names the switch in
  advance, announced and logged, and the refused cell reruns as attempt 2 of the same cell. Here: the provider never
  switches by itself; it only runs when the lane built it; the cell record has `attempt` and `switched_from` fields the
  lane fills.
- **Q5 (strict)**: CLI cells are a separate arm, never pooled with API cells; the CLI version is recorded per cell.
  Here: every cell record has `backend: "cli"`, `arm_backend: "cli"` and `cli_version`.
- **Q6**: Claude Code's stored credentials are never read, copied or logged. Here: the provider reads no file except
  what the invoker gives it, and records only the auth mode label.
- **Q7**: CLI transcripts go only to the run folder under out/ and only their hashes are recorded. Here: the provider
  passes the caller's transcript folder to the invoker and records the transcript hash, never its text.
- **Q8**: research v2's isolation flags are used and recorded on every cell. Here: the cell record lists the isolation
  flags and isolation variables that were applied.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Single-turn request through the factory (Priority: P1)

An experiment lane builds a chain with the CLI configuration through the provider factory under the experiment entry
point and sends one single-turn request.

**Why this priority**: this is the acceptance of the ledger entry.

**Independent Test**: build a chain against the fake claude replaying the success fixture and send one request.

**Acceptance Scenarios**:

1. **Given** a factory chain built with the CLI configuration (fake claude, success fixture, consent granted) under the
   experiment entry point, **When** a single-turn request with model `claude-opus-5-5` is sent, **Then** the response is
   ok, text `Fake plan text for tests.`, provider kind Claude, `isMock` true, and the chain's layers are validation,
   audit, privacy, budget, adapter.
2. **Given** the same chain, **When** the cell record is read from the provider, **Then** it has `backend: "cli"`,
   `arm_backend: "cli"`, `mock: true`, `cli_version: "0.0.0-fake"`, the isolation flags, the command-line hash and the
   output hash.
3. **Given** a transcript folder in the configuration, **When** the request is sent, **Then** the transcript file exists
   in that folder and the record holds its SHA-256 and no reply text.

---

### User Story 2 - Refuse what the CLI backend does not do (Priority: P1)

**Acceptance Scenarios**:

1. **Given** a request with more than one turn, with tools, with an output schema or with tool results, **When** sent,
   **Then** the failure is `cli.unsupported_request` (unsupported kind) and the fake is never started.
2. **Given** no consent (the embedded consent check missing or false), **When** sent, **Then** `consent.required` and
   nothing is started.
3. **Given** a request model different from the configured pinned model, **When** sent, **Then** `cli.model_invalid`.
4. **Given** a cancel before or during the run, **When** sent, **Then** `cli.cancelled` and the child is stopped.

---

### User Story 3 - The factory keeps the CLI to experiment lanes (Priority: P1)

**Acceptance Scenarios**:

1. **Given** a CLI configuration under any studio, composer, check, smoke, hybrid or judge entry point, **When** the
   chain is built, **Then** the build fails with `factory.cli_entry` and nothing is built.
2. **Given** a CLI configuration together with a Claude or local configuration, **Then** `factory.adapter_config`.
3. **Given** a CLI configuration with a key ring, key-file accounts or a payload approval, **Then**
   `factory.cli_options` (those belong to the HTTP API path).
4. **Given** a CLI chain without any consent source, **Then** `factory.consent_missing`.
5. **Given** a CLI chain, **When** a payload preview is asked for, **Then** it names the destination as Claude Code on
   this computer, leaves the computer, has an empty body and no URL.

### Edge Cases

- The run fails (timeout, start failure, malformed stream): the response carries the invoker's or parser's failure and
  the cell record is still written with the failure code; nothing is resent.
- A void or API-key-source result: the cell record marks `void: true` so the lane counts it as not started.
- The response is empty text with stop reason end_turn: returned as is (the caller decides).
- The process environment has an API-key variable: refused by the preflight of MG-1209 before any start.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The CLI provider MUST implement the provider interface (name `claude-code-cli`, kind Claude, remote,
  consent required, no tool use, system prompt supported, not structured output) and report `isMock` from its
  configuration (true for the fake).
- **FR-002**: The provider MUST accept only single-turn requests (exactly one user turn, no tool calls or results, no
  tools, no output schema) and refuse others with `cli.unsupported_request` before starting anything.
- **FR-003**: The provider MUST check its embedded consent before starting anything (`consent.required` otherwise).
- **FR-004**: The provider MUST refuse a request model different from its pinned model with `cli.model_invalid`.
- **FR-005**: The provider MUST run the invoker with the system prompt on the command line, the user text on standard
  input, the pinned model, the turn cap, the effort and the run limits of its configuration, and parse the output with
  the expectations (pinned model, allowed tools empty, allowed MCP servers empty).
- **FR-006**: The provider MUST return the parsed response, or the invoker's failure when the run did not exit by itself,
  and MUST NOT retry or resend.
- **FR-007**: The provider MUST keep the last cell record (`mg.claude_cli.cell_record/1`) with: backend, arm_backend,
  mock, cli_version, auth_mode, isolation flags (the fixed flags) and variable names, argv SHA-256 (of the command line
  joined by NUL), stdout SHA-256, transcript SHA-256 and file name (or empty), run end, exit code, elapsed ms,
  max_turns_control, effort_control, void flag, attempt (default 1), switched_from (default empty) and the stream record.
- **FR-008**: The factory MUST accept a CLI configuration as the third adapter choice (exactly one of Claude, local, CLI)
  and build the same layers as for Claude except account failover, key ring and payload binding.
- **FR-009**: The factory MUST refuse a CLI configuration for any entry point other than `experiment_cli` and `test`
  (`factory.cli_entry`), and with key ring, accounts or payload approval (`factory.cli_options`).
- **FR-010**: The budget layer MUST treat a CLI chain as not billable per token (no unpriced refusal), and the provider
  MUST never report Claude Code's cost estimate as usage cost.
- **FR-011**: The architecture rule that only the factory constructs the HTTP adapters MUST cover the CLI provider too.
- **FR-013**: Before starting anything the provider MUST check, in this order: request shape (FR-002), request model
  (FR-004), consent (FR-003), a pending cancel (`cli.cancelled`); the first failing check is returned and no process is
  started.
- **FR-012**: Tests MUST use only the fake claude and every response and record from them MUST be marked mock.

### Key Entities

- **ClaudeCodeCliConfig**: run configuration (MG-1206), pinned model, turn cap, effort, optional flag support, embedded
  consent, fake flag, auth mode label (from MG-1209), CLI version text, binary SHA-256.
- **CliCellRecord**: see FR-007.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: One fake single-turn request through the factory returns the fixture text and a cell record with
  `backend: "cli"` (acceptance of the ledger entry).
- **SC-002**: 100% of the non-experiment entry points (8 of 8) are refused for a CLI configuration.
- **SC-003**: Every refused request (4 kinds) starts no process (no fake record file is written).
- **SC-004**: No cell record contains reply text, prompt text or a credential value.

## Assumptions

- The weekly-usage stop rule and the lane-level `--backend cli` switch are implemented by the lane driver (later group);
  this feature only gives them the provider, the entry point and the record.
- The CLI host recorded in the cell record is the auth mode plus the CLI version and binary hash (MG-1209), not a
  network host (Claude Code chooses its own endpoint).

## Out of Scope

- Multi-turn and tool loops (group B), the lane driver and its usage rule, the in-app path (never uses the CLI, Q2).
