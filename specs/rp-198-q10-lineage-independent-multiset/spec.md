# Feature Specification: Q10 lineage and the independent note multiset (RP-198)

**Feature Directory**: `specs/rp-198-q10-lineage-independent-multiset`
**Created**: 2026-12-10
**Status**: Draft
**Input**: Research ledger RP-198 (bound 2026-12-10 from alloc-research.md, owner 18:05 EST "Draft and bind tonight";
steer.md 844e3741f). Close Q10 on the five-origin lineage sidecar and the independent SMF note multiset rebuilt by NE5'
(plan `docs/lab/research-review-audit/agents-1210b/b108-q9-q11-receipt-plans.md` §Q10, 5ab4c8bfd; endpoint
`agents-1210b/b98/part-4-endpoint.md` §2). In scope: the origin classes listed in the design, the frozen rule that
classifies each Q10 failure as model-caused or instrument-caused, the checker's expected class for b85r6's 13 and R7's 7
planted cases, review. Out of scope: the sidecar and NE5' code (MG-1134 sidecar AC; MG-1149, B3 NE5'). Research's rule
text and cases go to MG-1149 as input files, not as a ledger edge (no cycle). Success: the checker report on the 13 + 7
planted cases gives the expected class each time; the five origin classes are listed in the design; RT PASS.

## Context

Q10 asks whether every exported note of a song traces to qualifying model material of that song's run. Design v6.5 §7
fixes five origins (`model_direct`, `model_selected_tool`, `deterministic_expansion`, `native_autonomous`,
`silent_fallback`) plus the checker status `unattributed`; only the first three qualify. The product writes a lineage
sidecar; NE5', an independent tool, rebuilds the expected note multiset from raw records and compares it with the final
SMF. A gap remains (b103 part 2 §4.1, b101 M3): instrument failures (sidecar or log defects) scale with the GEN arm's
record count, so an instrument defect could look like an arm effect. Design v6.5 §7 therefore requires each Q10 failure
to be classed model-caused or instrument-caused by a frozen rule, with any pilot instrument failure a no-go. This
feature writes that rule, the expected classes for the planted cases and the handoff to engineering.

## Clarifications

### Session 2026-12-10

Autonomous run: every question resolved with the recommended default (reversible research-lead decision).

- Q: When a song has both a model-caused note failure and an instrument defect, which class is reported? → A: The
  primary cause is model-caused; the instrument flag is still recorded and counts for the pilot no-go.
- Q: When a raw record needed by NE5' is missing or corrupt, what makes the failure instrument-caused rather than
  ambiguous? → A: Instrument-caused iff the wire `result` record proves an intact accepted answer for that window
  (successful result with its response sha256); otherwise ambiguous.
- Q: How is a mock answer found in a real-labelled run classed? → A: Instrument-caused (a harness record is false);
  Q10 = 0.
- Q: How is an exporter defect classed (a note dropped, duplicated or changed at export while the answers are intact)?
  → A: Model-caused in the design's sense (the song's notes do not trace on raw records), and also flagged as a product
  defect in the report.
- Q: How are R7 fixtures with several variants counted? → A: One row per variant (R7-1a, R7-1b, ...); the 13 + 7
  acceptance is met only when every row matches.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Engineering builds the classifier from one frozen rule (Priority: P1)

The engineering lead reads one research file that defines the origins, the Q10 rule and the failure-cause classes
(model-caused, instrument-caused, ambiguous) as decisions on raw records, and builds the NE5' classifier without asking
research what a class means.

**Why this priority**: The classifier decides the pilot no-go; an undefined class would let a defect pass as an arm
effect.

**Independent Test**: An RT reader who did not write the file classifies three cases (one per cause class) from the
rule alone and gets the file's expected class.

**Acceptance Scenarios**:

1. **Given** the rule file, **When** a reader looks up any origin or cause class, **Then** it is defined by facts about
   raw records, the rebuild and the sidecar.
2. **Given** a failure that fits no class, **When** the rule is applied, **Then** it is ambiguous, Q10 = 0, and the
   rule states how ambiguous failures count for the pilot no-go and the sensitivity estimate.

### User Story 2 - Every planted case has an expected class (Priority: P1)

The lead runs NE5' and the classifier on fixtures built from b85r6's 13 and R7's 7 planted cases (with their variants)
and compares each result with a hand-computed expected origin, Q10 value and cause class.

**Why this priority**: The acceptance of RP-198 is that the checker report matches every expected class.

**Independent Test**: Each case row states its construction, expected decisive origin or status, Q10 and cause class;
each cause class has at least two cases; swapping b108's planted (a) and (b) labels makes the report fail.

**Acceptance Scenarios**:

1. **Given** a case row, **When** the rule is applied by hand, **Then** it gives the row's expected values.
2. **Given** the case list, **When** counted by cause class, **Then** model-caused, instrument-caused and ambiguous each
   have at least two cases.

### User Story 3 - The pilot no-go is checkable (Priority: P2)

