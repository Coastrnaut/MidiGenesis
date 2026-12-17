# Feature Specification: Per-metric explanations (MG-3623, F16)

**Feature Branch**: `speckit/f-scoring` (implemented on main in 56aaa3513 and ef3a590f7)

**Created**: 2026-12-17

**Status**: Implemented (gated green in batch gate 20261217T051341Z, source 4e3baefae); specification written after the fact

**Input**: User description: "MG-3623 (F16) Per-metric explanations, already implemented and gated (gate 20261217T051341Z). Describe the feature as built: explain each score delta per metric term; reports name the terms that moved and by how much for every comparison (ledger acceptance)."

## Context

The MGChart programme compares a parent song against a proposed child song with two scores: the CHART score (from the
chart analysis) and the MIDI score (from the exported MIDI). Each score is a weighted mean of known metric terms. A bare
headline delta hides which terms moved, whether a known term silently became unknown, and whether one measurement was
counted in both scores. F16 (takeover plan section "F16 · Per-metric explanations", private planning file
`MidiGenesis-tmp/f01/takeover.md`, cited by path only) asks for an explanation of every comparison term by term.
Predecessor: MG-3622 (F15, independent score audit).

## Clarifications

### Session 2026-12-17

Questions resolved autonomously by the agent with documented defaults that follow the built code (owner standing rule: no blocking questions).

- Q: Does "every comparison" mean the explanation must be wired into every existing report, or that any parent-child pair can be explained? → A: Any pair of score reports handed to the explanation is explained in full; experiment rows already carry per-term values and points (MG-3626). No further wiring is in scope.
- Q: What is reported as the weakest change when no term lost points? → A: Nothing (null); the weakest change is named only when at least one moved term has a negative point change.
- Q: Does the explanation read any private song data or contact any service? → A: No. It reads only the two score reports and optional local MIDI bytes and key map passed by the caller; it makes no network connection and tests use synthetic data and one public fixture.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - See which terms moved and by how much (Priority: P1)

A reviewer compares a parent and a child score report and receives, for each side (CHART and MIDI), every weighted
term with its before and after value, its share of the score, and the score points it moved, sorted so the largest
loss comes first, plus the term with the weakest local change.

**Why this priority**: This is the ledger acceptance: reports name the terms that moved and by how much for every comparison.

**Independent Test**: Explain a synthetic comparison where two terms move in opposite directions; both terms are
named with their points and the weaker one is reported as the weakest change.

**Acceptance Scenarios**:

1. **Given** two score reports that differ in two terms, **When** the comparison is explained, **Then** exactly those
   two terms show non-zero points and the losing term is named as the weakest change.
2. **Given** two terms whose point changes cancel (the "006 tie"), **When** the comparison is explained, **Then** both
   sides are marked as a tie (within 1e-9) and both moving terms are still named.
3. **Given** an explanation, **When** it is rendered as plain lines, **Then** each side's delta, each moved term with
   its points and any refusal appear as readable lines.

---

### User Story 2 - Refuse a comparison that lost a known term (Priority: P1)

A comparison where a term known in the parent becomes unknown in the child is refused, even when every weighted term
and the coverage figure are unchanged (the "147 lost leap" case). A comparison where the child gains terms the parent
did not have is marked not comparable.

**Why this priority**: A lost term changes what is being measured; crediting such a change would compare different things.

**Independent Test**: Explain a child that loses a weight-0 known term with equal coverage; the explanation carries a
refusal naming the term and its unknown reason.

**Acceptance Scenarios**:

1. **Given** a parent where a term is known and a child where it is unknown with a reason, **When** explained,
   **Then** the side is not comparable, the term is listed as lost with its reason, and a refusal names it.
2. **Given** a child that gains a known term, **When** explained, **Then** a refusal states the gained terms are not comparable.

---

### User Story 3 - Know where each term's data comes from (Priority: P2)

The score report of the product (`suggest --json`) names the track that feeds the weighted melody terms, the melody
source used by every other melody-line metric (with its fallback kind and tracks), the reason each unknown MIDI term
is unknown, the measured counts of each known MIDI term, and marks CHART terms that are unknown.

**Why this priority**: Explanations are only trustworthy if the reader can see which material each term measured.

**Independent Test**: Run `suggest --json` on the funk fixture; the report carries the melody track and source, an
unknown reason for every unknown MIDI term and measured explanations for known ones.

**Acceptance Scenarios**:

1. **Given** a chart and its exported MIDI, **When** `suggest --json` runs, **Then** `midi.melody` names the weighted
   melody track and the melody source, `midi.unknown` gives a reason starting "unknown: " for each unknown term,
   `midi.explanations` holds measured counts for known terms, and `chart.unknown` lists non-numeric chart terms.

---

### User Story 4 - Reconcile velocity and timing changes in units (Priority: P2)

When the velocity-range term moves, the explanation converts the change into percentile units of the 0-127 velocity
span and shows the CHART points per unit, and checks the points reconcile. When raw MIDI of both sides is given, it
pairs onset shifts and reports how many notes moved, how many by one tick, how many one-tick moves left the sixteenth
grid, the syncopation weakness gained and the chart points from timing terms.

