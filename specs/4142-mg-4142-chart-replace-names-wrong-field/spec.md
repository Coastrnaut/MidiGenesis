# Feature Specification: chart-replace names the wrong field of an entry (MG-4142)

**Feature Branch**: `fix/cli-chart-faults`
**Created**: 2026-12-22
**Status**: Draft
**Input**: Fault from the re-check of passed features (rows 79-85, 2026-12-22), predecessor MG-3751. A missing or extra
field of a `lanes` or `scopes` entry of a `chart-replace` request is reported as an unknown lane with exit 2
(src/mgl/chart_writer.cpp:1463-1464 and 1507-1508). Ledger acceptance: AC-1 a missing section, a section in lanes, a
stray field, missing notes and a non-object entry each name the field, the entry and the line, exit 5 [planted: today's
message]; AC-2 lane NOPE still exits 2; AC-3 the note-shape, range and scopes refusals are tested.

## Fault confirmed

On fb5dd0b012 one condition covers three different mistakes: `!entry.isObject() || entry.size() != N || li < 0` gives
`chart.replace.lane` "Unknown lane: <code>" (exit 2 through `chartRefusalCode`, src/cli/main.cpp:200-205). A request
whose entry `{"lane":"BASS","section":3,"notes":[...]}` sits in `lanes` is told that BASS is an unknown lane.

## Clarifications

### Session 2026-12-22

- Q: Which request line is named for a missing field, which has no line of its own? → A: The line where the entry
  starts (`lanes[I]` / `scopes[I]`); a stray field names its own line.
- Q: Is an entry without `lane` a field mistake or an unknown lane? → A: A field mistake (exit 5, `chart.replace.field`,
  field `lane` missing); only a present string lane code that the dialect does not know is an unknown lane (exit 2).
- Q: Does an empty `notes` list or a malformed `generated` block change? → A: No; they keep `chart.replace.note` "supply
  one or more notes" and the generator refusal (exit 5), and are outside this fix.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A malformed entry names its field (Priority: P1)

A person or an agent writing a replace request by hand gets told which field of which entry is wrong, on which line of
the request file, so they can fix it at once.

**Why this priority**: today's message points at the lane code, which is right, so the person looks in the wrong place.

**Independent Test**: five planted request files on the planted funk chart, one per mistake, each run through
`midigenesis chart-replace`.

**Acceptance Scenarios**:

1. **Given** a `scopes` entry without `section`, **When** chart-replace runs, **Then** it exits 5 and the message names
   `scopes[0]`, the field `section` as missing, and the request line of that entry.
2. **Given** a `lanes` entry with a `section` field, **When** it runs, **Then** exit 5 naming `lanes[0].section`, its line,
   and that a whole-lane entry has no section (a section entry belongs in `scopes`).
3. **Given** an entry with a stray field (for example `velocity`), **When** it runs, **Then** exit 5 naming the field, the
   entry, its line and the allowed fields.
4. **Given** an entry without `notes`, **When** it runs, **Then** exit 5 naming the entry and the missing field `notes`.
5. **Given** an entry that is not an object (a number or a string), **When** it runs, **Then** exit 5 naming the entry,
   its line and that each entry is an object.
6. **Given** today's message (planted: the old check), **When** the test compares, **Then** each of the five cases fails.

---

### User Story 2 - An unknown lane is still a bad argument (Priority: P1)

**Independent Test**: a well-formed entry with lane `NOPE`.

**Acceptance Scenarios**:

1. **Given** `{"lane":"NOPE","notes":[...]}` in `lanes` or in `scopes`, **When** it runs, **Then** it exits 2 with
   `chart.replace.lane` and names `NOPE`, as today.

---

### User Story 3 - The other entry refusals are covered (Priority: P2)

**Independent Test**: planted requests for each existing refusal of an entry.

**Acceptance Scenarios**:

1. **Given** a note that is not `{start, duration, pitch, velocity}` with integer fields, **Then** exit 5,
   `chart.replace.note`, naming `lanes[0].notes[J]`.
2. **Given** a note outside its range (a scope note before its section or past the song end), **Then** exit 5,
   `chart.replace.note`, "lies outside its range".
3. **Given** a scope section 0 or past the last section, a section listed twice, or a lane in both lanes and scopes,
   **Then** exit 5 with `chart.replace.request` and the matching message.

### Edge Cases

- An entry with several mistakes: the first in a fixed order is named (not an object, then a stray field, then a missing
  field, then a lane that is not a string, then an unknown lane code, then the notes).
- `lane` missing, or present but not a string: named as a field mistake of `lane` (exit 5), not an unknown lane.
- `generated` stays an allowed optional field in both kinds of entry.
- Top-level field refusals (MG-3751) are unchanged.
- A refused request never writes `--out` (as today).

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: A `lanes` entry MUST be an object with exactly `lane` and `notes`, optionally `generated`; a `scopes` entry
  MUST be an object with exactly `lane`, `section` and `notes`, optionally `generated`.
- **FR-002**: A violation of FR-001 MUST be refused with a new code `chart.replace.field` (exit 5), whose message starts
  with the entry position (`lanes[I]` or `scopes[I]`, plus `.field` for a stray field) so the CLI adds the request line,
  names the field and says what the entry may hold.
- **FR-003**: Checks MUST run in the order of the Edge Cases, so exactly one refusal is given per request.
- **FR-004**: A well-formed entry with an unknown lane code MUST keep `chart.replace.lane` and exit 2, naming the code, as today.
- **FR-005**: The other refusals of an entry (note shape, note range, section range, section twice, lane twice, lane in
  both lists) MUST keep their codes, exits and messages.
- **FR-006**: Accepted requests MUST give the same output and the same written bytes as before; no chart export changes.

### Key Entities

- **Entry refusal**: code, entry position, field, request line, exit status.

## Success Criteria *(mandatory)*

- **SC-001**: The five malformed entries each exit 5 and name entry, field and line (5 of 5); each fails against the old
  check (planted).
- **SC-002**: Lane NOPE exits 2 in both lists.
- **SC-003**: The six existing entry refusals of FR-005 each have a test with their code and exit.
- **SC-004**: Every existing chart-replace test passes unchanged, and every file of the branch byte corpus (plan, Byte
  rule) has the same SHA-256 as written by the fb5dd0b012 binary.

## Traceability

AC-1 → US1, FR-001..FR-003, SC-001. AC-2 → US2, FR-004, SC-002. AC-3 → US3, FR-005, SC-003. Byte rule → FR-006, SC-004.

## Assumptions

- "Exit 5" for field mistakes follows the ledger AC; the request is well-formed JSON but breaks a rule of the format.
- "The line" is the request line where the entry starts, or the stray field's own line (Clarifications).
- The MCP has no chart-replace tool (src/mcp/cli_parity.cpp:25 lists it cli-only), so only the CLI changes.
- Agent tests use the planted funk chart and planted requests only; nothing here is operator-run.
