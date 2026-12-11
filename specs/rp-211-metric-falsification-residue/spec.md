# Feature Specification: Metric-falsification residue (RP-211)

**Feature Directory**: `specs/rp-211-metric-falsification-residue`
**Created**: 2026-12-10
**Status**: Draft
**Input**: Research ledger RP-211 (bound 2026-12-10 from alloc-research.md; owner 18:05 EST "Draft and bind tonight";
steer.md 844e3741f §8 "Research order after T6 ($0)", item 2 "metric-falsification residue"). Acceptance: "Residue
metric list committed (sha) before the run; each residual metric has a planted falsifying case and result; no quality
claim". Predecessor: T6. Background: steer12-opp-01-09.md OPP-08 (§3-§5: limit to metrics the product shows or the
studies report; research writes one planted pair per metric with its expected direction); steer12-6-research-input.md
row 10 (narrow to the residue of E04/E41/E64, so no frozen design is repeated) and step 1 of its order;
rev12-metric-validity.md §5, §8.2, §8.6 (what each metric measures, blind spots); E64 expected movers
(`tools/evidence/entries/e64.cpp:57-69`, unchanged since 3190b5597).

## Context

RC1's metric checks cover invariance (E41 relations), null control and graded perturbations of 13 expected movers
(E64), detectors (E04) and composites, locks and edit cost (MG-1102..1107). They do not give a planted directional
contrast for most metrics that the manuscript, the composites or an RC1 primary name. This feature takes that residue:
it fixes, before any run, the list of residual metrics, one planted falsifying pair per metric (a base and a planted
version whose construct moves in a direction known by construction), the expected direction and the scoring rule. After
T6 it scores the pairs with released binaries at 0 USD and reports per metric whether the case falsified it. Metrics
are guards, not quality judgements: no result is a quality claim.

## Clarifications

### Session 2026-12-10

Autonomous run: each question resolved with the recommended default (reversible research decision).

- Q: Which metrics form the residue? → A: The 21 registry metrics that the manuscript, a composite or an RC1 primary
  name directly (rev12 §8.2 / §8.7), minus those already given a planted directional contrast by design in a registered
  entry: harmony.scale_alignment and rhythm.meter_coherence (E64 expected movers). Residue: 19 metrics. The other 103
  registry metrics are out of scope (OPP-08 §3: guards nobody optimises), listed with that reason. The residue is set
  by registered designs only, never by any entry's result.
- Q: What makes a case "falsifying"? → A: A pair (A, B) built so that the metric's stated construct (its registry card
  text, rev12 §8.2 "Measures") is higher in B than in A, or lower, by construction. The case falsifies the metric when
  the metric does not move in the expected direction by more than 1e-9 (no move, or the opposite move). "Unknown" on
  either side is reported as "undefined", not as a pass.
- Q: What if a known blind spot already predicts that the metric will not respond? → A: Each case targets the stated
  construct, not the blind spot; where rev12 already names a blind spot that the case touches, the row says "blind spot
  named in rev12" before the run, and the result is still reported.
- Q: Which material and binary? → A: New, small MGL dev fixtures written by research for this feature (no RC1 song, no
  R6-004 song, nothing sealed, no copied music), compiled and scored after T6 with the released bin-root `studio`
  binary (`studio analyze` or the command the released catalog names), 0 USD, no build. Fixture validity is checked
  with the same binary before scoring.
- Q: Where does an independent check of direction come from? → A: From construction (the planted edit), restated as a
  hand count where the metric's formula allows one (for example a share of notes); the MG-1047 oracle methods are used
  where they exist for that construct. Never the metric's own code.
- Q: How are seeds and repeat scoring handled, given that compiling an MGL plan can depend on a seed? → A: Every
  fixture is scored with `studio analyze --all` at one fixed seed (1) and scored twice; the two outputs must be
  byte-identical for the row to count (else the row is "undefined: not repeatable"). A and B always use the same seed
  and command.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Residue list fixed before the run (Priority: P1)

**Why this priority**: the acceptance requires the list committed by sha before the run.

**Independent Test**: The record lists the 19 residual metrics with registry name, kind, unit, why included (who names
it) and why each excluded named metric is excluded, plus the out-of-scope count; its sha256 is recorded before T6.

**Acceptance Scenarios**:

1. **Given** rev12 §8.2 and the E64 expected-mover list, **When** the list is written, **Then** it has 19 rows and
   names the 2 excluded named metrics with their covering entry.
2. **Given** the list, **Then** no row depends on any entry's result.

### User Story 2 - One planted falsifying case per residual metric (Priority: P1)

**Why this priority**: each residual metric needs a case and a pre-stated direction.

