# Feature Specification: Result cells store the billed charge and the settings

**Feature Branch**: `feat/mg-3526-3528`

**Created**: 2026-12-18

**Status**: Draft

**Input**: User description: "MG-3526. Result cells store the billed charge and the settings (source RP-716). AC-1: Each bench
cell holds the billed charge, the estimate, the settings and its state (done, stopped, refused, not run). AC-2: The reader
refuses a cell without one of the fields and a cut last line; old files are read and marked old."

## Clarifications

### Session 2026-12-18

- Q: Should the attempt record's schema name change to a new version (mg.factory.attempt/2) when the bench part is added? → A: No; the bench part carries its own schema `mg.bench_cell/1` and is an added field only, so existing readers of mg.factory.attempt/1 keep working and the old-form test is "no bench part". Reversible lead decision (autonomous run).
- Q: Does `factory status` (and the watch) change its output? → A: No; the cells view is a separate verb, `factory cells`, so status and watch output stay byte-identical. Reversible lead decision (autonomous run).
- Q: What is a "cut last line" in a run folder, which has one JSON file per attempt rather than a lines file? → A: The line rule applies to the JSONL export read by `factory cells --check`; in a run folder an attempt record that does not parse is refused (factory.cell_unreadable, naming the cell). Reversible lead decision (autonomous run).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Each cell carries its own charge, estimate, settings and state (Priority: P1)

A researcher closing out a factory batch reads each cell's record and sees, without rebuilding anything from logs: what
that cell was billed (or that the route does not bill per call), the cost estimate the route gave, the settings the cell
ran with (route, model, effort, token limit, wall limit, CLI version, sheet, binary) and whether it is done, stopped,
refused or not run.

**Why this priority**: RP-716: closeouts rebuild settings and costs from logs; per-cell figures were cumulative estimates.

**Independent Test**: Run a mock factory batch of three cells (one ok, one failed, one refused); every attempt record has
a bench part with all fields and the expected state.

**Acceptance Scenarios**:

1. **Given** a mock batch, **When** a cell gets an ok reply, **Then** its attempt record's bench part has state done,
   charge {billed 0, source "mock: no charge"}, the estimate (null when the route gives none), the arm's settings and
   reached_model true.
2. **Given** a CLI-route cell, **When** it ends, **Then** the charge is {billed null, source "subscription: not billed per
   call"} and the estimate is the route's cost estimate for that one call (never a running total).
3. **Given** a cell whose send failed or whose runner died during the send, **When** the record is read, **Then** the
   state is stopped; a provider or policy refusal is refused.

---

### User Story 2 - The reader refuses incomplete cells and cut files, and marks old ones (Priority: P1)

The person checks a run folder or an exported cells file. Cells in the new form missing any field are refused, naming the
field; an export whose last line was cut is refused; records written before this feature are read and marked old rather
than refused or silently filled.

**Why this priority**: AC-2; a cell that may silently lack its cost or settings defeats the record.

**Independent Test**: `factory cells --check` on planted files: a complete file passes; one with a field removed fails
naming it; one with its last line cut fails; an old-form line is counted as old.

**Acceptance Scenarios**:

1. **Given** a run folder, **When** `factory cells --run DIR` runs, **Then** one line per planned cell is printed, in cell
   order; a cell with no attempt is not_run; a record without a bench part is printed with old true.
2. **Given** an exported file whose bench line lacks `estimate_usd`, **When** `factory cells --check FILE` runs, **Then**
   it is refused with factory.cell_incomplete naming line and field.
3. **Given** an exported file whose last line has no final newline or does not parse, **When** checked, **Then** it is
   refused with factory.cell_cut_line naming the line.
4. **Given** a complete file, **When** checked, **Then** it reports the counts per state and the number of old lines.

### Edge Cases

- A record in the sending state (runner still running or dead) already has its bench part with state stopped, so a
  dead runner never leaves a cell without one; its recovery state uncertain reads as stopped.
- A planned cell with several attempts: the reader uses the last attempt (the one the status already reports).
- An empty export file is refused as cut (no complete line).
- Lines are read as JSON only; no field is guessed or filled for an old line beyond `state` mapped from the record state.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Every factory attempt record gains one added object `bench` with schema `mg.bench_cell/1` and fields:
  `state` (done | stopped | refused | not_run), `charge` {`billed_usd` number or null, `source` text}, `estimate_usd`
  (number or null), `settings` {`route`, `model`, `effort`, `max_tokens`, `wall_limit_s`, `cli_version`, `sheet`,
  `sheet_sha256`, `binary_sha256`}, `reached_model` (true or false). Every field is always present (null where unknown).
- **FR-002**: The bench part is written with the record before the send (state stopped) and rewritten with the final
  record. No existing field of the attempt record, no cap, consent, plan, order or send behaviour changes.
- **FR-003**: State mapping: replied and delivered -> done; held -> refused when the model refused (class
  refused_by_model), else done (a held seam has a reply); refused -> refused; failed, sending and uncertain -> stopped; a
  planned cell with no attempt -> not_run.
- **FR-004**: Charge: route mock -> billed 0, source "mock: no charge"; route cli -> billed null, source "subscription:
  not billed per call"; route api -> billed null, source "not reported by the route". The estimate is the one call's
  cost estimate the route reported, else null.
- **FR-005**: `factory cells --run DIR` prints one JSON line per planned cell in cell order: {cell, title, attempt, old,
  bench}; a record without a bench part gives old true and bench {state} only.
- **FR-006**: `factory cells --check FILE` reads such an export: a line with schema `mg.bench_cell/1` (in `bench`) missing
  any FR-001 field or with a wrong type is refused (factory.cell_incomplete, line and field); a last line without its
  final newline or that does not parse is refused (factory.cell_cut_line, line); old lines are counted, not refused. On
  success it prints {lines, old, states}.
- **FR-007**: The reader and the export never print request, reply or system text.
- **FR-008**: In a run folder, an attempt record that does not parse is refused (factory.cell_unreadable, naming the cell).
  `factory status` and `factory watch` output is unchanged.

### Key Entities

- **Bench cell**: one planned cell of a factory run with its last attempt's bench part (state, charge, estimate,
  settings, reached_model) or its old mark.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: In a mock batch, 100% of attempt records carry a complete bench part, and the states match FR-003.
- **SC-002**: 100% of planted incomplete lines and cut last lines are refused, naming the line (and the field).
- **SC-003**: Old-form records and lines are read and marked old in 100% of planted cases, never refused.
- **SC-004**: The pin, plan sha256 and every pre-existing attempt-record field are unchanged for the same inputs.

## Assumptions

- "Bench cell" is the factory batch cell (MG-3656), the live bench; older experiment benches are frozen history and are
  not rewritten.
- The CLI route on the subscription has no per-call bill; its `total_cost_usd` is an estimate only (owner Q3), so the
  billed charge is null with a stated source.
- The X1-X4 and industrial option A plans are pinned on P18; this feature changes no pin or plan hash.
