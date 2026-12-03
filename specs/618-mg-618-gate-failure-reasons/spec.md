# Feature Specification: Gate failure reasons

**Feature Branch**: `618-mg-618-gate-failure-reasons` (spec directory; work happens on the warm-slot branch
`feat/mg-618-gate-reasons`)

**Created**: 2026-12-02

**Status**: Draft

**Input**: Round 5 plan entry MG-618 (dependency MG-617) in docs/round5/round5-plan.md: "List every reason when the hard
gate fails and make the range check honour REGISTER and PROGRAM or name the default instrument range it used; the MCP
gate lists every range error (research EP-21). Acceptance: Every failed gate prints all its reasons; a REGISTER inside
the declared PROGRAM's instrument range passes and one outside fails naming the range used; MCP evaluate_gate returns
all range errors with consistent track ids."

## Context

The research lead found three problems with the hard gate (docs/lab/engineering-plan.md EP-21):

1. `analyze` reported `"hardGatePassed": false` with no reason. The person writing the plan (an AI or a human) had to
   guess why. The cause was a bass REGISTER D1..D3: D1 is MIDI 26, below the floor (28) of the bass instrument range
   (docs/lab/songs2/NOTES.md, "Compiler and gate errors hit", item 3).
2. The range check uses the role's default instrument whatever PROGRAM the track declares, and the message does not
   say which range it used, so a writer cannot tell whether a register is acceptable.
