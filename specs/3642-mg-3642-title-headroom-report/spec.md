# Feature Specification: MG-3642 · Per-title headroom report under the current guards

**Feature Branch**: `feat/mg-3642-headroom`

**Created**: 2026-12-17

**Status**: Draft

**Input**: Owner 2026-12-17, lead session: "Yes, start all four" (speed-to-90 features from Music, research and PM
feedback on build 4cf5b6f99). Ledger acceptance AC-1..AC-4 (`.autonomy/ledger.json`, MG-3642;
`docs/lab/engineering/backlog/plan.md`). Depends on MG-3637 (CHART v2 beside v1). Background: under the current guards
(RG7 register, HD1, pcset30, bass_line, legato, held ratio and the E1 limit of 0.2 on the normalised lead interval
entropy) Music's agents cannot tell a title's real ceiling until hours are spent; research's role-witness and ceiling
tables (private) showed many titles with no guard-passing step at all.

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
- Q: Does a guard whose result is `unknown` count as blocking for the title? → A: Yes. A witness is guard-passing only
  when every guard is `pass`; in the infeasible summary each guard counts the witnesses it failed or could not prove,
  and the blocking guard is the one with the highest count, ties broken by the fixed order RG7, HD1, pcset30, bass_line,
  legato, held_ratio, E1.
- Q: Are the lead lane and weight profile of the witnesses and O the same as the current chart's? → A: Yes. One lead
  lane option and one profile apply to O, the current chart and every witness, so term values compare like with like.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - See how far each CHART term can still move (Priority: P1)

A person (or an agent working for Music) has a title's original (O), its current chart and a set of witness charts
(earlier steps or experiments) with their acceptance verdicts. They ask for the headroom report. For every scored CHART
term it shows the current value, the best value any guard-passing witness reached, and how many CHART points are still
needed to reach 90, so they can decide whether more work on the title is worth it.

**Why this priority**: This is the question the report exists to answer (AC-1); it saves hours of blind search.

**Independent Test**: Run the report on a dev fixture title with two witnesses (one guard-passing, one not) and check
every term row: current value, best guard-passing value with the witness named, and the points still needed.

**Acceptance Scenarios**:

1. **Given** O, a current chart and one guard-passing witness, **When** the report runs, **Then** every term with a
   positive weight in the named profile has one row with its weight share, its current value and term score, the best
   guard-passing witness's term score and that witness's id, and the CHART points that the term would add at that best
   value.
2. **Given** the current chart's CHART is below 90, **When** the report runs, **Then** it states the points still needed
   for 90 for the title and, for each term, the term score that term alone would need (all other terms unchanged) and
   whether that is reachable (at most 1).
3. **Given** a witness that does not pass every guard, **When** the report runs, **Then** its term values never count as
   "best guard-passing" values.

---

### User Story 2 - See where the missing points sit (Priority: P1)

The person wants to know which lanes, lane pairs and bars hold the missing points of each term, so a step can target
them (AC-2).

**Why this priority**: Without a location the headroom number alone does not tell an agent what to edit.

**Independent Test**: On a dev fixture whose lanes and bars differ in a known way, check that each term with missing
points names the lanes, lane pairs (for the pair term) and bars with the lowest slice scores, in a fixed order.

**Acceptance Scenarios**:

1. **Given** the current chart, **When** the report runs, **Then** each term with missing points lists up to five lanes,
   up to five lane pairs (role separation only) and up to five bars, each with the term's score measured on that slice
   alone, ranked by missing amount, plus the count of slices below full score.
2. **Given** a term that cannot be measured on a slice kind (for example a long-form term on one bar), **When** the
   report runs, **Then** that slice kind is reported as not applicable for that term rather than guessed.

---

### User Story 3 - Know when a title is infeasible under the guards (Priority: P1)

The person gives witnesses for a title, but none of them passes every guard. The report says the title is infeasible
under the current guards and names the blocking guard (AC-3).

**Why this priority**: Research found many titles with no feasible witness; spending more hours on them is waste unless
someone changes approach.

**Independent Test**: Run the report with two witnesses that each fail a guard; check the title status is infeasible,
the blocking guard is named, and each witness lists its failing guards.

**Acceptance Scenarios**:

