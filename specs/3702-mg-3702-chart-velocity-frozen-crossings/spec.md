# Feature Specification: CHART crossings read with velocity_range held at O (official reading)

**Feature Branch**: `feat/mg-3702-velocity-frozen-crossings` (spec folder `specs/3702-mg-3702-chart-velocity-frozen-crossings`)

**Created**: 2026-12-18

**Status**: Draft

**Input**: MG-3702, owner decision 242 (research session, relayed by the PM on 2026-12-18): "yes, give the loudness spread no credit". It follows decision 233. Research's exact rule was relayed by the lead on 2026-12-18 and is written out in FR-001..FR-008 below.

## Background

A CHART crossing is a step whose CHART score is above the 0.90 goal and which passes every binding guard. Research
found that the velocity_range term (expression.velocity_range, the p5..p95 loudness spread over 127) can carry a step
over the goal through loudness widening alone. The owner decided that this spread gets no credit. The official reading
holds the term at the title's original (O) value whenever the step widened it. Two older readings stay visible but are
labelled record-only:

- the decision 184 reading (the raw CHART, under which the eight grandfathered strict steps were credited);
- the 0.5-point cap reading.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - The acceptance verdict uses the official reading (Priority: P1)

A reviewer runs the independent acceptance on a proposed step. The verdict compares the official CHART (velocity_range
held at O when widened) with the 0.90 goal. It prints the official value, the raw value, O's velocity_range, the term
weight and O's scorer sha256 side by side.

**Why this priority**: This is the owner's decision. Without it, a loudness-only widening can still be credited as a
crossing.

**Independent Test**: Plant a synthetic pair that differs from O only in velocities, so that its velocity_range is wider
than O's. Its official CHART equals the CHART it would have with O's spread, so the widening cannot change the
official crossing verdict.

**Acceptance Scenarios**:

1. **Given** a step whose velocity_range is wider than O's, **When** acceptance runs, **Then** the official CHART is the
   raw CHART minus w times (vr_step minus vr_O), and the goal cause and the witness goal margin use that value.
2. **Given** a step whose velocity_range equals O's, **When** acceptance runs, **Then** the official CHART equals the raw
   CHART exactly.
3. **Given** a step whose velocity_range is narrower than O's, **When** acceptance runs, **Then** the official CHART
   equals the raw CHART exactly: the narrowing keeps its loss and gets no credit back.
4. **Given** a velocity-only edit of a step, **When** both the step and the edit are accepted against the same O,
   **Then** the official verdict (crossing or not) is the same for both. A widened edit's official CHART is never
   above the CHART the step would have at O's spread.

---

### User Story 2 - Record-only readings stay visible and labelled (Priority: P2)

A reviewer comparing with earlier decisions sees two extra lines beside the official reading, each labelled
"record-only":

- **Decision 184 reading:** the raw CHART and whether it is above the goal, with the step flagged when it is one of
  the eight grandfathered strict steps.
- **cap05 reading:** the raw CHART minus any velocity_range credit above 0.5 points.

**Why this priority**: These readings keep earlier counts reproducible without letting them decide anything.

**Independent Test**: On the planted widened pair, both record-only lines are printed with their labels. Changing
their inputs never changes the verdict.

**Acceptance Scenarios**:

1. **Given** any acceptance on a profile with the term, **When** the verdict is printed, **Then** it carries the
   official reading and both record-only readings, each labelled, with their own above-goal flags.
2. **Given** a grandfathered step id (one of the eight), **When** the decision 184 line is printed, **Then** it reads
   "grandfathered (decision 184)". The official reading is still applied to that step.

---

### User Story 3 - Profiles without the term (Priority: P2)

On a profile whose CHART has no velocity_range term (for example industrial-v2), the official CHART equals the raw
CHART. The verdict reads "velocity_range absent", and there is no error.

**Why this priority**: Industrial acceptance must keep working unchanged.

**Independent Test**: Give a synthetic scorer document without the term. The official value equals the raw value and
the status reads "velocity_range absent".

**Acceptance Scenarios**:

1. **Given** a CHART without the term on the step or on O, **When** acceptance runs, **Then** the official CHART is the
   raw CHART, the status reads "velocity_range absent", and the cap05 reading equals the raw CHART.

---

### User Story 4 - Batch acceptance and experiment rows carry the official reading (Priority: P3)

A batch acceptance (several candidates against one O) and the experiment runner's acceptance rows report each
candidate's official reading. The strict verdict of every scored batch candidate uses the official reading, because
it comes from the same verdict code.

**Independent Test**: A batch with a planted widened candidate gives that candidate's strict verdict from the official
reading. Its row carries the official block.

**Acceptance Scenarios**:

