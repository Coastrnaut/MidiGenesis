# Feature Specification: MG-3642 · Per-title headroom report under the current guards

**Feature Branch**: `feat/mg-3642-headroom`

**Created**: 2026-12-17 (revised the same day for the Codex round 6 review, before any gate)

**Status**: Draft

**Input**: Owner 2026-12-17, lead session: "Yes, start all four" (speed-to-90 features from Music, research and PM
feedback on build 4cf5b6f99). Ledger acceptance AC-1..AC-4 (`.autonomy/ledger.json`, MG-3642;
`docs/lab/engineering/backlog/plan.md`). Depends on MG-3637 (CHART v2 beside v1) and MG-3640 (E1 rule in the acceptance
verdict, rule hashes, decision-171 lane counts). Revision 2: the lead relayed the Codex round 6 review of this feature
(STEER.md d5073ddfb P1/P3 and eae4da950 P3; 20 requirements, 17 fix tasks) with two lead rulings: the mixed bound is
removed (it combined term maxima from different witnesses), and a title with no passing supplied witness is reported as
`no_passing_witness`, a heuristic search result that never retires an id, not as `infeasible`. Background: under the
current guards (RG7 register, HD1, pcset30, bass_line, legato, held ratio, E1, and the decision 140/141 audibility
receipts) Music's agents cannot tell a title's real ceiling until hours are spent; research's role-witness and ceiling
tables (private) showed many titles with no guard-passing step at all.

**Re-worded AC-3** (lead decision under the owner's standing rule; the ledger text is re-worded by the lead): a title with
no guard-passing supplied witness is reported as `no_passing_witness`, with the first unresolved guard of each witness and
the guard that most often stops them; this is heuristic (only the witnesses supplied were searched) and never retires an
id. Only a proven bound could close a route, and the report proves none (`proven_bound: none`).

## Clarifications

### Session 2026-12-17

Autonomous run: each answer is the recommended default, recorded as a reversible lead decision.

- Q: Over which weight are a term's CHART points counted when some terms are unknown on the current chart? → A: Over the
  current chart's known positive weight, exactly as the v1 composite divides; unknown terms carry no points and the
  report names them in `excluded`.
- Q: Which lanes and bars are slices, and how are they named? → A: Lanes are the dialect's lane codes that sound on the
  current chart (drum lanes included, so rhythm terms can be located); pairs are two sounding pitched lanes; bars are
  numbered from 1 over the chart's whole length. A slice kind is `not_applicable` for a term when the term is unknown on
  every slice of that kind.
- Q: What is a witness's id on the command line? → A: The witness file's name without its folder; two witnesses with the
  same file name are refused. Over MCP the caller gives each id.
- Q: Does a guard whose result is `unknown` count as unresolved? → A: Yes. A witness passes only when every guard is
  `pass`. Its first unresolved guard is the first guard, in the fixed order, that is not `pass`.
- Q: Are the lead lane and weight profile of the witnesses and O the same as the current chart's? → A: Yes. One lead
  lane option and one profile apply to O, the current chart, the parent and every witness.

### Session 2026-12-17 (revision 2, Codex round 6)

- Q: What replaces `infeasible`? → A: The status is `passing_witness`, `no_passing_witness` or `no_witness`, always with
  `status_basis: heuristic`. `proven_bound` is `none` with the reason that no bound over every authorised route
  (including decision-171 population changes) is computed.
- Q: What replaces the mixed bound? → A: Nothing: it is deleted. The only title score is the best single passing witness.
  Upper estimates appear only as conditional ceilings, each listing its assumptions, never compared with 0.90.
- Q: Which guards does a witness pass, and in which order? → A: Twelve, in this order: RG7, HD1, pcset30, bass_line,
  legato, held_ratio, E1, silent_140, length_141, terms_equal_O, stamp, acceptance. `acceptance` passes only for a
  `strict pass` verdict, or a `retained reference` whose every cause is the CHART goal or a gain cause; `pending`,
  `inconclusive`, `error` or no verdict are `unknown`.
- Q: Which E1 numbers count? → A: The report computes E1 from the chart analysis (O minus the chart's
  `melody.interval_entropy`, limit 0.2) for the current chart, the parent and each witness, and prints the signed slack
  0.2 - (O - x) (negative means over the limit). When the witness verdict has an MG-3640 `e1` block, its delta, outcome,
  registration, moving intervals and flags are carried; `e1_lead_mismatch` is flagged when the verdict's lead lane code
  differs from the report's lead lane; `e1_short_lead` is carried and never exempts.
- Q: How are the 140/141 guards judged? → A: From the verdict: `silent_140` passes only when the `silent` block is
  measured and has no new silent, unknown or unresolved notes; a new silent note fails; unknown or unresolved notes, or
  "not measured", are `unknown` (`receipt_missing`). `length_141` passes only when `lengths.below` is 0; otherwise
  `unknown` (`receipt_missing`) with the lanes.
- Q: What is `terms_equal_O`? → A: Computed by the report: the witness's set of known metric terms and its lead lane
  equal O's; otherwise `fail` with the differing terms. Every chart's known set is read from the same analysis.
- Q: Which stamp is current? → A: `128-142+RG7+HD1+E1` (accept.py after MG-3640 in blocking mode). The `stamp` guard
  passes when the verdict's `rules_stamp` equals it and `rule_hashes` is present; otherwise `unknown` (`stamp_mismatch`
  or `rule_hashes_missing`).
