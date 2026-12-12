# Feature Specification: Evidence backend check (MG-1222)

**Feature Branch**: `feat/mg-1220-1224-cli-lanes` (group D of the Claude Code CLI experiment backend)

**Created**: 2026-12-11

**Status**: Draft

**Input**: Ledger MG-1222 (evidence-backend-check, depends on MG-1221): "An evidence check that refuses pooling API and
CLI cells unless the analysis names the split. Acceptance: Pooled planted sets fail; split sets pass." Source:
`docs/lab/engineering/claude-api-parity/cli-backend-gap-analysis.md` feature D3; research amendment v2
(`docs/lab/claude-code-arm/cli-backend-amendment-v2.md`, f663de224) §4 analysis rules.

Owner ruling cited: **Q5 strict** (PM relay 17:40 EST 2026-12-11, "yea approved as recommended"; CLAUDE.md
offline-default bullet, amendment 2026-12-11): "CLI cells are a separate arm, never pooled with API cells, with the CLI
version and flags recorded per cell." This is stricter than research v2 §4, which allowed pooling after a parity check
and written approval: under Q5 no analysis unit may pool the two backends, and "naming the split" means every analysis
unit declares one backend and the CLI cells form their own arm.

## Clarifications

### Session 2026-12-11

Autonomous run (CLAUDE.md overnight standing authorization): recommended defaults, recorded as reversible lead decisions.

- Q: Can a plan opt in to pooling after a parity check, as research v2 §4 allowed? → A: No. Owner Q5 is strict; the
  plan has no pooling switch. A later owner ruling would need a new feature.
- Q: How is a cell referenced when one cell id has two attempts (a switched cell)? → A: `<cell_id>#<attempt>`; each
  attempt is a separate record and is placed once (unit or excluded).
- Q: Does a mock cell count as evidence in the counts? → A: Counts include every cell as given; the report also states
  how many are `mock: true` (`mock_cells`), so a write-up can never mistake a mock count for evidence.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Refuse an analysis that pools API and CLI cells (Priority: P1)

A research operator prepares an analysis plan: a list of analysis units, each with a name, an arm, a declared backend
and the cells it uses. Before any statistic is computed, the operator runs the backend check over the plan and the cell
records. A plan that puts API and CLI cells in one unit fails, naming the unit.

**Why this priority**: this is the ledger acceptance and the owner's strict ruling (Q5).

**Independent Test**: planted pooled plan fails; the same cells split into an API unit and a CLI unit with distinct arms
pass.

**Acceptance Scenarios**:

1. **Given** a unit holding one API cell and one CLI cell, **When** the check runs, **Then** it fails (exit 5) with
   `backend_check.pooled` naming the unit, and the report lists the defect.
2. **Given** the same cells in two units, `api` with arm `A` and `cli` with arm `A-cli`, **When** the check runs,
   **Then** it passes (exit 0).

---

### User Story 2 - Refuse hidden pooling (Priority: P2)

Pooling can hide in other ways: a unit that declares `api` but holds CLI cells, an API unit and a CLI unit that share an
arm name (so a later step would merge them by arm), a cell used by two units, or a cell left out of every unit without a
stated reason.

**Why this priority**: each is a way around User Story 1.

**Independent Test**: one planted plan per case; each fails with its own code.

**Acceptance Scenarios**:

1. **Given** a unit declaring `api` holding only CLI cells, **When** the check runs, **Then** it fails with
   `backend_check.declared_mismatch`.
2. **Given** an API unit and a CLI unit with the same arm, **When** the check runs, **Then** it fails with
   `backend_check.arm_shared`.
3. **Given** a cell listed in two units, **When** the check runs, **Then** it fails with `backend_check.cell_twice`.
4. **Given** a cell record in no unit and not in the excluded list, **When** the check runs, **Then** it fails with
   `backend_check.cell_unassigned`.
5. **Given** a unit naming a cell that has no record, **When** the check runs, **Then** it fails with
   `backend_check.unknown_cell`.

---

### User Story 3 - Side-by-side counts, including a switched line (Priority: P3)

When the check passes, the report shows per arm and per backend how many cells it holds, and how many cells were rerun
on the other backend after a switch (a cell id with an attempt on each backend), so the write-up can report the switch
point and both counts (research v2 §4).

