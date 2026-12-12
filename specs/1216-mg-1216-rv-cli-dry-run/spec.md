# Feature Specification: real_validation CLI dry run (MG-1216)

**Feature Branch**: `feat/mg-1215-1219-rv-cli` (spec folder `specs/1216-mg-1216-rv-cli-dry-run`)

**Created**: 2026-12-11

**Status**: Draft

**Input**: User description: "MG-1216 real_validation CLI dry run. A no-send CLI dry run that builds the full claude -p
command, bridge config and cell record without starting the CLI. Acceptance: dry run output lists command, tools and
limits and starts no process. Gap analysis C2: per-cell bounds (turns, output cap, timeout, estimated USD from API
prices) and no child started; prints `run worst_estimate_usd`." Depends on MG-1215 (backend option) and MG-1212 (runner).

Owner rulings (PM relay 2026-12-11 17:40 EST, "yea approved as recommended"): Q2 CLI only with an explicit
`--backend cli`; Q3 no dollar cap on the CLI, per-cell turn and time caps (dollar figures are estimates only); Q6 no
credential is read; Q8 isolation flags recorded.

## Clarifications

### Session 2026-12-11

Autonomous run: recommended defaults, recorded as reversible lead decisions.

- Q: How is the system prompt shown in the planned command line, given it differs per request? → A: as the placeholder
  `<system prompt: per request, sha256 recorded at run time>`; no prompt text is in the dry plan.
- Q: Which tools are listed? → A: per loop cell the allowed CLI tool names (`mcp__mgcell__<tool>`): fullsong tool_use
  the MG-374 critique tool names; when the rich or gen-t set is chosen the cell adds `tools_extra` naming that set (its
  per-window tools depend on the window's snapshot and are listed at run time in the cell census); aisong each role's
  tool set (the MG-611 role tool table). Single-turn cells list none.
- Q: Does the dry run refuse when the share is missing? → A: no; the CLI books nothing, so the share checks do not apply
  (`caps.note` says so). It still refuses on the MG-1215 option, preflight and flag checks (exit 2/3 before the plan).
- Q: How is a CLI cell's estimate computed? → A: with the API backend's worst-case formula at the official prices: each
  CLI process counted as `max_turns` requests of `output_cap_tokens` output (single-turn: one request); it is labelled
  `estimate_basis: api_prices_worst_case` and never booked.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - See the planned CLI cells without starting anything (Priority: P1)

Before a CLI lane starts, the operator runs the cell with `--dry-run yes --backend cli` and reads what would run: the
command line, the bridge configuration, the tools, the limits and the estimated cost, with nothing started.

**Why this priority**: the lane must be checked before any subscription use; no process may start.

**Independent Test**: a fullsong and an aisong dry run with the fakes named; read dry-run.json and stdout.

**Acceptance Scenarios**:

1. **Given** `fullsong --backend cli --dry-run yes --variant tool_use`, **When** it runs, **Then** dry-run.json has a
   `cli_plan` with the single-turn command line, the loop command template, the bridge program and arguments and the
   isolation block, and each cell lists `max_turns`, `output_cap_tokens`, `timeout_seconds`, `worst_usd` (estimate) and
   the allowed tools.
2. **Given** the same dry run, **When** it ends, **Then** no process was started (the fake's record file is absent, the
   transport spy is all zero, and no wire log, cli-cells.jsonl or checkpoint exists), and stdout has
   `run worst_estimate_usd`.
3. **Given** an aisong CLI dry run, **When** it runs, **Then** each role loop's tools are listed with its turn budget.

### Edge Cases

- A real (non-mock) CLI dry run needs no `--authorization` and no share (as an API dry run needs no authorization).
- An API-key variable in the environment refuses the dry run (exit 3, MG-1215 preflight).
- A recorded help text lacking a required flag refuses the dry run (exit 3, `real.cli_flags`).

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: `--dry-run yes --backend cli` on fullsong and aisong runs the MG-1215 option checks, the auth preflight and
  the flag check, then writes the plan and stops before any chain, process, wire log, cell record or checkpoint.
- **FR-002**: dry-run.json carries `backend: cli` and a `cli_plan` block: `single_turn` {`argv`, `max_turns_control`,
  `effort_control`}, `loop` {`argv_template`, `bridge` {`program` file name, `args`}, `mcp_server: mgcell`} (when the
  run has tool loops), `isolation`, `preflight`, `flag_support`, `cli_version`, `binary_sha256`; no prompt text.
- **FR-003**: every cell carries `max_turns`, `output_cap_tokens`, `timeout_seconds`, `processes` (CLI processes at
  most), `worst_usd` (an estimate at API prices, labelled) and, for loop cells, `tools` (allowed CLI tool names).
- **FR-004**: `caps` for a CLI dry run holds only the note that nothing is booked to a spend file or the key ring; no
  share or cap refusal applies; the verdict is `accepted` unless another check refused.
- **FR-005**: stdout prints `backend: cli`, the per-cell lines and `run worst_estimate_usd <x>`.
- **FR-006**: the dry run starts zero processes and makes zero chain builds and sends (transport spy all zero; a dry
  run that sent fails as `real.dry_run_send`, as on the API backend).
- **FR-007**: API dry plans are unchanged apart from the MG-1215 `backend` field.
- **FR-008**: a refused CLI dry run (exit 2 or 3) writes no dry-run.json; exit codes match the MG-1215 option and
  preflight codes (2 usage, 3 preflight or flag refusal).

### Key Entities

- **CLI plan**: the `cli_plan` block of dry-run.json.

## Success Criteria *(mandatory)*

- **SC-001**: 100% of CLI dry runs start zero processes.
- **SC-002**: every CLI dry-run cell lists turn cap, output cap, time cap and estimate; loop cells list their tools.

## Assumptions

- The single-turn command line is built by group A's builder (MG-1206); the loop template follows group B's runner
  (MG-1212) plus the MG-1215 isolation extras.
- Time cap per cell = `--timeout` (MG-1217 adds the per-cell time cap option and replaces it there).
