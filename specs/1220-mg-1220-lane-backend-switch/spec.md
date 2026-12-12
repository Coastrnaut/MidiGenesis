# Feature Specification: Announced lane backend switch (MG-1220)

**Feature Branch**: `feat/mg-1220-1224-cli-lanes` (group D of the Claude Code CLI experiment backend)

**Created**: 2026-12-11

**Status**: Clarified

**Input**: Ledger MG-1220 (lane-backend-switch, depends on MG-1215): "After a spend refusal on a lane's last key, a lane
may switch to CLI only when announced and recorded; the refused cell reruns as the same cell as attempt 2 with attempt 1
kept. Acceptance: Planted refusal: switch line logged, attempt 2 same cell with backend=cli, attempt 1 log kept; no switch
without the flag." Source: `docs/lab/engineering/claude-api-parity/cli-backend-gap-analysis.md` §2.4 and feature D1;
research amendment v2 (`docs/lab/claude-code-arm/cli-backend-amendment-v2.md`, f663de224) §5.

Owner rulings cited (PM relay 17:40 EST 2026-12-11, "yea approved as recommended"; CLAUDE.md offline-default bullet,
amendment 2026-12-11):

- **Q2**: the CLI is used only by lanes started with an explicit CLI backend, or switched by this announced step; the
  in-app path never uses it.
