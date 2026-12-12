# Feature Specification: real_validation CLI caps and usage ledger (MG-1217)

**Feature Branch**: `feat/mg-1215-1219-rv-cli` (spec folder `specs/1217-mg-1217-rv-cli-caps-ledger`)

**Created**: 2026-12-11

**Status**: Draft

**Input**: User description: "MG-1217 caps/ledger: CLI cells cost $0 in the API ledger but record usage source; the lane
stops at weekly usage +5 points or 85% (owner Q3); per-cell turn and time caps." Gap analysis C3 (`rv-cli-caps-ledger`):
per-cell caps and a separate `cli-usage.jsonl` ledger labelled "estimate: subscription", never touching the key ring or
the share spend files. Owner ruling Q3 (PM relay 2026-12-11 17:40 EST, "yea approved as recommended") replaces the
gap analysis's estimated-USD ceiling with the weekly-usage stop: the CLI lane has no dollar cap.

## Clarifications

### Session 2026-12-11

Autonomous run: recommended defaults, recorded as reversible lead decisions.

- Q: Where does the weekly usage percent come from, given mg_real_run never runs the CLI to ask? → A: from a usage
  reading file the lane keeps current (`--usage-file FILE`, schema `mg.cli_usage_reading/1`,
  `weekly_used_percent` 0..100 and `read_utc`), with the lane-start value given as `--usage-start PCT`. The lane
  driver (group D) writes the file; mg_real_run only reads it before each cell.
- Q: What happens when the reading cannot be read or is malformed? → A: fail closed: the cell is not started and the run
  stops with `cli.usage_unknown`.
- Q: Are the usage options required? → A: required for a real (non-mock) CLI run; optional with `--mock yes` (tests);
  refused with the API backend (`real.backend_options`).
- Q: What is the per-cell time cap? → A: `--cell-time-cap SECONDS` (30..3600) on the CLI backend; default the run's
  `--timeout`; it is the wall clock of each CLI process (single-turn and tool loop). The turn cap is 1 for single-turn
  cells and the loop turn budget (MG-1215) for loops; the output cap is `--max-tokens` passed through the CLI's output
  token setting.
- Q: What exit code does a mid-run usage stop give? → A: the same as any other halted run of that command (the halt
  reason in the result record says `cli.usage_stop` or `cli.usage_unknown`); only the before-start refusal is exit 3 by
  itself.
- Q: Is an estimated-USD ceiling enforced? → A: no (owner Q3); the estimate is recorded per cell, never enforced or
  booked.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Stop the lane at the weekly usage limit (Priority: P1)

A CLI lane starts at a recorded weekly usage percent; before every cell mg_real_run reads the lane's current reading
and stops when usage has risen 5 points or reached 85%.

**Why this priority**: owner Q3; subscription usage is shared with the owner's own work.

**Independent Test**: mock CLI runs with readings below and at the limits.

**Acceptance Scenarios**:

1. **Given** `--usage-start 10` and a reading of 12, **When** the run starts, **Then** cells run normally and each
   cli-usage.jsonl row records the reading.
2. **Given** `--usage-start 10` and a reading of 15, **When** the first cell is due, **Then** no process starts, the run
   stops with `cli.usage_stop` (reason `delta`), and the result record names the halt reason.
3. **Given** a reading of 85 or more, or `--usage-start` 85 or more, **When** the run starts, **Then** it is refused
   before anything starts (exit 3, `cli.usage_stop`, reason `ceiling`).
4. **Given** a missing or malformed reading file, **When** a cell is due, **Then** the cell is not started and the run
   stops with `cli.usage_unknown`.

### User Story 2 - Record CLI usage apart from the API ledger (Priority: P1)

Every CLI cell's usage goes to `<out>/cli-usage.jsonl`, labelled as a subscription estimate; spend files and the key
ring are never touched.