1. **Given** a batch run, **When** a candidate is scored, **Then** its row carries the official reading and its strict
   section is the one-contract verdict for {final: candidate, parent: O, original: O}.

### Edge Cases

- The step and O differ in the term's presence. The known term sets then differ, so the verdict is already
  "inconclusive". The official reading reports "velocity_range absent" and equals the raw CHART.
- O cannot be scored (the scorer refuses it: a range-gate failure, a parse failure). The title's verdict is
  "inconclusive" with the official status "not computed (O not scorable: <reason>)", never an official crossing and
  never "error"; a --batch on that O finishes (exit 0) with every row saying so, so a run over many titles carries
  on. No cached O is ever used.
- The official CHART is exactly 0.90. It is not a crossing: the goal comparison stays strictly above, unrounded.
- The step's and O's term weights differ (more than 1e-12). Both come from the same --weights profile, so this means
  a scorer fault: the verdict is "error", and no weight is chosen.
- The weight is missing from the scorer's term record. This is treated as the term being absent (no guessed weight).

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001 (term)**: Only expression.velocity_range is held. No other term changes.
- **FR-002 (formula)**: vr_eff = min(vr_step, vr_O) and chart_official = chart_step - w * (vr_step - vr_eff), on the
  0..1 score scale (in points: chart*100 - w*(vr_step - vr_eff)*100).
  - w is the term's weight as the scorer reports it in its CHART terms (funk v1: 1/13).
  - The reading is one-sided: widening gets no credit, and narrowing keeps its loss. The "min" is research's
    reversible default.
- **FR-003 (O)**: O is the title's registered parent O in the registered parent list (parents.json, its v2), never
  the immediate parent and not the 400 original.
  - O is scored in the same invocation as the step, with the same binary, dialect, weights and lead.
  - No O score is read from a cache made by another build.
  - When the registered parent list is given, the contract's original must be the title's registered pair (same id,
    same source and MIDI sha256), else the verdict is "error".
  - Without the list O is not checked: the official status reads "not computed (O not checked)", the official CHART
    is not given, and the run can never be an official crossing (research's acceptance condition 2). The experiment
    runner passes the plan's pinned `parents` file.
  - The verdict prints O's scorer sha256 and the registered-parent check beside the official reading.
- **FR-004 (absent term)**: When the step's or O's CHART has no velocity_range term (or no weight for it),
  chart_official = chart_step and the reading's status is "velocity_range absent". There is no error.
- **FR-005 (guards)**: The binding guards are unchanged: RG7, HD1, pcset30, bass_line, legato, held_ratio, length,
  silent-note, E1, the gains and the terms check.
  - An official crossing is a strict pass in which every binding guard passes and chart_official is above the 0.90
    goal, unrounded.
  - The reading changes only the composite compared with the goal (the goal cause and the witness goal margin). The
    gain records keep comparing raw scores.
- **FR-006 (record-only)**: Beside the official reading, the verdict prints two lines, each labelled "record-only". They
  never affect a verdict.
  - decision_184: the raw CHART, whether it is above the goal, and the flag "grandfathered (decision 184)" for the
    eight strict steps.
  - cap05: chart_step - max(0, w * (vr_step - vr_O) - 0.005), that is 0.5 points, with its above-goal flag.
- **FR-007a (rule record)**: Whenever an official block is written (verdict, batch row, runner row), the VRO_242
  rule_hashes row is written with it, in the verdict, its witness and the runner's top-level rules (research's
  acceptance condition 1).
- **FR-007 (every output)**: The official reading and the labelled record-only lines appear in every output that
  reports a crossing verdict:
  - the single-contract verdict;
  - each scored batch row and its strict section;
  - the witness goal margin;
  - the rule_hashes record, which gains the rule "VRO_242" (enabled, blocking) with the sha256 of the helper's source,
    so a replay shows the official reading ran;
  - the experiment runner's acceptance row, which carries the official reading next to the verdict and the stamp.
- **FR-008 (unchanged scores)**: The scores block and every other existing score value stay byte-identical. This
  covers the product's suggest and score-batch output, which this feature does not change. Only new keys are added.
  For a step that does not widen the term, or whose profile lacks it, the verdict outcome and causes are unchanged.
- **FR-009 (tests)**: Synthetic planted tests cover four cases, using fixture or synthetic inputs only and no private
  charts:
  - a widened step, where a velocity-only edit cannot flip the official verdict;
  - step == O (official = chart);
  - a narrowed step (official = chart);
  - a profile without the term.
- **FR-010 (real-case check)**: The real case is checked locally, outside the repository, against research's
  Music-derived velterm data (scores.json sha256 0a420b4c..., scorer sha256 57375d3d...).
  - Expected: 0 of 13 official crossings and 5 cap05 crossings (076-s008, 103-s006, 137-s025, 169-s004, 163-s008).
  - Values match scores.json to 1e-6.
  - Only the data hash and the counts are committed; no chart or per-title score is copied into the repository.

