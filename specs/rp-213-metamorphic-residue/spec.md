# Feature Specification: Metamorphic residue (RP-213)

**Feature Directory**: `specs/rp-213-metamorphic-residue`
**Created**: 2026-12-10
**Status**: Draft
**Input**: Research ledger RP-213 (P3; bound 2026-12-10 from alloc-research.md, owner 18:05 EST "Draft and bind
tonight"; steer.md 844e3741f §8 "Research order after T6 ($0)" item 4). Narrowing: steer12-6-research-input.md (blob at
e079b4b8c) row 10 ("narrow to the residue: metrics and relations the E-entries did not cover, and per-strategy relations
for the newer engines") and §5 step 3. Registered design that must not be repeated: E41 in
`docs/lab/round6/experiments-r6.md` (read only). Acceptance: "Relation list committed (sha) before the run; each relation
has planted inputs and expected invariance; failures listed".

## Context

E41 is the registered metamorphic census: seven relations (transposition, tempo scaling, time shift, track reorder,
MIDI channel remap, enharmonic respelling, section reorder) over registered metrics, catalog engines and the analyzers
of its component list. This feature covers only what E41 leaves out: relations E41 does not name, and components added
after E41's component list was fixed (engines, analyzers and metrics that first appear at the release-candidate SHA).
It writes the relation list, its planted inputs and expected behaviour, and an empty failure report now, outcome blind;
the run happens only after T6.

## Clarifications

### Session 2026-12-10

Autonomous run: each question resolved with the recommended default (reversible research decision).

- Q: Which relations make up the residue? → A: Twelve relations not named by E41, fixed in the list file: velocity
  scaling, reorder of simultaneous events, ticks-per-quarter change, SMF format 0 vs 1, pitch inversion,
  retrograde, adding an empty track, export then re-import idempotence, regeneration outside a lock leaves locked notes
  unchanged, seed change on fully written THEME tracks, section duplication for per-bar averages, and MGL whitespace and
  comment changes; plus one negative control relation that must be flagged.
- Q: How many cases per relation and component? → A: The 4 album dev fixtures x 3 seeds (7001, 7002, 7003) for every
  applicable pair, plus 200 seeded generated cases per relation and component class; a pair with no violation bounds the
  violation rate below about 0.015 (rule of three, 3/200), stated as the detectable rate.
- Q: Where is each component's expected behaviour stated? → A: In one expectation table in the list file, by component
  class (pitch, interval, rhythm, structure, dynamics metrics; engines; analyzers); a component in two classes takes the
  stricter expectation, written beside it at enumeration time without changing the table.
- Q: Are "not applicable" pairs failures? → A: No. Failures are violations, void controls and technical failures; not
  applicable pairs are a separate counted column.
- Q: Who runs it and with what binary? → A: A later scoped brief after T6 names the runner; the binary is a copy of the
  released or bin-root `studio` at a recorded sha256, never a gate or slot build.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Fixed residue relation list before any run (Priority: P1)

**Why this priority**: the acceptance needs the list committed (sha) before the run; without it any later list could
be fitted to results.

**Independent Test**: The relation file lists each residue relation with an id, the transform, the components it
applies to (by rule), the expected behaviour (invariant, equivariant with the stated map, or not applicable), a planted
pass input and a planted violating control, and states why the relation is not in E41.

**Acceptance Scenarios**:

1. **Given** E41's seven relations, **When** the residue list is written, **Then** no residue relation duplicates one
   of them (each row names the E41 relation it differs from, or "none").
2. **Given** a residue relation, **Then** it has at least one planted input (base fixture by path and blob hash plus
   the transform) and one planted violating control whose expected result is "flagged".
3. **Given** the list file, **Then** no run value appears in it.

### User Story 2 - Run and failure list after T6 (Priority: P2)

**Independent Test**: After T6, the report lists for every relation x component pair: cases run, violations, the
shrunk counterexample of each violation, inapplicable cases, and whether the planted control was flagged.

**Acceptance Scenarios**:

1. **Given** the committed list sha, **When** the run is done, **Then** the report cites that sha and every listed
   relation has a row (run, not applicable with reason, or not run with reason).
2. **Given** a planted violating control that is not flagged, **Then** that relation's run is reported void, never a
   pass.
3. **Given** a violation, **Then** it is listed with component, relation, input id and counterexample; no relation or
   expectation is edited after the run.

### Edge Cases

- A component added after the list sha: it is out of scope for this run and listed as "not covered".
- A relation that cannot be applied to a component (for example pitch transforms on drum tracks): "not applicable",
  with the rule, counted separately from passes.
- A crash or timeout: counted as a technical failure with its exit code, never dropped, never a pass.
- A relation whose expectation turns out wrong (the component's contract allows the change): reported as found, with a
  note; the expectation is not rewritten in this run.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The relation list MUST be one research file under `docs/lab/research-review-audit/after-t6/` and be
  committed by the research lead before the run; the report cites its commit sha.
- **FR-002**: Each relation MUST have: id, transform, component rule, expected behaviour, planted pass input, planted
  violating control, and the E41 relation it differs from.
- **FR-003**: Planted inputs MUST be dev or synthetic fixtures named by repository path and blob hash; no RC1 record,
  run output or holdout file is an input.
- **FR-004**: The component set MUST be defined by a rule: every metric, engine and analyzer in the catalog at the
  release-candidate SHA (all relations are new against E41, so all components are in scope; those absent from E41's
  component list are marked "new"), enumerated at run time from that SHA and committed before any case is run.
- **FR-005**: The report MUST list every failure (violation, void control, technical failure) with its inputs; no
  failure is omitted and no expectation is changed after the run.
- **FR-006**: The run uses released or bin-root binaries only, offline, 0 USD; no build, gate or slot binary.
- **FR-007**: Outcome blind until the run: no run folder, cells file, MidiGenesis-out content, lane-log result field,
  rulings-2026-12-10.md, E41 result or holdout path is read while writing the list.
- **FR-008**: No quality claim: results are reported as relation pass/fail counts only.
- **FR-009**: The list MUST hold the twelve residue relations and one negative control of the Clarifications, with
  case counts (4 dev fixtures x 3 seeds per applicable pair, 200 generated cases per relation and component class) and
  the detectable rate stated.
- **FR-010**: After the fixing commit the fixed part of the protocol MUST NOT be edited; any change is a dated deviation
  note under it (what, why, before or after any run), and the original text stays. Adding rows by the stated scope or
  enumeration rule before the run, committed before the first case, is not an edit.

### Key Entities

- **Relation**: id, transform, component rule, expectation, planted input, planted control, E41 difference.
- **Case result** (after T6): relation id, component, input id, outcome (pass / violation / not applicable / technical
  failure), counterexample.

## Success Criteria *(mandatory)*

- **SC-001**: The list's commit sha is earlier than the first run log line (0 cases run before it).
- **SC-002**: 100% of listed relations have a planted input and a planted violating control.
- **SC-003**: 0 listed relations duplicate an E41 relation.
- **SC-004**: After the run, 100% of listed relations have a report row and 100% of violations are listed.

## Assumptions

- T6 is research's release of RC1 results; the run starts only after it.
- The run is done by research or the lead under a later scoped brief; this feature does not run anything now.
- Times EST.
