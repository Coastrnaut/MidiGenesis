# Feature Specification: Every turn of a model-arm cell keeps its full diagnostic list (MG-3103)

**Feature Branch**: `feat/g-prompt-checks`

**Created**: 2026-12-21

**Status**: Draft

**Input**: User description: "MG-3103, rule-8 addition to the passed MG-1255 (full review pending_amend CX015-0462). The
comparative benchmark's model-arm cell record keeps per turn at most 100 error diagnostics plus their count (MG-1255).
Acceptance: the first and each repair turn keep the full diagnostic list; oracle: pass when that holds; a planted run
record where it does not must be rejected."

**Background**: MG-1255 made every model-arm cell record list its turns (the first plan answer and each repair answer)
with each turn's error diagnostics and their count, but it cut each list at 100 lines. A turn with more errors keeps a
count larger than its list, so the record no longer says what the model got wrong in full, and nothing notices when a
record's list is shorter than its count. This feature removes the cut and makes reading a record refuse a turn list
that is not full.

## Clarifications

### Session 2026-12-21

Resolved by the agent under the autonomous-run rule (documented reversible defaults; no question was asked).

- Q: Is any new upper bound put on a turn's list? → A: No; the list is bounded only by what the MGL reader reports (it
  stops after its own bound and adds one "too many diagnostics" error), so the record holds exactly what was found.
- Q: Which reader refuses an incomplete record? → A: The benchmark's report reader, the one reader of the report and
  its cells (FR-002); a record that is refused is reported, never repaired.
- Q: Are warnings now kept too? → A: No; errors only, as MG-1255 and the repair message use (FR-001).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A turn with many errors keeps all of them (Priority: P1)

An experiment runner runs a model arm whose first plan answer has more than 100 errors and whose repair answer is
accepted. The cell record's first turn lists every error, and its count equals the length of its list; the repair
turn lists none.

**Why this priority**: it is the acceptance itself; the diagnostic miner and the per-turn tables need the whole list.

**Independent Test**: `core.bench_turns_full_diagnostics` runs one cell with a scripted mock provider (an answer with
more than 100 errors, then a valid answer).

**Acceptance Scenarios**:

1. **Given** a scripted first answer with more than 100 error diagnostics and a valid repair answer, **When** the cell
   runs with one repair allowed, **Then** turn 1 lists more than 100 diagnostics, its list length equals its count, and
   turn 2 is accepted with none.
2. **Given** two invalid answers, **When** the cell runs with one repair, **Then** each turn's list length equals its
   count.
3. **Given** the same cells, **When** the repair message sent to the model is read, **Then** it still lists only the
   first 20 errors, as before.

### User Story 2 - A record that does not keep the full lists is refused (Priority: P1)

An analysis tool reads a run report. A report whose cell has a turn list shorter than its count, a missing repair turn
or turns out of order is refused with a named error that says which cell and turn is wrong.

**Why this priority**: the acceptance's oracle; without it a cut list passes silently.

**Independent Test**: the same test plants each fault into a written report and reads it back.

**Acceptance Scenarios**:

1. **Given** a written report, **When** the first turn's list is cut to fewer lines than its count, **Then** reading
   it fails with `bench.turns_incomplete` naming the cell and turn 1.
2. **Given** a written report, **When** a repair turn's list is cut, **Then** reading fails naming that turn.
3. **Given** a written report, **When** a turn is removed from the middle or the turns are renumbered out of order,
   **Then** reading fails with `bench.turns_incomplete`.
4. **Given** an unchanged written report, or a report written before turns existed, **When** it is read, **Then** it
   reads as before.

### Edge Cases

- Offline arms have no turns; their records are unchanged and always read.
- A turn whose answer held no plan text keeps its one "no MGL document found" diagnostic; list and count agree.
- The MGL reader stops after its own bound and adds one "too many diagnostics" error; that line is kept and counted
  like any other.
- A provider failure mid-cell keeps the turns before it; there is no turn for the failed request, so the turns are still
  consecutive.
- An accepted turn has no error diagnostics; a turn that is not accepted has at least one.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Each turn of a model-arm cell record MUST list every error diagnostic of its plan answer; the list length
  MUST equal the turn's diagnostic count (no cut at 100).
- **FR-002**: Reading a run report MUST refuse, with the error code `bench.turns_incomplete` and a message naming the
  arm, prompt, seed and turn, any cell whose turns break one of these rules: list length equals count; turns are
  numbered 1, 2, ... without gaps; turn 1 is "first" and later turns are "repair"; only the last turn may be accepted;
  a turn that is not accepted has at least one diagnostic and an accepted turn has none.
- **FR-003**: Reports without turns and offline cells MUST read and write exactly as before.
- **FR-004**: The repair message sent to the model, the cell's `error` field and its `repairs` count MUST stay as they
  are.
- **FR-005**: Tests MUST run offline with the scripted mock provider only; no provider is contacted, 0 USD.
- **FR-006**: The test `core.bench_turns_full_diagnostics` MUST cover User Stories 1 and 2 and MUST fail on the planted
  record (a cut list) if reading accepts it.

### Key Entities

- **Turn record** (from MG-1255): turn number, first or repair, accepted, error diagnostics, their count. After this
  feature the list is always full.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: A turn with more than 100 errors records all of them (list length equals count, both above 100).
- **SC-002**: Each of the planted faults (cut first-turn list, cut repair-turn list, missing turn, out-of-order turns,
  wrong kind) is refused: 5 of 5.
- **SC-003**: Unchanged reports and reports without turns read back equal: 100%; offline-cell JSON is byte-identical.
- **SC-004**: The MG-1255 test `core.bench_cell_turn_diagnostics` still passes unchanged.

## Assumptions

- "Run record" is the comparative benchmark's model-arm cell record that MG-1255 extended (report `cells` and the
  per-cell run-file lines); both are read by the same report reader.
- MG-1255's gated spec folder is not edited; this feature is the rule-8 change that lifts its 100-line cut.
- Existing committed reports have no turn with more than 100 errors (none is committed under tests/), so the stricter
  reader refuses no committed record.
