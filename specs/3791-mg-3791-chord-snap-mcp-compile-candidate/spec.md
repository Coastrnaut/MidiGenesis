# Feature Specification: Compile a chord-following lead as a candidate and gate it over the tool server (MG-3791)

**Feature Branch**: `feat/g-engines-5`

**Created**: 2026-12-21

**Status**: Draft

**Input**: Ledger MG-3791: "chord_snap and MCP compile_candidate/evaluate.gate". Moved from MG-2605 AC-6; rests on MG-621 (`chord_snap`), MG-626 (`mgl.compile_candidate`) and the tool `evaluate.gate`.

## Clarifications

### Session 2026-12-21

Autonomous run: each answer is the recommended, reversible default.

- Q: Does the ledger ask for a new tool or parameter? → A: No. All three parts were found delivered; the proof of the whole journey is missing.
- Q: Which engines count as motif and phrase engines? → A: Those of the categories motif and phrase, the scope of MG-621.
- Q: Must the gate also take a candidate on a draft branch of an open song? → A: Not here. The person checks and approves that one in the studio; it is reported as follow-up.
- Q: Which share of chord tones is enough? → A: 85% over all engines together, the floor of MG-621, and more than with the parameter off.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Write, compile, gate (Priority: P1)

A person's AI assistant writes a plan whose lead is a motif or phrase engine and asks that strong beats follow the chords
(`chord_snap`). The person allowed the assistant to store candidates. The assistant compiles the plan into a candidate and runs the
hard gate on that candidate, without a file or path. The person's song does not change.

**Why this priority**: each step exists and is tested alone; no check shows that the steps work together for the engines in question.

**Independent Test**: for every motif and phrase engine, make the journey and read the gate's answer and the lead's notes.

**Acceptance Scenarios**:

1. **Given** the permission to store candidates, **When** the assistant compiles a plan with any motif or phrase lead and `chord_snap` on, **Then** a candidate is stored, the gate passes on it, and the gate's answer names the same revision as the compile answer.
2. **Given** the same plan with `chord_snap` off, **When** both candidates are compared, **Then** over all these engines together a larger share of strong-beat lead notes are chord tones with it on.
3. **Given** a candidate that breaks a condition of the gate, **When** the gate runs, **Then** it does not pass and names the condition.

---

### User Story 2 - Nothing is stored without permission or with a wrong plan (Priority: P1)

**Why this priority**: the permission is the person's protection.

**Independent Test**: make the journey without the permission, and with a plan that cannot use `chord_snap`.

**Acceptance Scenarios**:

1. **Given** no permission to store candidates, **When** the assistant compiles, **Then** the call is refused with the permission's name and no candidate exists.
2. **Given** an engine that has no `chord_snap`, **When** a plan sets it, **Then** the compile is refused, names the parameter, and no candidate exists.

### Edge Cases

- `chord_snap` with a value outside 0 and 1: refused, nothing stored.
- The gate on a candidate id that was never stored: refused.
- The gate itself needs no permission to write, since it only reads.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Every engine of the motif and phrase families MUST accept `chord_snap` in a plan that is compiled over the tool server, off by default.
- **FR-002**: With the candidate permission, compiling MUST store one candidate and return its id, project and revision; the gate MUST accept these three as they are.
- **FR-003**: The gate MUST pass for a valid candidate, and MUST not pass and name the condition for a candidate that breaks one.
- **FR-004**: Without the permission, compiling MUST be refused with the permission's name; a plan that cannot use the parameter MUST be refused with the parameter's name; both MUST store nothing.
- **FR-005**: No step MUST change a project, its file or the main song, or take a path.
- **FR-006**: Tools, their schemas, plans and songs of today MUST NOT change.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 100% of the motif and phrase engines complete the journey (compile, gate passes, same revision).
- **SC-002**: Over all these engines at least 85% of the strong-beat lead notes are chord tones with `chord_snap` on, and the share is higher than with it off. A strong beat is beat 1 or 3 of a 4/4 bar; a chord tone is a note of the chord that sounds at that moment, in any octave.
- **SC-003**: 0 candidates exist after a refused call.
- **SC-004**: The check fails when `chord_snap` is not passed on to the engine (planted fault).

## Assumptions

- The scope of `chord_snap` is that of MG-621: the engines of the categories motif and phrase. Other engines whose names hold these words are not in it.
- The journey uses a temporary session, the target for which `evaluate.gate` takes a candidate. A candidate on a draft branch of an open song is checked and approved by the person in the studio (MG-626); gating it over the tool server is not part of this feature and is reported as follow-up.
- The parts are already delivered; a change of behaviour happens only if the proof finds a fault.