3. Over MCP, `evaluate_gate` reported only the first out-of-range note per track, so each fix revealed another error;
   and its `track_id` (the track's stable id, 2 for BASS) did not match the track's position in `score_summary`
   (index 1) (docs/lab/mcp-trial.md, errors item 4 and proposal P7).

Predecessor MG-617 is a conservative ordering predecessor only; this feature does not depend on its code (divergence
note: built before MG-617 is recorded).

## Clarifications

### Session 2026-12-02

Resolved autonomously with reversible documented defaults (owner rule: work autonomously; no owner blocker found).

- Q: Does a failed gate change the exit code of `mgl compile` or `analyze`? → A: No; both keep their exit codes (the
  gate is a report, compile and analysis succeeded). Reasons are printed on standard output after the existing lines.
- Q: Which diagnostics count as "reasons" on the CLI and export surfaces? → A: Every error-severity gate diagnostic;
  warnings are not reasons (they never fail the gate). MCP `evaluate.gate` keeps returning all severities.
- Q: How many range reasons per track before summarising? → A: 32 note reasons per track, then one summary reason
  (code `gate.range`, no note id) with the total count and lowest/highest offending pitch.
- Q: Is anything persisted? → A: No. Reasons are computed on demand; no project, workspace or ledger data changes.
- Q: How is the acceptance demonstrated? → A: Core unit tests (D1 vs E1 bass with PROGRAM 38, cello PROGRAM 42,
  unknown PROGRAM naming the role default, multiple reasons, per-track cap), a CLI test of `analyze` and `mgl compile`
  on a D1 bass plan, and an MCP test that one `evaluate.gate` call lists two out-of-range notes with `track_index`
  matching `score.summary`.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A failed gate explains itself (Priority: P1)

A plan writer compiles a plan and analyses the result. When the hard gate fails, every surface that reports the gate
result (the `analyze` command, the export quality report and the `mgl compile` command) lists every reason, each with
its code, the track it concerns and a readable explanation.

**Why this priority**: A silent `false` stalls the writer; this is the core complaint of EP-21.

**Independent Test**: Analyse a song whose bass plays D1; the output shows `hardGatePassed: false` and at least one
reason naming the bass track, the note, and the range it was checked against.

**Acceptance Scenarios**:

1. **Given** a song that fails the gate for two different reasons (a missing required role and an out-of-range note),
   **When** the gate runs, **Then** both reasons are reported.
2. **Given** a song that fails the gate, **When** `analyze` prints its result, **Then** the JSON contains
   `hardGatePassed: false` and a non-empty list of reasons.
3. **Given** a song that passes the gate, **When** `analyze` prints its result, **Then** the output is unchanged from
   before this feature (no reasons list), so existing consumers and fixtures are unaffected.
4. **Given** an MGL plan whose compiled song fails the gate, **When** `mgl compile` writes the MIDI file, **Then** it
   also prints a gate failure line with every reason (the compile itself still succeeds).

### User Story 2 - The range check honours the declared instrument and names the range (Priority: P1)

The range check uses the instrument that the track's PROGRAM declares when the studio knows that instrument for the
track's role, and otherwise the role's default instrument. Every range reason names the instrument, its low..high
range, and where the range came from (the PROGRAM, or the role default because the PROGRAM is not a known instrument
for the role). When the plan declared a REGISTER for the track, the reason also names that register.

**Why this priority**: Without the range named, the writer cannot fix the register correctly.

**Independent Test**: A bass track with PROGRAM 38 (synth bass, range 28..67) and REGISTER E1..D3 passes; the same
track with REGISTER D1..D3 producing a D1 note fails with a reason naming `synth_bass 28..67` and the register.

**Acceptance Scenarios**:

1. **Given** a bass track with a known bass PROGRAM and notes within E1..D3, **When** the gate runs, **Then** no range
   reason is reported.
2. **Given** the same track with a note at D1 (26), **When** the gate runs, **Then** it fails and the reason names the
   instrument, the range 28..67, the source (PROGRAM 38) and the offending pitch.
3. **Given** a track whose PROGRAM is not a known instrument for its role, **When** a note is out of the role default
   range, **Then** the reason says the role default instrument range was used.
4. **Given** a strings track with PROGRAM 42 (cello, 36..76), **When** a note at 80 appears, **Then** the gate fails
   naming cello 36..76 (the declared instrument is honoured, not the wider strings default).

### User Story 3 - MCP gate lists every range error with consistent track ids (Priority: P2)

An AI agent using MCP `evaluate.gate` receives every out-of-range note (up to a stated cap per track, with a count of
the rest) in one call, and each diagnostic carries the track name and its position in the `score.summary` track list,
so it can be matched without guessing the id base.

**Why this priority**: Saves repeated fix-and-recheck rounds (the lab agent needed one gate run per error).

**Independent Test**: Open a project whose bass has notes out of range in two sections; one `evaluate.gate` call returns
a range diagnostic for each, each with `track` = "BASS" and `track_index` equal to the bass's index in `score.summary`.

**Acceptance Scenarios**:

1. **Given** a track with out-of-range notes at two different ticks, **When** `evaluate.gate` runs once, **Then** both
   notes are reported.
2. **Given** any gate diagnostic about a track, **When** it is returned, **Then** `track` equals the track's name and
   `track_index` equals that track's 0-based position in the `score.summary` `tracks` array; diagnostics about no track
   carry `track` "" and `track_index` -1.

### Edge Cases

- A track with hundreds of out-of-range notes (a five-octave sweep): reasons are capped per track (32 notes) followed by
  one summary reason giving the total count, lowest and highest offending pitch, so output stays bounded.
- Drums and percussion tracks are never range-checked (unchanged).
- Roles listed as artistic range exceptions are skipped (unchanged).
- `enforce_ranges` false: no range reasons (unchanged).
- A REGISTER that cannot be parsed or is reversed: the gate ignores it (range taken from PROGRAM/role default); compile
  already validates REGISTER syntax.
- Empty tracks: no range reasons.
- A PROGRAM that matches an instrument of another role is not used (role default applies), to avoid surprising ranges.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The hard gate MUST report every failing condition it detects (structural validation errors, missing
  roles, duration, range, lock violations) rather than stopping at the first.
- **FR-002**: The range check MUST resolve each pitched track's instrument from the track's role and PROGRAM: the
  catalogued instrument with that role and program, otherwise the role's default instrument.
- **FR-003**: Every range reason MUST name the track, the instrument, its low..high range in MIDI numbers and note
  names, the source of the range (PROGRAM n, or role default), and the offending pitch.
- **FR-004**: When a declared REGISTER is known for the track (from the MGL plan), range reasons MUST also name that
  register.
- **FR-005**: The range check MUST report every out-of-range note of a track up to 32 per track, then one summary reason
  with the total count and the lowest and highest offending pitch.
- **FR-006**: `analyze` MUST add a `hardGateReasons` list (each with severity, code, message, track name, tick) when
  the gate fails; when it passes the output MUST stay exactly as before.
- **FR-007**: The export package quality report MUST add the same reasons list when the gate fails and stay unchanged
  when it passes.
- **FR-008**: `mgl compile` MUST run the gate on the compiled song with the plan's REGISTERs and, when it fails, print
  `gate: fail` followed by every reason on standard output; its exit code and its existing output lines MUST stay unchanged.
- **FR-009**: MCP `evaluate.gate` diagnostics MUST include `track` (name) and `track_index` (0-based position in the
  score's track list, the same order as `score.summary`), keep `track_id`, and list all range errors subject to the
  existing 200-diagnostic cap and `truncated` flag.
- **FR-010**: The gate logic MUST stay in the Qt-free, network-free core.

### Non-goals

- No pre-compile plan lint (MG-619 owns `mgl validate --lint` and register warnings before compile).
- No automatic fixing of out-of-range notes.
- No change to which instruments exist or their ranges.
- No studio GUI redesign; the studio does not currently display gate reasons and none is added here.

### Key Entities

- **Gate reason**: one diagnostic with severity, code, message, track id, note id and tick; range reasons carry the
  instrument, range, range source, optional REGISTER and pitch in their message.
- **Declared register**: a track name mapped to the low..high MIDI register the plan declared; owned by the MGL plan,
  passed to the gate read-only.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 100% of failed gate results on the CLI, export and MGL compile surfaces show at least one reason; 0 silent
  failures in the tests.
- **SC-002**: The lab case (bass D1 with a bass PROGRAM) fails with a reason naming the 28..67 range; the corrected
  register (E1) passes.
- **SC-003**: A track with N out-of-range notes (N <= 32) yields N range reasons from one gate run.
- **SC-004**: For every track diagnostic in `evaluate.gate`, `track_index` matches the `score.summary` position (checked
  for all tracks in the test fixture).
- **SC-005**: Songs that passed the gate before still pass unless a track's PROGRAM names a narrower catalogued
  instrument for its role that the notes exceed; existing regression tests stay green.

## Assumptions

- MGL track names equal the compiled track names, so REGISTERs can be associated by name.
- Instrument ranges are those of the existing instrument catalogue (MG-030).
- The per-track cap of 32 and the reasons-only-on-failure output shape are reversible defaults.
