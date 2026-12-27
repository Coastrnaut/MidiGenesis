# Feature Specification: A fractional value for a whole-number engine parameter is refused on every path (MG-1971)

**Feature Branch**: `feat/spec-ahead-8` (ledger id MG-1971, group R7-G051 MGL)

**Created**: 2026-12-22

**Status**: Draft

**Input**: User description: "MG-1971: integer parameter warning. AC-6: a fractional value for an integer engine
parameter is refused, not silently truncated (test mgl.integer_param_fraction; fail: 2.7 is truncated to 2 without a message)."

## Background

Engine parameters such as a number of steps, voices or repeats only make sense as whole numbers. Since MG-621 the plan
check refuses a fractional value for a parameter the catalogue marks as whole-number (`mgl.sem.param_integer`), and a
parameter that the engine rounds down on purpose gives the warning `mgl.sem.param_truncated` (mismatch item 15). Two gaps
remain: (1) nothing proves that every way a value reaches an engine (a track's PARAM, a section's PARAM, the JSON form of a
plan, the CLI `generate --param` and the MCP generator tools) refuses or announces it the same way, and (2) nothing proves
that the catalogue's whole-number marks are complete: an engine can still round a parameter down in its code while the
catalogue says nothing, and then 2.7 becomes 2 without a word.

## Clarifications

### Session 2026-12-22

Autonomous defaults (reversible decisions under the owner's standing rule; nobody was asked).

- Q: What counts as "refused"? → A: An error with the code `mgl.sem.param_integer` ("whole-number parameter") on the plan
  paths, and the existing `params.integer` refusal on the CLI and MCP generator paths; nothing is compiled or generated.
- Q: What about parameters marked as rounded down on purpose? → A: They keep the warning `mgl.sem.param_truncated`: that
  is a message, so the value is never truncated silently, and old plans that use them keep compiling unchanged.
- Q: How is a silent rounding found? → A: By a catalogue audit: for every engine parameter that is neither marked
  whole-number nor rounded-down, the engine is run on the catalogue's fixture input with a value k and k + 0.5 for three
  values of k inside the range; when all three pairs give identical notes, the parameter is a suspect. Each suspect must
  be marked in the catalogue (whole-number or rounded-down) or listed in a reviewed allow-list with a reason (for example
  a parameter whose steps are coarse but continuous). The audit fails on an unlisted suspect.
- Q: Does marking a parameter whole-number change old plans? → A: A plan that already gives a fractional value for a
  newly marked parameter would start to fail. So a newly found parameter is marked rounded-down (warning only), never
  whole-number, unless the version corpus and every MGL fixture contain no fractional value for it.

### Session 2026-12-22 (clarify)

- Q: Is the audit a product command or a test? → A: A test only (part of `mgl.integer_param_fraction`); no new CLI or
  MCP surface. Its allow-list is a reviewed text file beside the test (engine, parameter, reason), sorted.
- Q: How long may the audit take? → A: At most 300 seconds on the record machine (the test timeout); six engine runs per
  probed parameter on the fixture input.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Every path refuses 2.7 for a whole-number parameter (Priority: P1)

An author gives `steps 2.7` to an engine whose `steps` is whole-number, in a track's PARAM, a section's PARAM, the JSON
form, the CLI and the MCP tool. Each refuses with a message naming the parameter and suggesting 2 or 3.

**Why this priority**: It is the ledger's failure case.

**Independent Test**: `mgl.integer_param_fraction` — run each path with the planted value.

**Acceptance Scenarios**:

1. **Given** a plan whose track has `PARAM steps 2.7`, **When** it is validated, **Then** `mgl.sem.param_integer` names
   `steps`, suggests 2 or 3, and the plan does not compile.
2. **Given** the same value in a section's PARAM and in the JSON form, **When** validated, **Then** the same code is given.
3. **Given** the shared parameter check that `midigenesis generate --param` and the MCP generator tools both call, **When**
   it is given `steps = 2.7`, **Then** it refuses with `params.integer` and nothing is generated (the existing per-engine
   `params.integer` tests under tests/core_standalone stay as they are).
4. **Given** a parameter marked rounded-down and the value 2.7, **When** validated, **Then** the warning
   `mgl.sem.param_truncated` says it is played as 2.

---

### User Story 2 - No engine rounds a parameter down silently (Priority: P2)

A maintainer runs the catalogue audit. Every parameter whose engine ignores the fractional part is marked or listed.

**Why this priority**: It closes the cause, not one case.

**Independent Test**: `mgl.integer_param_fraction_audit` over the built-in catalogue.

**Acceptance Scenarios**:

1. **Given** the built-in catalogue, **When** the audit runs, **Then** it reports 0 unlisted suspects.
2. **Given** a planted test engine that floors an unmarked parameter, **When** the audit runs, **Then** it names the
   engine and the parameter and fails.

### Edge Cases

- A value such as 3.0 is a whole number and is accepted.
- A fractional value outside the range gives the range error first (MG-621 order: range, then whole number).
- Parameters with a range narrower than 1 (for example 0..1) are not probed with k + 0.5 beyond the range; the audit picks
  values inside the range or skips the parameter with the reason "range below one step".
- Opt-in parameters are probed with their opt-in switched on.
- Old `.mgl` files and the version corpus load and compile unchanged.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: A fractional value for a whole-number parameter MUST be refused on the track PARAM, section PARAM and JSON
  plan paths with `mgl.sem.param_integer`, and on the CLI and MCP generator paths with `params.integer`.
- **FR-002**: A fractional value for a rounded-down parameter MUST give `mgl.sem.param_truncated` and compile as today.
- **FR-003**: The catalogue audit MUST probe every parameter that is neither whole-number nor rounded-down and fail on any
  parameter whose engine ignores the fractional part on all three probes, unless it is in the reviewed allow-list with a reason.
- **FR-004**: A parameter newly found by the audit MUST be marked rounded-down (warning) unless no corpus document or MGL
  fixture gives it a fractional value, in which case it may be marked whole-number.
- **FR-005**: Every refusal and warning MUST name the parameter, the value and the nearest whole numbers inside the range.
- **FR-007**: The audit MUST finish within the 300-second test timeout and read its allow-list from a reviewed, sorted text file beside the test.
- **FR-006**: Old `.mgl` files and the version corpus MUST keep their outcomes and song hashes.

### Key Entities

- **Audit suspect**: engine id, parameter, probe values, reason; resolution: marked whole-number, marked rounded-down or allow-listed.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 5 of 5 paths refuse 2.7 for a whole-number parameter.
- **SC-002**: 0 unlisted audit suspects in the built-in catalogue.
- **SC-003**: 100% of version-corpus documents keep their outcome and song hash.

## Assumptions

- The catalogue's parameter contracts (whole-number, rounded-down, range, default) are the one source the plan check, the
  CLI and MCP read.
- The audit runs offline on the catalogue fixture input; no provider is involved.