**Independent Test**: For each of the 19 metrics, the case table gives the base A, the planted edit that makes B, the
construct change by construction, the expected direction of B - A, the hand-count or oracle check, and any rev12 blind
spot touched.

**Acceptance Scenarios**:

1. **Given** a metric, **Then** its case changes only the stated construct where possible and names any other field
   that also changes.
2. **Given** a chord-map, motif-tag or plan-energy metric, **Then** its case edits the plan field the metric reads and
   says so (the metric measures plan conformance).

### User Story 3 - Scoring and report after T6 (Priority: P2)

**Why this priority**: the result per metric is the acceptance; it needs released binaries.

**Independent Test**: For each metric, the result row gives A and B values, B - A, the verdict (holds / falsified /
undefined), the binary sha256 and the fixture hashes.

**Acceptance Scenarios**:

1. **Given** a moved value in the expected direction, **Then** the verdict is "holds on this case" (never "valid").
2. **Given** no move or the opposite move, **Then** the verdict is "falsified on this case" and the row says what the
   metric missed.
3. **Given** "unknown" on either side, **Then** the verdict is "undefined" with the reason.

### Edge Cases

- A planted edit unavoidably moves another construct too (for example adding a note changes density): the row names
  the side effect; the verdict is still about the named metric.
- The released binary refuses a fixture: the fixture is fixed and re-checked before scoring; a fixture never runs
  in a form other than the one hashed in the record (a fixed fixture gets a new hash, recorded before scoring).
- A metric is undefined on the base by design (for example energy_arc_fit needs three sections): the base is built to
  meet the metric's precondition.
- A base already at the metric's bound in the expected direction (for example 1.0 when B should be higher) cannot
  show a move: every base is built so that its hand-counted value leaves room in the expected direction, stated in the
  case row.
- The registry changes after T6 (a renamed or removed metric): the row says "not in released registry"; no substitute.
- The 400 USD study's locked design names a metric not on the list: it joins only by a dated amendment before the run.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: One research record MUST hold the feature: `docs/lab/research-review-audit/rp211-metric-falsification-residue.md`.
- **FR-002**: The record MUST list the 19 residual metrics (registry name, kind, unit, named by) and the 2 excluded
  named metrics with their covering entry, and state the out-of-scope count (103) and reason.
- **FR-003**: The record MUST state the residue rule (named metrics minus registered planted directional contrasts by
  design) and that no result of any entry changed the list.
- **FR-004**: The record MUST give one case per residual metric: base A, planted edit to B, construct change, expected
  direction, independent check (hand count, construction or MG-1047 oracle), side effects and rev12 blind spot touched.
- **FR-005**: The record MUST state the scoring rule (move > 1e-9 in the expected direction = holds; otherwise
  falsified; unknown = undefined) and the result wording ("holds on this case", "falsified on this case").
- **FR-006**: The record MUST hold a result table with empty slots (A, B, B - A, verdict, binary sha256, fixture
  hashes), filled only after T6 with released binaries at 0 USD.
- **FR-007**: Fixtures MUST be new research-written MGL dev fixtures (no RC1, R6-004 or sealed material, no copied
  music), hashed in the record before scoring.
- **FR-008**: No result MUST be stated as a quality claim; every verdict is "on this case".
- **FR-009**: Outcome-blind now: no run folder, cells file, entry result (E04, E41, E64 or other), rulings-2026-12-10.md
  or holdout path (every find or grep prunes it); no build, binary, token, ctest or provider call; no edit to frozen,
  registered, product or test files; the 0-USD run waits for T6.
- **FR-010**: Engineering asks (released binary path and sha256, the analyze command, metric output fields) go to
  `specs/rp-211-metric-falsification-residue/handoff.md`; any falsified metric is handed on as a finding with evidence.
- **FR-011**: Each fixture MUST be scored at seed 1, twice, with the same released binary and command for A and B; a
  non-identical repeat makes the row "undefined: not repeatable".

### Key Entities

- **Residual metric**: registry name, kind, unit, named by, section in rev12.
- **Planted case**: metric, base A, edit, construct change, expected direction, independent check, side effects,
  blind spot.
- **Result row**: metric, A value, B value, B - A, verdict, binary sha256, fixture sha256 (A, B).

## Success Criteria *(mandatory)*

- **SC-001**: The residue list (19 metrics) and its sha256 are recorded before T6.
- **SC-002**: 19/19 residual metrics have a planted case with an expected direction before the run.
- **SC-003**: After the run, 19/19 metrics have a result row with a verdict.
- **SC-004**: 0 quality claims in the record.

## Assumptions

- The released registry at T6 still contains the 19 metrics (checked when scoring).
- A released `studio` command scores an MGL file with registry metrics offline (catalog `studio analyze`, R6-069).
- Times are EST. The research lead commits.