1. **Given** witnesses that all fail at least one guard, **When** the report runs, **Then** the status is `infeasible`,
   `blocking_guard` names the guard that blocks the most witnesses (ties broken by the fixed guard order), and every
   guard's count of blocked witnesses is listed.
2. **Given** at least one guard-passing witness, **When** the report runs, **Then** the status is `feasible`.
3. **Given** no witness at all, **When** the report runs, **Then** the status is `no_witness` and the term rows still
   show current values and the points needed, with no best witness value.
4. **Given** a witness without a verdict, or with a verdict whose recorded final source hash differs from the witness
   text, or an `error` verdict, **When** the report runs, **Then** that witness is not guard-passing and the guards it
   could not prove are `unknown` with the reason named.

---

### User Story 4 - Same answer from the command line and from MCP (Priority: P2)

An agent calls the MCP tool with inline texts; a person runs the studio command with files. Both give the same report
byte for byte for the same inputs (MG-3634 parity).

**Why this priority**: Agents and people must see the same numbers; parity is a standing rule for chart commands.

**Independent Test**: Run both surfaces on the same fixture inputs and compare the reports.

**Acceptance Scenarios**:

1. **Given** the same O, current chart, witnesses and verdicts, **When** the command and the tool run, **Then** their
   reports are identical.
2. **Given** a verdict file that matches no witness, **When** the command runs, **Then** it is refused with a named usage
   error and nothing is reported.

### Edge Cases

- The current chart already reaches 90: points needed is 0 and every term's "alone needed" equals its current score.
- A term is unknown on the current chart: its row says unknown; it carries no points and is not counted as zero.
- A term unknown on every guard-passing witness: its best value is `none`.
- E1 cannot be measured (lead interval entropy unknown on O or the witness): E1 is `unknown`, so the witness is not
  guard-passing.
- Witness ids repeat or witness count exceeds the limit (32): refused.
- No weighted term is known on the current chart: CHART and needed points are `unknown` (FR-015).
- A verdict file matches no witness, or two match the same witness: refused (FR-016).
- O, current or a witness is not a readable chart of the named dialect: refused with the chart analysis error code.
- A verdict produced with report-only switches: the report judges the guards by the recorded lanes and codes, not by
  the verdict's blocking flags, so every current guard still counts.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The report MUST take O, the current chart, the dialect, an explicit weight profile, an optional lead lane,
  and zero to 32 witness charts each with an optional acceptance verdict (`mg.accept.verdict/1`).
- **FR-002**: For each term with a positive weight in the profile, the report MUST give: the weight share, the current
  raw value and term score (after the profile's target rule) or `unknown`, the current points (term score times weight
  over the known weight, times 100), the best term score among guard-passing witnesses with that witness's id (or
  `none`), the points that best value would add over current, the points still missing to a full term, and the term
  score this term alone would need for the title to reach 90 with whether that is reachable.
- **FR-003**: The report MUST give title-level values: current CHART (v1, official), points needed for 90 (zero when
  already at or above), the best guard-passing witness's CHART and id, whether that witness is above 0.90, and a mixed
  bound (every term at its best guard-passing value at once), labelled as a bound, not a reproduced score.
- **FR-004**: For each witness the report MUST give its id, the SHA-256 of its text, its CHART, its CHART v2 composite,
  its verdict string and rules stamp when present, each of the seven guards (RG7, HD1, pcset30, bass_line, legato,
  held_ratio, E1) as `pass`, `fail` with the lanes named, or `unknown` with a reason, and whether it is guard-passing
  (every guard `pass`).
- **FR-005**: The six verdict guards MUST be read from the verdict's recorded lanes: RG7 fails when `register.flagged`
  is non-empty; HD1, pcset30 and bass_line fail when `harmony_drift.rules.<name>.lanes` is non-empty; legato and
  held_ratio fail when `legato.rules.<name>.lanes` is non-empty. A missing section is `unknown`.
- **FR-006**: E1 MUST be computed by the report: it fails when O's `melody.interval_entropy` minus the witness's is more
  than 0.2, passes otherwise, and is `unknown` when either value is unknown.
- **FR-007**: A verdict MUST be bound to its witness by `hashes.final.source`, the SHA-256 of the witness text; a
  mismatch, a missing hash or an `error` verdict makes all six verdict guards `unknown` with the reason.