- Q: How is the decision-171 population described? → A: Per witness against O and against the current chart, per lane:
  notes, distinct onsets, gross added and removed notes (notes matched by onset tick and key, each matched once), the
  lead's moving-interval count, and a label: `fixed` (every lane has O's note count and onset set), `in_place` (same
  counts, some onsets moved) or `changed` (some lane count differs), with the era text `pre-171 shape`,
  `post-171 in place` or `post-171 population`. The verdict's `lane_counts` is carried when present.
- Q: Which conditional ceilings? → A: Two kinds, each with `bound_class: conditional` and its assumptions: per term
  `alone` (all other terms unchanged, guards ignored, population fixed) and the title ceiling `ceil_frozen5` (Music's
  a50 ceiling method: `melody.stepwise_ratio`, `expression.velocity_range`, `expression.microtiming`,
  `rhythm.meter_coherence` and `rhythm.syncopation` frozen at the current score, every other known weighted term at 1,
  guards ignored, population not fixed).

- Q: Which lead lane does `e1_lead_mismatch` compare? → A: The lane code (the first word of the verdict's `e1.lead`
  track name) against the lead lane the report actually measured (the given code, or the lane the analysis chose for
  `auto`); a missing verdict lead is not a mismatch.
- Q: What does `ceil_frozen5` do with a frozen term that is unknown or has no weight? → A: It is left out like any
  unknown term; the ceiling divides by the current known weight and lists only the frozen terms it used.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - See how far each CHART term can still move (Priority: P1)

A person (or an agent working for Music) has a title's original (O), its current chart, optionally its parent, and a set
of witness charts (earlier steps or experiments) with their acceptance verdicts. They ask for the headroom report. For
every scored CHART term it shows the current value, the best value one fully checked passing witness reached, and how
many CHART points are still needed to reach 90, so they can triage whether more work on the title is worth it. The report
is triage only; credit is decided by F19 acceptance, never by this report.

**Why this priority**: This is the question the report exists to answer (AC-1); it saves hours of blind search.

**Independent Test**: Run the report on a dev fixture title with witnesses (one passing, others not) and check every term
row and the title figures.

**Acceptance Scenarios**:

1. **Given** O, a current chart and one passing witness, **When** the report runs, **Then** every term with a positive
   weight has one row with its weight share, its current value and term score, the best passing witness's term score and
   id, and the CHART points that the term would add at that best value.
2. **Given** the current chart's CHART is below 90, **When** the report runs, **Then** it states the points still needed
   for 90 and, for each term, the conditional `alone` ceiling (the term score this term alone would need, all other terms
   unchanged, guards ignored) and whether it is at most 1.
3. **Given** a witness that does not pass every guard, **When** the report runs, **Then** its term values never count as
   best values and it is never the best witness.
4. **Given** a passing best witness, **When** the report runs, **Then** it states the gap from that witness to 90 in
   points, whether its raw v1 CHART is above 0.90, and its gains over O and over the parent (when given), each tested
   against 1e-9.

---

### User Story 2 - See where the missing points sit (Priority: P1)

The person wants to know which lanes, lane pairs and bars hold the missing points of each term, so a step can target them
(AC-2).

**Independent Test**: On a dev fixture whose lanes and bars differ in a known way, check that each term with missing
points names the lanes, lane pairs (for the pair term) and bars with the lowest slice scores, in a fixed order.

**Acceptance Scenarios**:

1. **Given** the current chart, **When** the report runs, **Then** each term with missing points lists up to five lanes,
   up to five lane pairs (role separation only) and up to five bars, each with the term's score measured on that slice
   alone, ranked by missing amount, plus the count of slices below full score.
2. **Given** a term that cannot be measured on a slice kind, **When** the report runs, **Then** that slice kind is
   `not_applicable` for that term.