**Why this priority**: needed for honest reporting, but the pass or fail is the acceptance.

**Independent Test**: a plan with a switched cell (attempt 1 API excluded as `spend_refusal`, attempt 2 CLI in the CLI
unit) passes and reports `switched_cells: 1`.

**Acceptance Scenarios**:

1. **Given** the switched-line fixture, **When** the check runs with an output path, **Then** it passes and the report
   holds per-backend counts, `mock_cells` and `switched_cells: 1`; a second run gives the same bytes.

### Edge Cases

- Any cell record failing MG-1221's contract refuses the run (exit 7, the `backend_fields.*` code) before any pooling
  rule is applied.
- A malformed plan (not an object, wrong schema id, a unit without name, arm, backend or cells, duplicate unit names, a
  backend other than `api` or `cli`, an empty unit) is refused with exit 7 and `backend_check.plan`.
- An excluded entry must give a non-empty reason; an excluded cell listed in a unit too is `backend_check.cell_twice`.
- A plan with no unit at all is refused (`backend_check.plan`): an analysis over nothing proves nothing.
- All defects of a valid plan are listed in the report (not only the first), in plan order, so one run shows every fix
  needed.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The evidence tool MUST offer `mg_evidence backend-check --cells CELLS.jsonl --analysis PLAN.json
  [--out REPORT.json]`, read-only apart from the report.
- **FR-002**: The cell file MUST pass the MG-1221 contract (`mg.evidence.cell_backend/1`); otherwise the run is refused
  with that contract's code and no report.
- **FR-003**: The plan MUST follow `mg.evidence.analysis_units/1`: `units` (non-empty list of objects with unique `name`,
  `arm`, `backend` in `api`/`cli`, and a non-empty `cells` list of cell references `<cell_id>#<attempt>`) and an
  optional `excluded` list of `{cell, reason}`; otherwise exit 7 `backend_check.plan`.
- **FR-004**: The check MUST fail with `backend_check.pooled` for a unit whose cells hold both backends (owner Q5).
- **FR-005**: The check MUST fail with `backend_check.declared_mismatch` for a unit whose declared backend differs from
  the backend of any of its cells.
- **FR-006**: The check MUST fail with `backend_check.arm_shared` when one arm name is used by an API unit and a CLI unit.
- **FR-007**: Every cell record MUST appear exactly once across units and the excluded list (`cell_twice`,
  `cell_unassigned`); every reference MUST name an existing record (`unknown_cell`).
- **FR-008**: On fail the check MUST exit 5 and still write the report (with `--out`) listing every defect in plan order;
  on pass it MUST exit 0.
- **FR-009**: The report (`mg.evidence.backend_check_report/1`) MUST hold the result, the defects, per-arm per-backend
  cell counts, the excluded count, `mock_cells` and `switched_cells` (cell ids with an attempt on each backend); same input, same
  bytes.
- **FR-010**: The check MUST NOT read any other file, any environment variable or credential file, start a program or
  use a network (Q6, offline default).
- **FR-011**: Every test fixture MUST be synthetic with every cell `mock: true`.

### Key Entities

- **Analysis plan**: units (name, arm, backend, cell references) and excluded cells with reasons.
- **Cell reference**: `<cell_id>#<attempt>`, naming one MG-1221 cell record.
- **Backend check report**: result, defects, counts, switched cells.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: The planted pooled plan fails and the split plan of the same cells passes (2 of 2 outcomes right).
- **SC-002**: Each of the 5 hidden-pooling plans of User Story 2 fails with its own code (5 of 5).
- **SC-003**: The switched-line plan passes with `switched_cells` 1 and byte-identical reports on two runs.
- **SC-004**: An invalid cell record or a malformed plan is refused with no report in 100% of the planted cases.

## Assumptions

- Analysis plans are written by research or by the experiment scripts before statistics run; this check is the gate
  they call. Producing plans is out of scope.
- Arm names are free text; "same arm" means byte-equal names.
- The exit table is mg_evidence's (0 pass, 5 fail with report, 7 input refused, 2 usage, 3 io), as token-bound uses.
