# Feature Specification: N1, N3, N5 (RP-217)

**Feature Directory**: `specs/rp-217-n1-n3-n5`
**Created**: 2026-12-10
**Status**: Draft
**Input**: Research ledger RP-217 (P3; bound 2026-12-10 from alloc-research.md, owner 18:05 EST "Draft and bind
tonight"; steer.md 844e3741f §8 "Research order after T6 ($0)" item 8). Sources of N1, N3 and N5:
`docs/lab/research-review-audit/steer12-new-idea-proposals.md` (N1 l.21, N3 l.135, N5 l.221, rev b l.252, N3 rev b
l.262, N5 rev b l.293) and `docs/lab/research-review-audit/steer12-6-research-input.md` (row 12 l.24, row 14 l.25,
order l.135-137). Acceptance: "Source of N1/N3/N5 named (doc + line) and protocols committed (sha) before the run; each
of N1/N3/N5 has protocol, run log and report".

## Context

- **N1, MIDI-lane defect loop**: which defects the MIDI-lane songs carry and at which stage (plan, compile, arrange,
  export) they arose, stratified by build and T2 cell.
- **N3, failure replay corpus**: of the failed, refused or truncated cells of stage 2, R-1..R-6, T1 and T2, how many the
  current code converts offline from the recorded responses (accepted or correctly classified), with zero provider
  calls.
- **N5, one-repair denominator**: in the RC1 bench records, the share of cells accepted with at most one repair turn,
  kept separate from T1's own analysis.

This feature writes the three protocols and report shells now, outcome blind; each runs only after T6 (N1 also after
the MIDI lane closes).

## Clarifications

### Session 2026-12-10

Autonomous run: each question resolved with the recommended default (reversible research decision).

- Q: Is the RC1 data used by N1, N3 and N5 allowed? → A: Yes, but only after T6 (research's release of RC1 results),
  read by sha from released records, and every number is labelled with its stratum; none is new RC1 evidence.
- Q: One protocol file or three? → A: One file with three sections, so one commit sha covers all three; each section
  has its own run log path and report section.
- Q: N1 stage rule? → A: The earliest stage whose output shows the defect (plan, compile, arrange, export), fixed in the
  protocol; a defect seen at no stage output is "unclassified".
- Q: N3 sources? → A: Failed, refused or truncated cells of stage 2, R-1..R-6, T1 (loop_limit) and T2 (failed role
  loops), each stratum reported separately; responses read only from kept checkpoints.
- Q: N5 split with T1? → A: T1's own report (RP-210) gives acceptance at 0 and 1 repair; N5 counts only the RC1 bench
  records, by `status` and `repairs`.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Three protocols committed before any run (Priority: P1)

**Why this priority**: the acceptance needs the source lines named and each protocol committed (sha) before its run.

**Independent Test**: The protocol file has an N1, an N3 and an N5 section, each naming its source (doc + line), its
inputs by rule, unit, denominators (every unit in exactly one row), outcomes with formulas, the stage or class rule
fixed in advance, strata, exclusions and an empty report table.

**Acceptance Scenarios**:

1. **Given** each section, **Then** it names its source doc and line numbers.
2. **Given** N1, **Then** its stage rule (earliest stage whose output shows the defect) and its strata (build, T2 cell)
   are fixed before any song is read.
3. **Given** N3, **Then** only offline replay paths are allowed and zero provider calls is an acceptance item.
4. **Given** N5, **Then** acceptance is `status == "ok" && repairs <= 1`, and the cell field `accepted` is never read
   as plan acceptance.

### User Story 2 - Run log and report for each after T6 (Priority: P2)

**Independent Test**: After its run, each of N1/N3/N5 has a run log path and a filled report with the protocol sha.

**Acceptance Scenarios**:

1. **Given** a protocol sha, **When** its run ends, **Then** its report cites the sha and the run log and fills every
   row of its denominator table.
2. **Given** a unit with missing input, **Then** it is counted in its own row, never dropped.

### Edge Cases

- N1: a song whose hash does not match the index: excluded and listed; a song with no kept plan: its own row.
- N3: a run line without a kept checkpoint: its cells go to "response not kept"; a replay that diverges is "diverged",
  never re-sent.
- N5: a cell whose record is missing: "record missing".
- Strata (RC1, MIDI frozen, MIDI optimised, T1, T2) are never pooled.
- A crash or timeout of an analysis step is counted as a technical failure with its exit code and listed, never
  dropped.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: One research protocol file under `docs/lab/research-review-audit/after-t6/` with sections N1, N3, N5,
  committed by the research lead before any of the three runs; each report cites that sha.
- **FR-002**: Each section MUST name its source doc and line, and carry inputs, unit, denominators, outcomes, rule,
  strata, exclusions and report shell.
- **FR-003**: N1 stage rule and defect classes MUST be fixed in the protocol; strata by build sha and T2 cell.
- **FR-004**: N3 MUST use only offline replay (recorded-response replay, offline parse/validate/lint, mock repair);
  0 provider calls; diverged requests are never re-sent.
- **FR-005**: N5 MUST count by `status` and `repairs` only and keep RC1 bench records separate from T1.
- **FR-006**: Each of N1/N3/N5 MUST have a run log path and a report after its run.
- **FR-007**: Runs are offline, 0 USD, on released or bin-root binaries only, after T6; N1 also after the MIDI lane
  closes.
- **FR-008**: Outcome blind until the run (no run folder, cells file, MidiGenesis-out content, lane-log result field,
  rulings-2026-12-10.md or holdout path read while writing the protocols).
- **FR-009**: No quality claim; N3 "converts" means offline handling of the old response only; none is RC1 evidence.
- **FR-010**: Each number in a report MUST carry its stratum label (RC1, MIDI frozen, MIDI optimised, T1, T2).
- **FR-011**: After the fixing commit the fixed part of the protocol MUST NOT be edited; any change is a dated deviation
  note under it (what, why, before or after any run), and the original text stays.

### Key Entities

- **Protocol section**: id (N1/N3/N5), source lines, inputs, unit, denominators, outcomes, rule, strata.
- **Unit row** (after the run): unit id, stratum, denominator row, outcome.

## Success Criteria *(mandatory)*

- **SC-001**: 3/3 sections name source doc and line.
- **SC-002**: Protocol commit sha earlier than each run's first log line.
- **SC-003**: After each run, 100% of units are in exactly one denominator row.
- **SC-004**: N3 run: 0 provider calls (transport spy or wire log count).

## Assumptions

- T1 and T2 analyses stay in RP-210's reports; N5 uses only RC1 bench records.
- Times EST.
- The run is done by research or the lead under a later scoped brief that names the runner and the copied binary
  (path and sha256); this feature runs nothing now.