---

### User Story 3 - Know when no supplied witness passes, and why (Priority: P1)

The person gives witnesses for a title, but none passes every guard. The report says `no_passing_witness`, states that
this is heuristic, names each witness's first unresolved guard with the numbers behind it, and the guard that stops the
most witnesses (re-worded AC-3).

**Why this priority**: Research found many titles with no passing step; the person needs to see which guard and by how
much, without the report pretending the title is proven impossible.

**Independent Test**: Run the report with witnesses that each fail or cannot prove a guard; check the status, the
heuristic basis, `proven_bound: none`, each witness's first unresolved guard, and the guard counts.

**Acceptance Scenarios**:

1. **Given** witnesses that all have an unresolved guard, **When** the report runs, **Then** the status is
   `no_passing_witness`, `status_basis` is `heuristic`, `top_unresolved_guard` names the guard with the most failing or
   unknown witnesses (ties by the fixed order), and every guard's count is listed.
2. **Given** at least one passing witness, **When** the report runs, **Then** the status is `passing_witness`.
3. **Given** no witness at all, **When** the report runs, **Then** the status is `no_witness` and the term rows still show
   current values and the points needed.
4. **Given** a witness without a verdict, a verdict whose final source hash differs from the witness text, or a
   `pending`, `inconclusive` or `error` verdict, **When** the report runs, **Then** that witness does not pass and the
   guards it could not prove are `unknown` with the reason named.
5. **Given** any input, **When** the report runs, **Then** it has no `infeasible` status and no mixed bound, and
   `proven_bound` is `none`.

---

### User Story 4 - See the guard numbers, not just pass or fail (Priority: P1)

For each witness the person sees how close each guard is: E1 slack (signed), the RG7 envelope and median shift per lane,
the decision-154 numbers (same-interval share, new pitch classes, bass changes, legato stretch, held ratio), the 140/141
receipt state and the decision-171 population change.

**Independent Test**: On planted witnesses with known verdict numbers and known edits, check each number and its slack.

**Acceptance Scenarios**:

1. **Given** a witness whose lead entropy drops 0.3 below O, **When** the report runs, **Then** its E1 slack is -0.1 and
   E1 fails; a witness whose entropy rises has a positive slack above 0.2.
2. **Given** a verdict with RG7 lane numbers, **When** the report runs, **Then** each lane shows O's min, max, envelope
   (min - 7, max + 7), O's median, the chart's median, the shift, the median slack (7 - |shift|) and the notes out of the
   envelope over the total.
3. **Given** a witness that added notes to one lane, **When** the report runs, **Then** its population label is
   `changed`, era `post-171 population`, with the added count on that lane.
4. **Given** a verdict whose stamp is older than the current stamp, **When** the report runs, **Then** the `stamp` guard
   is `unknown` with `stamp_mismatch`.

---

### User Story 5 - Same answer from the command line and from MCP (Priority: P2)

An agent calls the MCP tool with inline texts; a person runs the studio command with files. Both give the same report
byte for byte for the same inputs (MG-3634 parity).

**Acceptance Scenarios**:

1. **Given** the same O, current chart, parent, witnesses and verdicts, **When** the command and the tool run, **Then**
   their reports are identical.
2. **Given** a verdict file that matches no witness, **When** the command runs, **Then** it is refused with a named usage
   error and nothing is reported.

### Edge Cases

- The current chart already reaches 90: points needed is 0 and every term's `alone` value equals its current score.
- A term is unknown on the current chart: its row says unknown; it carries no points and is not counted as zero.
- A term unknown on every passing witness: its best value is `none`.
- E1 cannot be measured on O or a chart: E1 is `unknown` (`entropy_unknown`) and its slack is `unknown`.
- A verdict lists missing lanes (`missing_lanes` with O-only or chart-only lanes) in the register, harmony or legato
  section: the guards of that section that do not already fail are `unknown` (`lanes_missing`).
- Witness ids repeat or witness count exceeds the limit (32): refused.
- No weighted term is known on the current chart: CHART and needed points are `unknown` (FR-015).
- A verdict file matches no witness, or two match the same witness: refused (FR-016).
- O, the current chart, the parent or a witness is not a readable chart of the named dialect: refused with the chart
  analysis error code.
- A verdict produced with report-only switches: the report judges guards by the recorded lanes and codes, not by the
  verdict's blocking flags, and its stamp differs, so `stamp` is `unknown`.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The report MUST take O, the current chart, an optional parent chart, the dialect, an explicit weight
  profile, an optional lead lane, and zero to 32 witness charts each with an optional acceptance verdict
  (`mg.accept.verdict/1`).
