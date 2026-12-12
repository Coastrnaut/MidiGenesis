# Feature Specification: real_validation backend option (MG-1215)

**Feature Branch**: `feat/mg-1215-1219-rv-cli` (spec folder `specs/1215-mg-1215-rv-backend-option`)

**Created**: 2026-12-11

**Status**: Draft

**Input**: User description: "MG-1215 real_validation backend option. real_validation and mg_real_run take --backend
api|cli per cell; the choice is logged and written in every cell record. Acceptance: dry plans with each value name the
backend in the record; no value means api. Gap analysis C1 (docs/lab/engineering/claude-api-parity/cli-backend-gap-analysis.md),
plus the loop turn budget option (research C1), the `mg_real_run tool-bridge` entry point (MG-1210 FR-008) and the tool
census in CLI cell records (MG-1213), all left to this feature by group B."

## Owner rulings (PM relay 2026-12-11 17:40 EST, "yea approved as recommended")

- Q2: the CLI backend is used only by lanes started with an explicit `--backend cli`; host and auth mode are recorded; the
  in-app path never uses the CLI.
- Q5: CLI cells are a separate arm, never pooled with API cells; the CLI version is recorded per cell.
- Q6: Claude Code's stored credentials are never read, copied or logged.
- Q7: transcripts only in `out/` run folders, never committed; their hashes are recorded.
- Q8: the isolation flags and variables are recorded on every CLI cell.

## Clarifications

### Session 2026-12-11

Autonomous run (CLAUDE.md "Work autonomously"): recommended defaults, recorded as reversible lead decisions.

- Q: The single-turn fake (group A) and the tool-loop fake (group B) are different test programs; how does a mock run
  name both? → A: `--cli-program` (+ `--cli-program-args`) runs single-turn requests; mock runs may add
  `--cli-loop-program`/`--cli-loop-program-args` for tool loops and `--cli-bridge-program`/`--cli-bridge-args` for the
  bridge (mock only); a real run uses `--cli-program` for both and this `mg_real_run` with `tool-bridge` as the bridge.
- Q: What loop turn budget applies when `--loop-turn-budget` is not given? → A: the run's current default (fullsong 8,
  gen-t its turn bound, aisong the role policy's limit); the record always holds the effective value.
- Q: Where do CLI cell records go? → A: one line per CLI cell in `<out>/cli-cells.jsonl` (schema `mg.rv.cli_cell/1`),
  next to `result.json` and `wire.jsonl`; the result record counts them.

## User Scenarios & Testing *(mandatory)*

Users: the lead and the lane drivers that start `mg_real_run` cells, and the research session that reads the records.

### User Story 1 - Choose the backend per cell (Priority: P1)

A lane starts a cell with `--backend api` (or no backend option) exactly as today, or with `--backend cli` to run the
same cell through Claude Code. The run prints and logs which backend it used, and the result record names it.

**Why this priority**: without the option no experiment can run on the CLI when the API keys run out.

**Independent Test**: run `fullsong --dry-run yes` with no backend, with `api` and with `cli`; read the records.

**Acceptance Scenarios**:

1. **Given** a fullsong dry plan with no `--backend`, **When** it runs, **Then** the record says `backend: api` and the
   plan is the same as before this feature apart from that field.
2. **Given** a dry plan with `--backend cli`, **When** it runs, **Then** the record says `backend: cli` and nothing is
   started.
3. **Given** `--backend other`, **When** the run starts, **Then** it exits 2 with `real.backend_invalid` and does nothing.
4. **Given** `--backend cli` on resume, resolve, connect, bench or production, **When** the run starts, **Then** it exits 2
   with `real.backend_unsupported` and does nothing.

---

### User Story 2 - A CLI cell runs end to end on the fake CLI (Priority: P1)

