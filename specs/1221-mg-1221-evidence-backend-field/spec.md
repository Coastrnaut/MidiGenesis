# Feature Specification: Evidence backend field (MG-1221)

**Feature Branch**: `feat/mg-1220-1224-cli-lanes` (group D of the Claude Code CLI experiment backend)

**Created**: 2026-12-11

**Status**: Draft

**Input**: Ledger MG-1221 (evidence-backend-field): "mg_evidence and the experiment records carry backend and the
cannot-match list per cell. Acceptance: records from both backends parse with the field; a missing field is refused."
Source: `docs/lab/engineering/claude-api-parity/cli-backend-gap-analysis.md` §2.5 and feature D2; research amendment v2
(`docs/lab/claude-code-arm/cli-backend-amendment-v2.md`, f663de224) §3 and §4.

Owner rulings cited (PM relay 17:40 EST 2026-12-11, "yea approved as recommended"; CLAUDE.md offline-default bullet,
amendment 2026-12-11):

- **Q2**: only lanes started with an explicit CLI backend use it; each cell records the host and the auth mode; the
  in-app path never uses the CLI.
- **Q5** (strict): CLI cells are a separate arm, never pooled with API cells; the CLI version is recorded per cell.
- **Q6**: Claude Code's stored credentials are never read, copied or logged.
- **Q7**: transcripts stay only in `out/` run folders, are never committed, and their hashes are recorded.
- **Q8**: research v2 isolation flags are recorded per cell.
- **Research C1** (MG-1212 FR-004): every cell records its `loop_turn_budget` and who counted the turns
  (`turns_counted_by`).

## Clarifications

### Session 2026-12-11

Autonomous run (CLAUDE.md overnight standing authorization): each answer is the recommended default, recorded as a
reversible lead decision.