- **Q3**: a CLI lane stops when weekly usage has risen 5 points since the CLI segment started, or reaches 85%; per-cell
  turn and time caps (the caps themselves are MG-1217's).
- **Q4**: a switch happens only when the lane protocol names it in advance; it is announced and logged; the refused cell
  reruns as attempt 2 of the same cell.
- CLAUDE.md "Paid key switching": a spend refusal on a lane's last key stops that lane; a 429 rate limit never switches
  keys. This feature adds the one owner-approved continuation (Q4); it never applies to a 429.

**Dependency note (pipelined, CLAUDE.md schedule rule 2)**: MG-1215 (group C) adds `--backend cli` to `mg_real_run`. It
has not started. This feature implements the switch decision, the announcement and the rerun specification against a
documented seam: the rerun specification carries the extra run arguments `--backend cli` and the attempt number, and
the driver that launches `mg_real_run` appends them. Tests use synthetic lane logs and cell specifications
(`mock: true`); no `mg_real_run` and no real CLI is started.

## Clarifications

### Session 2026-12-11

- Q: Does the switch step itself launch the attempt-2 run? → A: No. It writes the rerun specification only; the lane
  driver launches the run (with `rerun_args`, MG-1215's `--backend cli`) after the guard passes. Keeps the step offline
  and testable without `mg_real_run`.
- Q: Which refusal counts when the cell has several stop lines? → A: The cell's last stop line in the log
  (`spend_refusal` or `rate_limit`); a later `rate_limit` after a spend refusal means the switch is refused.
- Q: Is the weekly limit compared as "risen 5 points or more" or "more than 5"? → A: 5 points or more stops
  (`now - start >= 5`), and 85% or more stops, matching research amendment v2 §5 and owner Q3 ("+5 points or 85%").
- Q: May the lane switch back to the API later? → A: Not inside a cell (v2 §5). This feature has no back-switch command;
  a later return is a new lane under its own protocol.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Announced switch after a last-key spend refusal (Priority: P1)

A lane runs on the API. Its protocol, written and hashed before the lane started, names the CLI switch. The lane's last
approved key returns a spend refusal on a cell; the driver stops. The operator (or the driver under a standing GO) runs
the switch step. It checks the protocol and the refusal, writes the announcement line into the lane log, writes the
switch marker, and writes the rerun specification of the same cell as attempt 2 on the CLI backend, keeping attempt 1's
log untouched.

**Why this priority**: the ledger acceptance; it keeps paid work moving when credits run out without a silent switch.

**Independent Test**: a planted lane log with the protocol hash logged before a last-key spend refusal, a protocol
naming the switch and an attempt-1 log: the switch passes, the lane log gains one `backend_switch` line, the marker
exists, and the attempt-2 specification has the same row, brief, seed, settings and order, `attempt: 2`,
`backend: cli`, and attempt 1's log path and unchanged hash.

**Acceptance Scenarios**:

1. **Given** the planted refusal, **When** the switch runs, **Then** it exits 0, the lane log ends with one
   `backend_switch` line naming the lane, cell, refused attempt 1, rerun attempt 2, key label and protocol hash, the
   marker `backend-switched.txt` names lane, time and reason, and the attempt-1 log's bytes are unchanged.
2. **Given** the same inputs but a protocol that does not name the switch, **When** the switch runs, **Then** it is
   refused (`lane_switch.not_named`), and nothing is written.

---

### User Story 2 - No CLI cell without an explicit start or an announced switch (Priority: P1)

Before each CLI cell, the driver asks the guard step whether a CLI cell may start. The guard allows it only when the lane
was started with an explicit CLI backend or the lane's switch marker exists, and only while weekly usage is within the
owner's limits; it logs both usage readings per cell.

**Why this priority**: "no switch without the flag" (acceptance) and the weekly stop (Q3).

**Independent Test**: guard without a marker and without an explicit start is refused; with the marker it passes and logs
the readings; a reading 5 points above the start or at 85% is refused.

**Acceptance Scenarios**:

1. **Given** no marker and no explicit CLI start, **When** the guard runs, **Then** it is refused (`lane_switch.no_marker`).
2. **Given** the marker, weekly start 40 and now 44, **When** the guard runs, **Then** it passes and appends a
   `cli_cell_guard` line holding both readings.
3. **Given** weekly start 40 and now 45, or now 85, **When** the guard runs, **Then** it is refused
   (`lane_switch.weekly_limit`) and the lane must stop.

---

### User Story 3 - Refuse every unsafe switch (Priority: P2)

The switch must not happen when the protocol hash was not logged before the refusal (not "in advance"), when the refusal
was not on the lane's last key, when it was a 429 rate limit, when the refused cell already ran on the CLI (no back and
forth inside a cell), when the lane already switched, or when the attempt-1 log is missing.

**Independent Test**: one planted case per condition, each refused with its own code and no file written.

**Acceptance Scenarios**:

1. **Given** each unsafe case, **When** the switch runs, **Then** it is refused with `lane_switch.not_in_advance`,
   `lane_switch.no_last_key_refusal`, `lane_switch.rate_limit`, `lane_switch.already_cli`, `lane_switch.already_switched`
   or `lane_switch.attempt1_log_missing`, and the lane log, marker and run folder are unchanged.

### Edge Cases

- The lane log holds several refusals: the switch uses the refusal line of the named cell; a refusal of another cell
  does not count.
- The protocol names the switch for another lane (`backend_switch: cli lanes=P1`): the lane must be listed, or the
  protocol must name the switch for all lanes (`backend_switch: cli`).
- A cell id holding characters not allowed in a folder name: the rerun specification's folder uses a safe form
  (characters other than letters, digits, `-`, `_` and `.` become `_`); the record keeps the exact id.
- Secret-like option values are refused by the evidence tool before anything runs (existing rule).

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: `mg_evidence lane-switch announce --lane L --protocol FILE --lane-log FILE --cell FILE --attempt1-log FILE
  --run-dir DIR [--now UTC]` MUST perform the announced switch of User Story 1.
- **FR-002**: The protocol MUST hold a line `backend_switch: cli` (all lanes) or `backend_switch: cli lanes=<L1,L2,...>`
  naming the lane; otherwise `lane_switch.not_named` (Q4 "names it in advance").
- **FR-003**: The lane log MUST hold a line `protocol_sha256 <hex>` equal to the protocol file's sha256 before the
  refusal line of the cell; otherwise `lane_switch.not_in_advance`.
- **FR-004**: The cell's last stop line in the lane log MUST be `spend_refusal cell=<id> attempt=1 key_label=<k>
  last_key=yes`; `last_key=no` or no stop line gives `lane_switch.no_last_key_refusal`; a `rate_limit cell=<id>` line as
  the cell's last stop gives `lane_switch.rate_limit` (a 429 never switches).
- **FR-005**: The cell specification (`mg.evidence.lane_cell/1`: `cell_id`, `row`, `brief_id`, `seed`, `settings`,
  `order`, `attempt` 1, `backend` `api`, `mock`) MUST be for attempt 1 on the API; a CLI cell or an attempt other than 1
  gives `lane_switch.already_cli`; a file that is not this schema or lacks a field gives `lane_switch.cell`.
- **FR-006**: An existing marker in the run folder gives `lane_switch.already_switched`; a missing attempt-1 log gives
  `lane_switch.attempt1_log_missing`.
- **FR-007**: On success the step MUST, in this order: write `<run-dir>/cells/<safe id>/attempt-2.json` (the same cell
  fields with `attempt: 2`, `backend: cli`, `rerun_of_attempt: 1`, `attempt1_log` path and sha256, and `rerun_args`
  `["--backend", "cli", "--attempt", "2"]` for the MG-1215 seam), write the marker `<run-dir>/backend-switched.txt`
  naming lane, UTC time, cell and reason, and append the `backend_switch` line to the lane log. The attempt-1 log is never
  written.
- **FR-008**: `mg_evidence lane-switch guard --lane L --run-dir DIR --lane-log FILE --weekly-start P --weekly-now P
  [--started-backend cli]` MUST pass only when the lane was started with `--started-backend cli` or the marker names the
  lane, and `weekly-now - weekly-start < 5` and `weekly-now < 85` (Q3; 5 points or more, or 85 or more, stops); on pass it appends `cli_cell_guard lane=L
  weekly_start=P weekly_now=P` to the lane log; otherwise `lane_switch.no_marker` or `lane_switch.weekly_limit`;
  readings that are not numbers from 0 to 100 give `lane_switch.usage`.
- **FR-009**: The checks run in the order of contracts/lane-switch.md and the first failure is reported. Every refusal MUST exit 7 with its code and write nothing; usage errors exit 2, unreadable inputs exit 3.
- **FR-010**: The steps MUST NOT start a program, contact a network, read environment variables or read any credential
  file (Q6); they read only the files named on the command line.
- **FR-011**: Every test fixture MUST be synthetic and `mock: true`.

### Key Entities

- **Lane protocol**: text file; holds the `backend_switch` line.
- **Lane log**: append-only text; holds `protocol_sha256`, `spend_refusal`, `rate_limit`, `backend_switch` and
  `cli_cell_guard` lines.
- **Lane cell specification**: the cell identity and settings of one attempt.
- **Switch marker**: `backend-switched.txt` in the lane's run folder.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: On the planted refusal, the switch writes exactly 1 lane log line, 1 marker and 1 attempt-2 specification
  whose 5 identity fields equal attempt 1's, and the attempt-1 log hash is unchanged.
- **SC-002**: Each of the 8 unsafe cases (not named, not in advance, no last-key refusal, rate limit, already CLI, already
  switched, attempt-1 log missing, another lane's switch) is refused with its code and changes no file.
- **SC-003**: The guard refuses without the marker and at both weekly limits, and passes with the marker or an explicit
  start, logging both readings (5 of 5 cases).

## Assumptions

- Lane drivers (shell scripts such as `docs/lab/engineering/runs/o-run.sh`) log `protocol_sha256`, `spend_refusal` and
  `rate_limit` lines in the forms above; adopting them is per-lane driver work under its protocol, not this feature.
- Weekly usage readings come from the session usage tool, read by the operator or driver; this step only compares them.
- The per-cell turn and time caps (Q3) are enforced inside `mg_real_run` by MG-1217.
