# Feature Specification: Run record keeps every turn's diagnostics

**Feature Branch**: `feat/mg-1258-1280-plan`

**Created**: 2026-12-12

**Status**: Draft

**Input**: User description: "MG-1255. The redacted run/cell record keeps the full diagnostic list of every turn (first and each repair). Nearest MG-739 (pass). AC-1: An X8-style cell that needed one repair turn records diagnostics for turn 1 and turn 2 [pass: mock provider: invalid then valid plan / fail: final-turn errors only]. Offline, scripted mock provider only."

**Background**: The model arms of the comparative benchmark (the X8 cells: a model writes an MGL plan for a prompt; a
plan the compiler refuses gets one or more repair turns that send the diagnostics back) write one record per cell. That
record keeps only the first error of the last failed turn (`error`) and the number of repairs. The diagnostics of a
first turn that a repair fixed are lost, so the diagnostic miner of MG-739 and the paper's per-turn tables cannot count
what models actually got wrong before repairing it. This feature keeps every turn's diagnostics in the cell record.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A repaired cell keeps the diagnostics of both turns (Priority: P1)

An experiment runner runs a model arm whose first plan is refused and whose repaired plan is accepted. The cell record
lists turn 1 with its error diagnostics and "not accepted", and turn 2 with no diagnostics and "accepted".

**Why this priority**: AC-1; final-turn-only records hide the repaired errors.

**Independent Test**: `core.bench_cell_turn_diagnostics` runs one cell of the direct-plan arm with a scripted mock
provider that answers an invalid plan, then a valid plan.

**Acceptance Scenarios**:

1. **Given** a scripted mock whose first answer is a plan with an unknown engine and whose second answer is a valid
   plan, **When** the cell runs with one repair allowed, **Then** the cell record has two turns: turn 1 (first, not
   accepted) with the error diagnostic of the unknown engine, and turn 2 (repair, accepted) with no diagnostics.
2. **Given** a scripted mock whose two answers are both invalid with different errors, **When** the cell runs with one
   repair, **Then** both turns are recorded, each with its own diagnostics, and the cell fails as today.
3. **Given** a first answer that is valid, **When** the cell runs, **Then** one turn is recorded, accepted, with no
   diagnostics.

---

### User Story 2 - The turn list survives a write and a read (Priority: P1)

The cell records are written to the run report (and to the line-per-cell run file) and read back by the analysis tools.
The per-turn list is read back unchanged.

**Why this priority**: a record that is lost on reading is not kept.

**Independent Test**: the same test writes the report JSON, reads it back and compares the turn lists.

**Acceptance Scenarios**:

1. **Given** the report of US1 scenario 1, **When** it is written and read back, **Then** both turns are present with the
   same diagnostics and flags.
2. **Given** a report written before this feature (no turn list), **When** it is read, **Then** it reads as before with
   an empty turn list (no error).

### Edge Cases

- Offline arms (no model): no turn list is written, so their records stay byte-identical.
- A turn whose answer held no plan text: its diagnostic is the existing "no MGL document found" line.
- A provider failure mid-cell: the turns completed before it are kept; the failed request is not a turn.
- Many diagnostics: each turn keeps at most 100 error diagnostics (the MGL diagnostic bound) and its total count; the
  repair message sent to the model is unchanged.
- Tool-loop arms: one turn per plan answer checked (the tool calls inside a turn are not turns).
- Redaction: a turn holds the diagnostic lines only (code, location, message), never the prompt, the plan text or the
  model answer.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Each model-arm cell record MUST hold `turns`: one entry per checked plan answer, in order, with the turn
  number (1-based), kind (`first` or `repair`), whether the plan was accepted, the error diagnostics (formatted lines,
  at most 100) and their total count.
- **FR-002**: The turn list MUST be written in the run report and in each line of the per-cell run file, and read back
  by the report reader.
- **FR-003**: Records of offline arms and reports without turns MUST read and write as before.
- **FR-004**: The repair message sent to the model, the `error` field and the `repairs` count MUST stay as they are.
- **FR-005**: Offline only in tests: scripted mock provider; 0 USD.

### Key Entities

- **Plan turn**: turn number, kind, accepted, diagnostics, diagnostic count.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: A cell with one repair records 2 turns, the first with at least 1 diagnostic.
- **SC-002**: A written and re-read report has the same turns (100% equal).
- **SC-003**: Offline-arm cell records are unchanged (byte-identical JSON).

## Assumptions

- "Run/cell record" is the comparative benchmark cell record (the X8 cells); the studio song flow's plan attempts already
  store each turn's reasons in the song.
- The record keeps formatted diagnostic lines as the existing `error` field does (no plan text).