- Q: Are fields beyond the contract allowed in a cell record? → A: Yes; unknown fields are ignored (producers such as
  MG-1212's loop record carry more), except secret-like names, which are refused (FR-010).
- Q: Does the check stop at the first defect or list all defects? → A: It stops at the first defect in input order
  (FR-008); one typed code per refusal keeps tests and operator action simple.
- Q: Is `mock: true` on a cell enough to excuse missing CLI fields? → A: No; mock cells carry every field. Only
  `cli_version` may be `not_reported` on a mock cell.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Check that every cell record names its backend (Priority: P1)

A research operator holds a file of experiment cell records (one record per line) from a lane that ran on the API, on
the CLI, or both. Before the records are used as evidence, the operator runs one check that confirms every record
names its backend and carries the fields that backend requires, and gets a short report per cell.

**Why this priority**: without the backend on each cell, CLI cells could be mistaken for API cells and pooled, which the
owner forbade (Q5). This is the acceptance of the ledger entry.

**Independent Test**: run the check on a fixture file holding one complete API cell and one complete CLI cell: both
parse, the check passes, and the report names each cell's backend.

**Acceptance Scenarios**:

1. **Given** a file with one complete API cell and one complete CLI cell, **When** the check runs, **Then** it exits 0
   and the report lists both cells with `backend` `api` and `cli`.
2. **Given** a CLI cell without `cli_version`, **When** the check runs, **Then** it refuses the file with code
   `backend_fields.missing`, names the cell and the field, and writes no report.
3. **Given** a cell without `backend`, **When** the check runs, **Then** it is refused with `backend_fields.missing`.

---

### User Story 2 - Refuse records that mix up backend facts (Priority: P2)

The operator must not be able to pass a record whose fields contradict its backend: an API cell carrying CLI-only facts,
a CLI cell whose turns were counted by the API, a cell with an unknown backend, or a CLI cell whose transcript lies
outside `out/`.

**Why this priority**: contradictory records would silently corrupt the separation of arms and the transcript rule.

**Independent Test**: one planted fixture per contradiction; each is refused with its own code.

**Acceptance Scenarios**:

1. **Given** an API cell carrying `cli_version`, **When** the check runs, **Then** it is refused with
   `backend_fields.api_has_cli_field`.
2. **Given** a CLI cell with `turns_counted_by` `api`, **When** the check runs, **Then** it is refused with
   `backend_fields.mismatch`.
3. **Given** a cell with `backend` `bedrock`, **When** the check runs, **Then** it is refused with
   `backend_fields.unknown_backend`.
4. **Given** a CLI cell whose `transcript_path` is `docs/lab/x.jsonl`, **When** the check runs, **Then** it is refused
   with `backend_fields.transcript_outside_out`.
5. **Given** a CLI cell whose cannot-match list lacks one of the four known differences, **When** the check runs,
   **Then** it is refused with `backend_fields.cannot_match_incomplete`.

---

### User Story 3 - Write a per-cell backend report (Priority: P3)

When the check passes, the operator may write a report file listing, per cell, the backend, attempt, mock flag, CLI
version and loop turn budget, so later checks (MG-1222) and write-ups can use it.

**Why this priority**: useful for MG-1222 and write-ups, but the pass or refusal alone already meets the acceptance.

**Independent Test**: run with an output path on the two-cell fixture; the file holds two rows in input order and the
same bytes on a second run.

**Acceptance Scenarios**:

1. **Given** a passing file and an output path, **When** the check runs twice, **Then** the report has the same bytes
   both times and lists the cells in input order.

### Edge Cases

- An empty file or a file with only blank lines is refused (`backend_fields.empty`): a check over zero cells proves
  nothing.
- A line that is not a JSON object is refused (`backend_fields.parse`), naming the line number.
- Two records with the same cell id and attempt are refused (`backend_fields.duplicate`).
- A record holding a top-level field whose name looks like a secret (contains `api_key`, `apikey`, `auth_token`,
  `access_token`, `authorization`, `credential`, `password` or `secret`; usage counters such as `output_tokens` are
  not secret-like) is refused (`backend_fields.secret_field`) and the value is never printed (Q6).
- `cli_version` `not_reported` is accepted only on a mock cell (`mock: true`); on a non-mock cell it is refused
  (`backend_fields.cli_version_unreported`), because the owner asked for the version per cell (Q5).
- `loop_turn_budget` outside 1..32 or not an integer is refused (`backend_fields.range`).

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The evidence tool MUST offer a read-only check, `mg_evidence backend-fields --in FILE [--out FILE]`, over a
  file of cell records, one JSON object per line, following the contract `mg.evidence.cell_backend/1`.
- **FR-002**: Every cell record MUST carry `cell_id` (non-empty text), `backend` (`api` or `cli`), `mock` (true or
  false), `attempt` (integer, at least 1), `requested_model` (non-empty text), `loop_turn_budget` (integer 1..32) and
  `turns_counted_by`, which MUST equal `backend` (research C1).
- **FR-003**: Every CLI cell MUST also carry: `cli_version` (Q5), `cli_binary_sha256` (64 lower-case hex), `host`
  (non-empty text) and `auth_mode` equal to `subscription` (Q2), `isolation_flags` (Q8), `cannot_match` (a list),
  `cost_basis` equal to `estimate_subscription`, and `transcript_sha256` (64 lower-case hex, Q7).
- **FR-004**: `isolation_flags` MUST be an object holding every research v2 §3 isolation item: `tools_off`,
  `strict_mcp_config`, `permission_mode`, `no_session_persistence`, `disable_claude_mds`, `disable_auto_memory`,
  `setting_sources`, `disable_all_hooks`, `disable_slash_commands` and `disallowed_tools`; a missing item is refused
  with `backend_fields.isolation_incomplete` naming the item. Values are recorded as given; the check judges presence,
  not the CLI's behaviour.
- **FR-005**: `cannot_match` MUST hold at least the four known differences of research v2 §4:
  `sampling_not_controlled`, `cli_system_prompt_wraps`, `tools_over_mcp` and `rerun_not_reproducible`; other entries
  are allowed.
- **FR-006**: An API cell MUST NOT carry any of the CLI-only fields of FR-003 and FR-004 (refused with
  `backend_fields.api_has_cli_field`).
- **FR-007**: When a CLI cell carries `transcript_path`, the path MUST be relative and start with `out/` (Q7); the
  check MUST NOT open the transcript.
- **FR-008**: The check MUST refuse the whole file at the first defect in input order with exit 7 and a typed code
  `backend_fields.<detail>` naming the line, the cell and the field; it MUST then write no report.
- **FR-009**: On success the check MUST exit 0 and, with `--out`, write a canonical report (schema
  `mg.evidence.backend_fields_report/1`) listing per cell, in input order: `cell_id`, `attempt`, `backend`, `mock`,
  `loop_turn_budget`, `cli_version` (CLI only), plus the counts per backend; the same input gives the same bytes.
- **FR-010**: The check MUST NOT read any file other than its input, MUST NOT read credential files or environment
  variables, MUST NOT start a program and MUST NOT contact a network (Q6, offline default); field names that look like
  secrets are refused without printing their values.
- **FR-011**: The contract `mg.evidence.cell_backend/1` MUST be written down in the feature's contracts so the
  producers (mg_real_run cells, MG-1215..1219, and the lane switch, MG-1220) can follow it.
- **FR-012**: Every test fixture MUST be synthetic (no real CLI or API cell) and every fixture cell MUST carry
  `mock: true`; no fixture is evidence.

### Key Entities

- **Cell record**: one experiment cell attempt; identity (`cell_id`, `attempt`), `backend`, `mock`, model, loop turn
  budget, and for CLI cells the CLI facts, isolation flags, cannot-match list, cost basis and transcript hash.
- **Backend fields report**: the per-cell summary written on success.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: A fixture holding one complete API cell and one complete CLI cell passes, 2 of 2 cells reported with the
  right backend.
- **SC-002**: 100% of the planted defect fixtures (each missing required field class, each contradiction of User
  Story 2 and each edge case) are refused with their own code, and none writes a report.
- **SC-003**: Two runs on the same input give byte-identical reports.
- **SC-004**: The check opens exactly one input file and starts no program in every test.

## Assumptions

- Producers write the records; this feature only defines and checks them. `mg_real_run`'s cell records (group C,
  MG-1215..1219) and the lane switch records (MG-1220) adopt the contract; until MG-1215 lands, tests use recorded
  fixtures labelled `mock: true`.
- `scripts/experiments/evidence.py` is not changed: the owner keeps experiment Python short, and `mg_evidence` is the
  authority on record checks (CLAUDE.md tooling rule). A later script step calls this command.
- The weekly usage readings (Q3) belong to the lane switch (MG-1220) and the lane log, not to the cell record checked
  here.