**Independent Test**: a mock CLI run with a spend file present; its sha256 is unchanged; cli-usage.jsonl rows exist.

**Acceptance Scenarios**:

1. **Given** a mock CLI run, **When** it ends, **Then** cli-usage.jsonl has one row per started cell with
   `label: "estimate: subscription"`, `cost_basis: estimate_subscription`, `charged_usd: 0`, the token usage, the
   usage source (`cli_reported` or `not_reported`), the API-price estimate and the reading used.
2. **Given** a spend file at `--spend-file`, **When** the CLI run ends, **Then** its bytes are unchanged.

### User Story 3 - Per-cell turn and time caps (Priority: P2)

**Acceptance Scenarios**:

1. **Given** `--cell-time-cap 45`, **When** a CLI cell runs, **Then** its process wall clock is 45 s and the cell record
   names `time_cap_seconds: 45`, `turn_cap` and `output_cap_tokens`.
2. **Given** `--cell-time-cap 10` or `4000`, **When** parsed, **Then** exit 2.

### Edge Cases

- A reading above 100 or below 0, or a missing `weekly_used_percent`, is malformed (`cli.usage_unknown`).
- A usage-limit message from the CLI itself (`cli.usage_limit`, MG-1207) halts the run like any CLI failure.
- The stop never resends or switches backend (owner Q4); the lane decides what follows.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: `--usage-file FILE` and `--usage-start PCT` (0..100, number) are accepted on fullsong and aisong with
  `--backend cli` only; both or neither; required on a non-mock CLI run (exit 2 otherwise).
- **FR-002**: before anything starts, a CLI run with usage options refuses (exit 3, `cli.usage_stop`, reason
  `ceiling`) when the start or the current reading is at least 85.
- **FR-003**: before every CLI cell (single-turn request or tool loop) the reading is read; when it is at least
  start + 5 (`delta`) or at least 85 (`ceiling`) the cell is not started, the run halts with `cli.usage_stop`, and the
  wire log records an event `usage_stop` with the reading, start and reason; an unreadable or malformed reading halts
  with `cli.usage_unknown`.
- **FR-004**: `--cell-time-cap SECONDS` (30..3600; CLI only) sets each CLI process's wall clock; default `--timeout`.
- **FR-005**: tool loops pass the output cap (`--max-tokens`) to the CLI as the output token setting; single-turn cells
  already do (MG-1208).
- **FR-006**: every CLI cell record carries `caps` {`turn_cap`, `time_cap_seconds`, `output_cap_tokens`}.
- **FR-007**: `<out>/cli-usage.jsonl` (schema `mg.rv.cli_usage/1`) gets one row per started CLI cell: key, kind,
  input/output/cache tokens, `usage_source`, `estimate_usd_api_prices`, `label`, `cost_basis`, `charged_usd: 0`,
  `weekly_used_percent` (reading before the cell, or null without usage options), `usage_start`, attempt, mock.
- **FR-008**: no CLI run writes a spend file, a key-ring ledger or a share file; the result record's `cli` block sums
  the estimate (`estimate_usd_api_prices`) and names `cost_basis`.
- **FR-009**: the dry plan (MG-1216) shows `time_cap_seconds` from `--cell-time-cap` and the usage options.

### Key Entities

- **Usage reading**: `mg.cli_usage_reading/1` {weekly_used_percent, read_utc} kept by the lane.
- **CLI usage row**: `mg.rv.cli_usage/1`.

## Success Criteria *(mandatory)*

- **SC-001**: 0 CLI cells start once the reading reaches start + 5 or 85.
- **SC-002**: spend files are byte-identical before and after a CLI run.
- **SC-003**: 100% of started CLI cells have a cli-usage.jsonl row.

## Assumptions

- The lane driver (group D, MG-1220..1224) writes the usage reading from Claude Code's own usage display; mg_real_run
  never queries Claude Code.
- The API-price estimate uses the same price table as the API backend (`claudePrice`).