The statistics reviewer and RT can check, on a dry-run pilot report, that one instrument failure in either arm gives
no-go and zero gives go on this criterion.

**Why this priority**: The no-go is the design's guard against instrument-driven arm effects.

**Independent Test**: The case list holds a planted dry-run pilot report with one instrument failure (expected no-go)
and one with none (expected go on this criterion).

**Acceptance Scenarios**:

1. **Given** a dry-run pilot report with one instrument-caused or ambiguous failure in either arm, **When** the go/no-go
   rule is applied, **Then** it returns no-go with no exclusion, retry or second pilot.

### Edge Cases

- A song with both a model-caused note failure and an instrument defect: primary cause model-caused; the instrument
  flag still counts for the pilot no-go.
- A note that matches both an unselected native result and the accepted answer: the causal source is the accepted
  answer (qualifies); a sidecar citing the native result fails.
- A superseded note never exported: no false failure.
- A P+ song can reach only `model_direct` and `deterministic_expansion`; a P+ sidecar citing a tool result is false.
- A mock answer in a real-labelled run fails closed.
- Duplicated identical notes are matched as a multiset with multiplicity.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The feature MUST publish one Q10 rule file defining the five origins and the `unattributed` status (as
  design v6.5 §7 and b98 §2.1), the qualification rule (Q10 = 1 iff every exported note has a qualifying origin, the
  multiset rebuilt by NE5' equals the final SMF multiset with multiplicity, and the sidecar agrees), and the same rule
  text for both arms.
- **FR-002**: The rule MUST classify every Q10 failure as model-caused, instrument-caused or ambiguous by stated facts
  about raw records, the NE5' rebuild and the sidecar; ambiguous failures have Q10 = 0, count as instrument failures for
  the pilot no-go and are not excluded in the instrument-excluded sensitivity estimate. A missing or corrupt raw record
  is instrument-caused iff the wire `result` record proves an intact accepted answer, else ambiguous; a mock answer in a
  real-labelled run is instrument-caused; an exporter defect is model-caused and flagged as a product defect.
- **FR-003**: The rule MUST state the precedence when a song has failures of more than one class: model-caused is the
  primary cause; any instrument or ambiguous flag is still recorded and counts for the pilot no-go.
- **FR-004**: The feature MUST publish a case file with b85r6's 13 cases and R7's 7 fixtures (each variant a row), each
  with construction, expected decisive origin or status, Q10 and cause class; plus b108's planted (a), (b), (c) and the
  label-swap check; at least two cases per cause class; one row per R7 variant.
- **FR-005**: The feature MUST state the pilot no-go rule (zero instrument or ambiguous failures across all initiated
  pilot cells; one or more is no-go; no exclusion, retry or automatic second pilot) and its two planted dry-run reports.
- **FR-006**: The feature MUST confirm, by quoting the line, that the five origins are listed in the design (v6.5 §7),
  and give the design writer (RP-190 lane) a note to keep them in the next revision; it MUST NOT edit the design files.
- **FR-007**: The rule file and case file MUST each be frozen by sha256, recorded in status.md and in the handoff note
  to MG-1149 and MG-1134 (input files, not a ledger edge).
- **FR-008**: The feature MUST stay outcome-blind, spend nothing, call no provider, change no product code and edit no
  frozen or registration-listed file; engineering needs go in a handoff note.

### Key Entities

- **Origin**: one of five per exported note, or the status `unattributed`.
- **Cause class**: model-caused, instrument-caused or ambiguous, per failing song.
- **Planted case**: construction, expected origin/status, Q10, cause class.
- **Checker report**: engineering's `q10-classifier-report.json` (MG-1149) with verdicts per fixture.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 100% of the 13 + 7 planted cases (every variant row) carry an expected origin or status, Q10 and cause
  class; 0 rows need a judgement not stated in the rule.
- **SC-002**: Each cause class has >= 2 planted cases; the label-swap check is stated.
- **SC-003**: The rule and case files have sha256 values recorded in status.md and the handoff note; re-hashing
  reproduces them.
- **SC-004**: The design line listing the five origins is quoted with its file and commit (v6.5 §7).
- **SC-005**: The engineering checker report matches every expected class (owed by MG-1149; blocked until it exists).
- **SC-006**: A non-writer RT PASS record names both hashes (owed by the reviewer; blocked until given).

## Assumptions

- "Model-caused" is the design's term for a failure visible on raw records (the song's notes do not trace to
  qualifying material), whatever produced the extra or missing notes (model, route or exporter); it is the
  arm-attributable class. "Instrument-caused" means the song qualifies on raw records but a measurement record
  (sidecar, log, run label, binary identity) is missing, inconsistent or false.
- b85r6's "fallback" class maps to `native_autonomous` when the fallback was announced and to `silent_fallback` when it
  was not; its "autonomous_native" is the design's `native_autonomous`.
- Files go to `docs/lab/research-review-audit/agents-1210b/q9-q11/` beside RP-197's Q9 files.