### Key Entities

- **Official reading**: official CHART, raw CHART, vr_step, vr_O, vr_eff, w, held (true when the step widened the term),
  status ("held at O", "not widened" or "velocity_range absent"), O's scorer sha256, above-goal flag.
- **Record-only reading**: name (decision_184 or cap05), value, above-goal flag, label "record-only". decision_184 also
  carries its grandfathered flag.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: In the planted widened case, the official verdict is identical for the step and for every velocity-only
  widening of it (0 flips).
- **SC-002**: In the planted equal and narrowed cases, official CHART equals raw CHART exactly (difference 0).
- **SC-003**: On a profile without the term, 100% of verdicts read "velocity_range absent" with official = raw, and 0
  errors are caused by the missing term.
- **SC-004**: The existing acceptance tests pass with the score values unchanged and the rules stamp unchanged. The
  only output changes are the new keys and the VRO_242 rule_hashes row.
- **SC-005**: The local real-case check reproduces 0 of 13 official crossings and 5 cap05 crossings, matching research's
  scores to 1e-6.

## Clarifications

### Session 2026-12-18

- Q: Which term, which formula, which O? → A: Research's rule as relayed by the lead (FR-001..FR-004, FR-006). "min" is
  research's reversible default.
- Q: Is O the 400 original or the registered parent? → A: Research corrected item 3 (relayed by the lead, 2026-12-18):
  O is the title's registered parent O in parents.json (its v2), scored with the same binary and flags. The velterm
  data and the 0/13 already used v2, so the expected numbers are unchanged. accept.py checks it with --parents.
- Q: (Research ruled to keep the strict ">", 2026-12-18.) Research wrote "chart_official >= 90.0". The acceptance goal today is strictly above 0.90, and a score equal to
  the goal fails. Which comparator applies? → A: The existing strictly-above comparator. Research's item 5 says the
  reading changes only the composite compared with 90, so the comparator stays as it is. The two differ only at
  exact equality. This is a reversible lead decision, reported to the lead.
- Q: Does the rules stamp change? → A: No. The stamp string is compared exactly by the product (chart headroom's
  expected stamp, the experiment controller's default and factory binding-check), so a new suffix would need product
  C++ changes outside this feature. Instead the verdict's rule_hashes gains the rule VRO_242, and each verdict carries
  the official block, which tells verdicts under this rule apart from older ones. Adding "+VRO" to the stamp, with the
  product's expected stamp updated, is left to a follow-up id if the owner wants it. This is a reversible lead decision.
- Q: Does a grandfathered strict step keep its crossing under the official reading? → A: No. The official reading applies to every step, so the verdict follows the official value; the decision 184 line keeps its credit visible as record-only. Revoking or keeping past credit in Music's records is outside this tool.
- Q: What happens without the registered parent list? → A: Research's acceptance conditions (relayed by the lead,
  2026-12-18), with the strict ">" kept: (1) the VRO_242 row is always written with an official block; (2) without
  --parents the official status is "not computed (O not checked)", the goal cause reads "CHART official reading not
  computed (O not checked: give --parents)", and the run can never be an official crossing.
- Q: (Lead, 2026-12-18, funk v4, decision 243: O = v1, and 35 of the 200 v1 originals have no CHART: 31 range-gate
  and 4 parse failures.) Does the registered parent list's extra fields matter, and what does a title with an
  unscorable O get? → A: The list is read by id, source_sha256 and midi_sha256 only; other fields (o_kind,
  o_velocity_range, v1_original_midi_sha256 and so on) are ignored. A title whose O the scorer refuses gets the
  "inconclusive" verdict with official status "not computed (O not scorable: <reason>)" (reason: the hard-gate codes,
  or the scorer's first line), cause "O not scorable: <reason>", the final's raw CHART when readable and the VRO_242
  row; it never counts as an official crossing, and a --batch on it completes instead of failing.
- Q: Are the printed values rounded? → A: No. Every value in the official and record-only readings is the unrounded double (JSON number), as the scores block prints them; only the human cause text uses %.15f like the existing goal cause.
- Q: Where is O taken from in batch mode? → A: From the batch's pinned original, the same O that every candidate is
  judged against.

## Assumptions

- The scorer's CHART is linear in each term's contribution (contribution = weight * value). This holds for the funk
  v1 profile the real-case check uses, so holding the term means subtracting w * (vr_step - vr_eff).
- MG-3691 (post-edit labels) is not on main yet. Its guards are untouched by this feature and compose with it
  unchanged.
- The product's own CHART scoring and suggest output stay as they are. The official reading is an acceptance reading.