- **FR-002**: For each term with a positive weight in the profile, the report MUST give: the weight share, the current
  raw value and term score (after the profile's target rule) or `unknown`, the current points (term score times weight
  over the current known weight, times 100), the best term score among passing witnesses with that witness's id (or
  `none`), the points that best value would add over current, and the points still missing to a full term.
- **FR-003**: The report MUST give title-level values: the current CHART (v1, official), O's CHART, the parent's CHART
  when given, points needed for 90 (zero when already above), and the best passing witness (highest v1 CHART among
  passing witnesses, ties by input order) with its CHART, `raw_v1_above_0_90` (strictly above 0.90),
  `gap_from_best_points` (max(0, 90 - 100 x CHART)), `gain_vs_O` and `gain_vs_parent` (CHART differences, parent
  `unknown` when not given) and whether each is above 1e-9. The report MUST NOT combine term values from different
  witnesses into any score.
- **FR-004**: For each witness the report MUST give its id, SHA-256 of its text, CHART, CHART v2, verdict string and
  rules stamp (or `none`), the twelve guards in the fixed order as `pass`, `fail` (with lanes or terms) or `unknown`
  (with a reason), `passing` (every guard `pass`), and `first_unresolved_guard` (or `none`).
- **FR-005**: The verdict guards MUST be read from the verdict's recorded lanes, never from blocking flags: RG7 fails
  when `register.flagged` is non-empty; HD1, pcset30 and bass_line when `harmony_drift.rules.<name>.lanes` is non-empty;
  legato and held_ratio when `legato.rules.<name>.lanes` is non-empty. A missing section is `unknown`
  (`section_missing`); a section with missing lanes makes its non-failing guards `unknown` (`lanes_missing`).
- **FR-006**: E1 MUST be computed by the report against O for the current chart, the parent and each witness: `slack` =
  0.2 - (O - x) on `melody.interval_entropy`, signed; it fails when slack is below 0 and is `unknown` when either value
  is unknown. When the verdict has an `e1` block, its `delta`, `outcome`, `blocking_mode`, `registration` status,
  `moving_intervals`, `flags` and `lead` MUST be carried; `e1_lead_mismatch` is added to the flags when the verdict's lead
  lane code differs from the report's lead lane, and `e1_short_lead` never exempts.
- **FR-007**: A verdict MUST be bound to its witness by `hashes.final.source`, the SHA-256 of the witness text; a
  mismatch, a missing hash or an `error` verdict makes every verdict-read guard `unknown` with the reason.
- **FR-008**: The title status MUST be `passing_witness`, `no_passing_witness` or `no_witness`, with `status_basis:
  heuristic` (only the supplied witnesses are searched; never retires an id), `blocked_by` (per guard, the witnesses for
  which it is not `pass`) and `top_unresolved_guard` (most witnesses, ties by fixed order; `none` when a witness passes or
  no witness is given). `proven_bound` MUST be `none` with its reason.