**Why this priority**: Reconciles the "four private gains" against the velocity percentile term and exposes one-tick nudges.

**Independent Test**: A one-unit velocity span change yields units 1 and +0.06056935 CHART points per unit on the funk
weights; a one-tick nudge off a beat raises its syncopation weakness from 0.25 to 0.9.

**Acceptance Scenarios**:

1. **Given** a velocity range moving from 63/127 to 64/127, **When** explained, **Then** units = 1, points per unit
   match 100*w/(127*W) and the result is reconciled within 1e-9.
2. **Given** two MIDI files with one note moved by one tick off a beat, **When** explained with raw MIDI, **Then** one
   onset moved, one by one tick, one left the grid, weakness gain 0.65.
3. **Given** two MIDI files with different note counts, **When** explained, **Then** timing reports that shifts are not paired.

### Edge Cases

- Identical reports: both sides tie, no refusals.
- Audio is never measured by this explanation; it is reported as "not measured (reported separately)".
- A term present in both CHART and MIDI scores is one measurement: the explanation lists shared terms and states they
  are not independent votes.
- When a key map is supplied, newly silent notes and notes on unprobed keys produce refusals (decision 140 hook; the
  silent-note rule itself belongs to other features).

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The comparison explanation MUST list, per side (CHART, MIDI), every term known on either side with its
  before value, after value, share on each side, delta when known on both, and points moved (100 x the change in contribution, where a term's contribution is its weight share times its value; a term unknown on one side contributes 0 there).
- **FR-002**: Terms MUST be ordered by points moved, ascending (largest loss first), and the weakest local change MUST
  be named whenever any term moved more than the floor (default 1e-9) with a negative change, even if the headline improved; otherwise the weakest change is null.
- **FR-003**: A side MUST be marked a tie when its absolute score delta is at most the floor.
- **FR-004**: A known term lost in the child MUST produce a refusal naming the side, the term and its unknown reason,
  and the side MUST be marked not comparable, independent of coverage.
- **FR-005**: Terms gained in the child MUST produce a "not comparable" refusal.
- **FR-006**: The explanation MUST state that audio is not measured and MUST list terms shared by both scores as one
  source of evidence (not independent votes).
- **FR-007**: When the velocity-range term is known on both sides, the explanation MUST give the span in 0-127 units
  before and after, the unit change, the CHART points per unit and whether the points reconcile within 1e-9.
- **FR-008**: When raw MIDI of both sides is supplied, the explanation MUST report paired onset shifts (moved, one-tick,
  maximum ticks, one-tick moves leaving the grid, weakness gained, timing-term chart points, first five shifts), or
  state that the note counts differ.
- **FR-009**: The product score report (`suggest --json`) MUST include `midi.melody` (weighted melody track, melody
  source kind, source tracks, note), `midi.unknown` (term to reason), `midi.explanations` (term to measured counts) and
  `chart.unknown` (non-numeric chart terms with a stated reason).
- **FR-010**: A plain-line rendering MUST show the melody sources, each side's delta (with "tie"), each moved or
  unknown term with points and reason, each refusal, and the velocity and timing summaries when present.
- **FR-011**: The explanation MUST NOT change any score, threshold, eligibility or the official scoring; it only reports.
- **FR-012**: The explanation MUST read only the reports, MIDI bytes and key map handed to it and MUST NOT open a network connection.

### Key Entities

- **Term explanation** (schema `mg.term.explanation/1`): sides (per-side score pair, delta, coverage pair, ordered
  term rows, lost, gained, lost reasons, comparable, weakest, tie), refusals, audio note, shared sources, melody,
  optional velocity, timing and silent-note sections.
- **Term row**: metric, before, after, share pair, delta, points, optional unknown reason, optional measured counts.
- **Score report**: the `suggest --json` output with chart and midi sides, each with score, coverage, terms, known and unknown sets.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: For 100% of explained comparisons, every term with a non-zero point change is named with its points.
- **SC-002**: The 147 lost-term case is refused with the term named while coverage is equal on both sides.
- **SC-003**: The 006 offsetting-term case is reported as a tie on both sides with both moving terms named.
- **SC-004**: One velocity percentile unit reconciles to +0.06056935 CHART points (and +0.05249344 MIDI points) on the
  funk weights within 1e-12.
- **SC-005**: The `cli.term_explanation` test passes in the Release suite and in the product gate.

## Assumptions

- The explanation is a library function over two score reports, used by the review and experiment tooling; experiment
  report rows themselves carry per-term values and points (added with MG-3626). Wiring further callers is out of scope.
- The floor of 1e-9 matches the strict-comparison tolerance of F15 (MG-3622).
- "Every comparison" means every parent-child pair of score reports handed to the explanation; it does not compute scores itself.
- Audio evidence is out of scope (reported separately by the audibility features MG-3608 and MG-3627).
- Tests use synthetic reports and MIDI plus one public fixture (`tests/fixtures/chart/funk-002.mgchart`); no private songs.