- **FR-008**: The title status MUST be `feasible`, `infeasible` or `no_witness`; when infeasible the report MUST name
  `blocking_guard` and give, per guard, how many witnesses it blocks (fail or unknown).
- **FR-009**: For each term with missing points on the current chart, the report MUST list slice diagnostics: lanes (the
  term measured on one sounding lane), lane pairs (role separation only, the term on two pitched lanes) and bars (the
  term on one bar), at most five of each, ranked by missing amount (one minus slice score, times the slice's note count),
  ties kept in lane or bar order, with the count of slices below full score; a slice kind that the term cannot be
  measured on is `not_applicable`.
- **FR-010**: The CHART v2 composite (MG-3637) MUST be reported beside v1 for the current chart and each witness; v1
  stays the basis of every headroom figure.
- **FR-011**: The report MUST be read-only: it never changes a chart, a score, a verdict or any record, and the command
  writes no file.
- **FR-012**: The studio command and the MCP tool MUST return the same report for the same inputs; the command takes
  files, the tool takes texts and verdict objects inline. The command matches verdict files to witnesses by the hash;
  a verdict that matches no witness is refused.
- **FR-013**: Refusals MUST be named: missing weights or dialect, an unreadable chart, more than 32 witnesses, a repeated
  witness id, an unmatched or unreadable verdict, a holdout path (command).
- **FR-014**: The same inputs MUST give the same report byte for byte; dev fixtures pin its SHA-256.
- **FR-015**: When the current chart has no known weighted term, its CHART, `needed_points`, every term's points and
  alone-needed values MUST be `unknown`; a witness whose CHART is unknown MUST NOT be the best witness, and its unknown
  terms never count as best values.
- **FR-016**: The command MUST refuse (usage error) a verdict file that matches no witness, two verdict files that match
  the same witness, and a verdict file over 3 MiB or not a JSON object.
- **FR-017**: Limits: each chart text at most 262,144 bytes (as chart analyze), at most 32 witnesses, witness ids 1 to
  80 characters. The report's `lead_lane` is the given lane code, or `auto` when none was given.

### Key Entities

- **Title inputs**: O, current chart, dialect, weight profile, lead lane.
- **Witness**: an id, a chart text, an optional acceptance verdict; derived: CHART, guard results, guard-passing flag.
- **Term row**: one weighted CHART term with current, best guard-passing value and the points arithmetic.
- **Slice diagnostic**: a lane, lane pair or bar with the term's score measured on it alone.
- **Headroom report** (`mg.chart.headroom/1`): the title block, the term rows, the witness rows, the status.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: On the dev fixtures, every weighted term has exactly one row with current value, best guard-passing value
  (or none) and points needed, and the title's points needed equals 90 minus the current CHART in points (or zero).
- **SC-002**: On the dev fixtures, every term with missing points names at least one lane or bar (or says not
  applicable for each slice kind), and role separation names lane pairs.
- **SC-003**: A planted title whose witnesses all fail a guard is reported infeasible with the planted guard as the
  blocking guard, in 100% of runs.
- **SC-004**: Running the report twice on the same inputs gives byte-identical output, whose SHA-256 is pinned by the
  tests; the input chart files are unchanged after the run.
- **SC-005**: The command and the tool give identical reports on the fixtures.
- **SC-006**: One title with eight witnesses reports in under 10 seconds on the development machine.

## Assumptions

- Witness verdicts come from `scripts/experiments/review/accept.py` (`mg.accept.verdict/1`) run by the person; the report
  does not run accept.py, read MIDI files, or call any provider. No new Python is added.
- O is not itself a witness: O passes every guard against itself, so counting it would make every title feasible. The
  current chart counts as a witness only when it is also given as one.
- "Gain needed for 90" uses the official v1 CHART with the strict acceptance threshold (above 0.90); the points are CHART
  times 100.
- Slice diagnostics are measured on the current chart only and are diagnostics of where a term is weak; they are not a
  decomposition of the composite.
- The silent-key and note-length rules (decisions 140 and 141) are receipt checks, not guards in this report's scope.
- MG-3641 (batch scorer) is separate; this report does not depend on it.