With `--backend cli --mock yes` a fullsong (plan_only or tool_use, gen-t included) or aisong cell runs over the fake
Claude Code program. Single-turn requests go through the CLI model provider (MG-1208); tool loops go through the CLI
tool-loop runner (MG-1212), whose bridge is `mg_real_run tool-bridge --pipe NAME`. Every CLI cell record carries the
backend, `mock`, the CLI version, the program's SHA-256, the auth mode, the isolation flags and variables, the
divergences and, for tool loops, the tool census.

**Why this priority**: it proves the option drives the CLI path, not only a label.

**Independent Test**: in-process `mgrv::run` with the fake programs; read `result.json` and `cli-cells.jsonl`.

**Acceptance Scenarios**:

1. **Given** a plan_only fullsong with `--backend cli --mock yes` on the single-turn fake, **When** it runs, **Then** each
   window's request starts one fake process, each cell record has `backend: cli`, `mock: true`, `cli_version`,
   `binary_sha256`, `auth_mode`, the isolation block and `cli_divergences`, and the result record says `backend: cli`.
2. **Given** an aisong or a tool_use fullsong (gen-t too) with `--backend cli --mock yes` on the tool-loop fake, **When**
   it runs, **Then** each loop record holds `loop_turn_budget`, `turns_counted_by: cli` and the tool census.
3. **Given** an API-key variable in the environment, **When** a CLI run starts, **Then** it exits 3 with
   `cli.api_key_env`, starts no process and writes the variable's name only.
4. **Given** `--backend cli` together with `--share`, `--key-file` or `--key-ring-ledger`, **When** the run starts,
   **Then** it exits 2 with `real.backend_options` (no API key or ring is touched on the CLI backend).

---

### User Story 3 - One loop turn budget on both backends (Priority: P2)

`--loop-turn-budget N` (1..32) sets the tool loop's provider-call limit on the API and the `--max-turns` limit on the
CLI. The result record holds `loop_turn_budget` and `turns_counted_by`; a loop whose own budget differs from the run's
(the gen-t turn bound, for example) is recorded with `loop_budget_pair.comparable: false` and the flag
`loop_turn_budget_mismatch`.

**Why this priority**: research C1 needs equal budgets before API and CLI cells can be compared.

**Independent Test**: dry plans and mock runs with and without the option; read the records.

**Acceptance Scenarios**:

1. **Given** `--loop-turn-budget 5`, **When** a tool_use cell runs on either backend, **Then** the record says
   `loop_turn_budget: 5` and the CLI command line holds `--max-turns 5`.
2. **Given** `--loop-turn-budget 0` or `33`, **When** the run starts, **Then** it exits 2.

### Edge Cases

- `--cli-program` missing or not a file on a CLI run that is not a dry run: exit 2 `real.cli_program`, nothing started.
- `--cli-version` missing on a CLI run: exit 2 `real.cli_version` (the CLI is never run to ask for it).
- `--cli-program-args`, `--cli-loop-program[-args]` or `--cli-bridge-program`/`--cli-bridge-args` without `--mock yes`:
  exit 2 (test seams only).
- `--cli-*` options with the API backend: exit 2 `real.backend_options`.
- The `tool-bridge` subcommand without `--pipe NAME`: exit 2; it never reads a file, starts a process or opens a network
  connection; it serves only the named local pipe.
- A real (non-mock) CLI run still needs `--authorization` (MG-1078) like every real run.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: `--backend` accepts `api` and `cli`; no value means `api`; any other value exits 2 with
  `real.backend_invalid` before anything else is done.
- **FR-002**: `fullsong` (every variant that calls a provider, gen-t included) and `aisong` accept `cli`; `resume`,
  `resolve`, `connect`, `bench` and `production` refuse it with exit 2 `real.backend_unsupported`.
- **FR-003**: a CLI run needs `--cli-program` and `--cli-version`; `--cli-program-args` (comma-separated leading
  arguments) is accepted only with `--mock yes`; `--share`, `--key-file` and `--key-ring-ledger` are refused with the
  CLI backend (`real.backend_options`), and `--cli-*` options are refused with the API backend.
