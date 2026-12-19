# Feature Specification: chart-replace errors name the cause; working request example (MG-3751)

**Feature Branch**: `feat/mg-3748-3752-cli-chart-ux`

**Created**: 2026-12-19

**Status**: Draft

**Input**: User description: "chart-replace errors name the actual cause (which field, which line) and --help shows a working request example." Source: Music suggestion MS-21b, CLI test-drive FINDINGS F#8. AC-1: each planted bad request from F#8 gives an error naming the field and line. AC-2: the --help example runs successfully on a planted chart.

## Clarifications

### Session 2026-12-19

- Q: What does "line" mean in "which field, which line"? → A: The 1-based line of the request file where the named field or note starts (the request is the file the writer edits).
- Q: When several notes in a request are wrong, how many does a refusal name? → A: One per refusal, the earliest in time, as today; one fix at a time.
- Q: For a crossing note, are start and duration given in absolute ticks or the entry's units? → A: In the entry's units: absolute for `lanes`, section-relative for `scopes`, so the writer can copy them back.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - The error says what to fix (Priority: P1)

A writer builds a replace request by hand. Today (F#8): (a) a `source` field gives "supply the parent with --base" although `--base` was given; (b) a missing `source_sha256` gives "The parent bytes differ from source_sha256"; (c) a changed crossing note gives a message that does not say the note must be sent unchanged, nor where it is in the request. After this feature each refusal names the request field (for notes: the entry and note position, such as `lanes[0].notes[57]`) and the line of the request file where it is, and says what to do.

**Why this priority**: The writer cannot fix a request from the current messages without trial and error.

**Independent Test**: Run the three F#8 requests on the planted funk chart and read the refusal.

**Acceptance Scenarios**:

1. **Given** a request with `source`, **When** chart-replace runs with `--base`, **Then** it exits 2 and the error names `source`, its line in the request file, and says to remove it because `--base` supplies the parent.
2. **Given** a request without `source_sha256`, **When** chart-replace runs, **Then** it exits 5 and the error names `source_sha256`, says it is missing, and gives the parent's SHA-256 to put there.
3. **Given** a whole-lane request whose copy of a parent crossing note has another velocity, **When** chart-replace runs, **Then** it exits 5 and the error names the note's position (`lanes[I].notes[J]`) and its line in the request file, and says the parent's crossing note must be sent unchanged with its start, duration, pitch and velocity.
4. **Given** a whole-lane request that leaves out a parent crossing note, **When** chart-replace runs, **Then** the error names `lanes[I].notes` and its line, and gives the missing note's start, duration, pitch and velocity.

### User Story 2 - A request example that works (Priority: P2)

`chart-replace --help` shows the request shape and a short example that runs on a chart as shown.

**Independent Test**: Take the example from `--help`, fill its placeholders as the help says, run it on the planted chart (AC-2).

**Acceptance Scenarios**:

1. **Given** `midigenesis chart-replace --help`, **When** read, **Then** it shows the fields (`schema`, `dialect`, `source_sha256`, `lanes` or `scopes`, note fields) and an example request.
2. **Given** the example with the placeholders filled as described, **When** chart-replace runs on the planted chart, **Then** it exits 0.

### Edge Cases

- A refusal about a field the request does not contain (missing `source_sha256`) names the field without a line.
- A stale `source_sha256` (present but different) says the parent differs and names the line of `source_sha256`.
- An unexpected field lists the allowed fields.
- The exit codes stay as MG-3749 sets them (2 for `source` in the request, 5 for rule refusals).

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: A request containing `source` MUST be refused with exit 2 and a message that names `source`, its request line, and says "remove it; --base supplies the parent chart".
- **FR-002**: A missing `source_sha256` MUST be refused (`chart.replace.stale`, exit 5) with "source_sha256 is missing" and the SHA-256 of the given parent; a present but different value MUST say the parent bytes differ and give both values.
- **FR-003**: A crossing-note refusal MUST name the note's request position (`lanes[I].notes[J]` or `scopes[I].notes[J]`), say that a note crossing a section boundary must be one of the parent's crossing notes sent unchanged, and give the parent's crossing notes of that lane that are not yet matched (start, duration, pitch, velocity in the request's units).
- **FR-004**: A missing parent crossing note MUST be named with its start, duration, pitch and velocity and the entry (`lanes[I].notes`).
- **FR-005**: Note-shape and range refusals MUST name the note position (`lanes[I].notes[J]`).
- **FR-006**: The command line MUST prefix every chart-replace refusal that names a request position with `REQUEST line N:`, N being the 1-based line in the request file where that field or note starts.
- **FR-007**: `chart-replace --help` MUST show the request fields and an example request that runs on a chart when its `source_sha256` and `notes` are replaced by `request.source_sha256` and `request.notes` of `chart-extract CHART --dialect D --section N --lane CODE --boundary-policy preserve` for the same lane and section, as the help says.

### Key Entities

- **Request position**: a path in the request (`source`, `source_sha256`, `lanes[I].notes[J]`, with I and J counted from 0 as in the JSON arrays) plus the request-file line where it starts.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 4 of 4 planted F#8 requests give a refusal that names the field or note position; the 3 with a field present also give its line (AC-1).
- **SC-002**: The `--help` example, filled as described, exits 0 on the planted chart (AC-2).

## Assumptions

- MG-3749 sets the exit codes; MG-3750 sets the help layout; this feature adds the example lines to the chart-replace usage.
- chart-replace has no MCP tool (it is CLI-only in the parity table); the positions come from the core, so any later caller gets them, and the line prefix is added by the command line, which has the request file.
- Refusal codes (`chart.replace.stale`, `.crossing`, `.note`, `.request`, `.lane`) are unchanged, so callers that match codes keep working; only the message text after the code changes.
- Planted inputs only: `tests/fixtures/chart/funk-002.mgchart`.