- **FR-009**: For each term with missing points on the current chart, the report MUST list slice diagnostics: lanes,
  lane pairs (role separation only) and bars, at most five of each, ranked by missing amount (one minus slice score,
  times the slice's note count), ties kept in lane or bar order, with the count of slices below full score; a slice kind
  the term cannot be measured on is `not_applicable`.
- **FR-010**: CHART v2 (MG-3637) MUST be reported beside v1 for the current chart and each witness, with
  `chart_v2_assumptions` stating it is measured on the frozen no-CHORDS contract, is not extended to changed contracts,
  and that v1 is official; every headroom figure uses v1.
- **FR-011**: The report MUST be read-only and MUST state `use: "triage only; F19 decides credit"`: it never changes a
  chart, a score, a verdict or any record, and the command writes no file.
- **FR-012**: The studio command and the MCP tool MUST return the same report for the same inputs; the command takes
  files (the parent with `--parent`), the tool takes the chart texts and each verdict's JSON text inline (MCP inputs are closed objects). The command matches verdict files
  to witnesses by the hash.
- **FR-013**: Refusals MUST be named: missing weights or dialect, an unreadable chart, more than 32 witnesses, a repeated
  witness id, an unmatched or unreadable verdict, a holdout path (command).
- **FR-014**: The same inputs MUST give the same report byte for byte; dev fixtures pin its SHA-256.
- **FR-015**: When the current chart has no known weighted term, its CHART, needed points, every term's points and
  `alone` values MUST be `unknown`; a witness whose CHART is unknown MUST NOT be the best witness.
- **FR-016**: The command MUST refuse (usage error) a verdict file that matches no witness, two verdict files that match
  the same witness, and a verdict file over 3 MiB or not a JSON object.
- **FR-017**: Limits: each chart text at most 262,144 bytes, at most 32 witnesses, witness ids 1 to 80 characters. The
  report's `lead_lane` is the given lane code, or `auto` when none was given.
- **FR-018**: The RG7 guard row MUST carry, per lane in the verdict's register section: `o_min`, `o_max`, the envelope
  [`o_min` - margin, `o_max` + margin] (margin from the verdict rule, 7 when absent), `o_median`, `cand_median`,
  `shift`, `median_slack` (the rule's maximum median shift, 7 when absent, minus |shift|), `out` and `total`.
- **FR-019**: The decision-154 guard rows MUST carry per lane: HD1 `same_interval`, `same_interval_share` and slack to
  0.5; pcset30 `new_pc`, `new_pc_share` and slack to 0.30; bass_line `lowest` and `changed`; legato `longer_than_o` and
  `largest_stretch`; held_ratio `ratio` and slack to 1.25 (limits read from the verdict rule when present).
- **FR-020**: `silent_140` and `length_141` MUST be guards read from the verdict as in the clarifications; a `pending`
  verdict never passes.
- **FR-021**: `terms_equal_O` MUST be computed by the report (known metric terms and lead lane equal O's); `stamp` passes
  only for `128-142+RG7+HD1+E1` with `rule_hashes` present; `acceptance` passes only for `strict pass` or a
  `retained reference` whose every cause starts with `CHART ` or `gain against `.
- **FR-022**: For each witness and for the current chart the report MUST give the decision-171 population against O
  (and, for witnesses, against the current chart): per lane notes, distinct onsets, added and removed notes, the lead's
  moving-interval count, the population label and era, and the verdict's `lane_counts` when present.
- **FR-023**: The report MUST give `ceilings`: per term `alone` (in the term row) and the title ceiling `ceil_frozen5`,
  each with `bound_class: conditional`, its assumptions (frozen terms, population fixed or not, timing fixed or not,
  guards ignored) and its value; ceilings are never compared with 0.90 and never shown as a score.

### Key Entities

- **Title inputs**: O, current chart, optional parent, dialect, weight profile, lead lane.
- **Witness**: an id, a chart text, an optional acceptance verdict; derived: CHART, twelve guard results with numbers,
  passing flag, first unresolved guard, population.
- **Term row**: one weighted CHART term with current, best passing value, points and its `alone` conditional ceiling.
- **Slice diagnostic**: a lane, lane pair or bar with the term's score measured on it alone.
- **Conditional ceiling**: a value with `bound_class: conditional` and its listed assumptions.
- **Headroom report** (`mg.chart.headroom/1`): title block, status, terms, ceilings, witnesses.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: On the dev fixtures, every weighted term has exactly one row, and the title's points needed equals 90
  minus the current CHART in points (or zero).
- **SC-002**: On the dev fixtures, every term with missing points names at least one lane or bar (or not applicable for
  each slice kind), and role separation names lane pairs.
- **SC-003**: Planted witnesses each failing or unable to prove a guard (RG7, E1, pending receipts, inconclusive term
  set, old stamp) give `no_passing_witness` with the planted first unresolved guard per witness in 100% of runs; no
  output contains `infeasible` or a mixed bound.
- **SC-004**: Running the report twice on the same inputs gives byte-identical output whose SHA-256 is pinned by the
  tests; the input files are unchanged after the run.
- **SC-005**: The command and the tool give identical reports on the fixtures.
- **SC-006**: One title with eight witnesses reports in under 30 seconds on the development machine.
- **SC-007**: E1 slack has the right sign on planted drops and rises, and the RG7, decision-154 and decision-171 numbers
  equal the planted values.

## Assumptions

- Witness verdicts come from `scripts/experiments/review/accept.py` (`mg.accept.verdict/1`) run by the person; the report
  does not run accept.py, read MIDI files, or call any provider. No new Python is added.
- O is not itself a witness: counting it would make every title pass. The current chart counts as a witness only when
  also given as one.
- "Gain needed for 90" uses the official v1 CHART with the strict acceptance threshold (above 0.90); points are CHART
  times 100.
- Slice diagnostics are measured on the current chart only; they locate weak spots and are not a decomposition of the
  composite.
- The decision 140/141 rules are judged from the verdict's recorded receipt state; the report never measures audibility.
- The population counts are measured on the chart notes (onset tick and key); they are reports, never guards.
- MG-3641 (batch scorer) is separate; this report does not depend on it.