- **FR-004**: before any CLI process starts, the MG-1209 auth preflight runs on this process's environment; an API-key
  variable refuses the run (exit 3, `cli.api_key_env`, names only); the preflight line is printed and written to the
  wire log; no credential file is read (Q6).
- **FR-005**: single-turn requests of a CLI run go through the provider factory's `experiment_cli` entry (MG-1208);
  tool loops go through the MG-1212 runner with the MG-1210 bridge started as `<mg_real_run> tool-bridge --pipe NAME`
  (a mock run may name another bridge program through the test seam).
- **FR-006**: `mg_real_run tool-bridge --pipe NAME` serves the bridge (MG-1210 `toolBridgeMain`) with no authorization,
  share, key or chain.
- **FR-007**: `--loop-turn-budget N` (1..32) sets the tool loop limit on both backends; result records carry
  `loop_turn_budget` and `turns_counted_by`; each CLI loop record carries `loop_budget_pair` with `comparable` and, on a
  mismatch, `flag: loop_turn_budget_mismatch`.
- **FR-008**: every result record carries `backend`; a `backend: <api|cli>` line is printed on stdout before the first
  send; on a CLI run it is also written to `wire.jsonl` as a `backend` event before the first send (an API run's wire
  log stays unchanged, so its first line is still the key-ring or dispatch line existing readers expect).
- **FR-009**: every CLI cell (single-turn request or tool loop) appends one record to `<out>/cli-cells.jsonl` with
  `backend: cli`, `mock`, `cli_version`, `binary_sha256`, `auth_mode`, `isolation` (flags and variable names),
  `cli_divergences` and, for loops, the MG-1213 `census`; no prompt, reply or credential text (hashes only, Q7).
- **FR-010**: a CLI run's result record carries a `cli` block: program file name (no folder), program SHA-256,
  CLI version, auth mode, isolation, the count of CLI cells, and `arm: cli` (never pooled, Q5).
- **FR-011**: with `--mock yes` the run starts only the fake programs given by `--cli-program`; every record is
  `mock: true` and never evidence.
- **FR-013**: a real (non-mock, non-dry) CLI run needs `--provider claude` and an `mg.auth/1` record (MG-1078) of the
  new mode `subscription` (provider `claude-cli`, share `none`, cap 0, the command named); a `paid` record does not
  authorize a CLI run and a `subscription` record does not authorize an API run (`auth.mismatch`). `--consent denied`
  stops a CLI run as it stops an API run.
- **FR-012**: the API backend's behaviour, records and wire lines are unchanged apart from the added `backend` field
  and the loop budget fields (no `backend` wire event on API runs).

### Key Entities

- **Backend choice**: `api` | `cli`, one per run (one cell per lane invocation).
- **CLI cell record**: one line of `cli-cells.jsonl` (schema `mg.rv.cli_cell/1`).
- **Loop turn budget**: the per-loop turn limit shared by both backends.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 100% of result records of fullsong and aisong runs name the backend; runs without the option say `api`.
- **SC-002**: an unknown backend value or an unsupported command with `cli` starts zero processes and exits 2.
- **SC-003**: every CLI cell record of a mock run has all FR-009 fields; zero records contain prompt or reply text.
- **SC-004**: a CLI run with an API-key variable set starts zero processes.

## Assumptions

- Dependencies: MG-1205..1209 (group A) and MG-1210..1213 (group B) on integ/cli-ab. Lane drivers, evidence fields and
  repo checks are group D (MG-1220..1224); this feature only writes the records they read.
- The CLI tool-loop runner keeps group B's interim process invoker (recorded divergence `invoker: interim`).
- bench and production on the CLI are out of scope here (refused); a later id can add them.
- The CLI version text comes from the lane (it ran `claude --version` once); `mg_real_run` never runs the CLI to ask.
