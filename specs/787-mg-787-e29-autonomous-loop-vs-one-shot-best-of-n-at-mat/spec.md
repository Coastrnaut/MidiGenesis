# Feature Specification: E29 autonomous loop vs one-shot best-of-N at matched compute (MG-787, pre-build)

**Feature Branch**: `feat/mg-763-788-auto-album-impl`

**Created**: 2026-12-06

**Status**: Draft (pre-build; run of record pending MG-769)

**Input**: MG-787 (R6-097), preregistered entry E29 (docs/lab/round6/experiments-r6.md#e29, entry sha256
`3a60bc9f0ae8c756741c2d6dc92eb3fe2f0980c4d759dfbdcbbeea6c19980893`), weight contrast, claim family C06-R1, moves
C06-R1. Pre-build under CLAUDE.md schedule rule 1: the open predecessor is MG-769 (evidence build R6-230); MG-767
(`studio auto`), MG-682 (located repair and resample), MG-662 and MG-666 are on main. Question (E29): does the bounded
autonomous loop (check, locate, repair, select, stop) satisfy more checked note-level brief constraints than one-shot
best-of-N with the same check at the same evaluation budget, and on the same traces, does located repair beat
resampling and does the preregistered stop rule keep satisfaction while spending less?

## Clarifications

### Session 2026-12-06

Answers recorded from the R6-097 Spec Kit prompt (Q1-Q4) and the research rulings for this group (Q5); nothing asked.

- Q: What is the evaluation budget? → A: 12 evaluations per song for every arm; the traces for the stop-rule secondary run to 24 evaluations; the budget is recorded per run (FR-002, FR-008).
- Q: Where did the former E21 and E30 go? → A: Merged as secondaries of this entry: repair vs resample on 48 single failed-constraint cases by round 2, and the stop-rule table on the same full traces; one registered primary (FR-007, FR-008).
- Q: Is there a model arm? → A: None in Round 6: the recorded-plan stratum starts from stored LLM plans but every later step is offline, so it is a mechanism result on LLM-written inputs; a live model arm is an optional extension (not part of pass; needs a new owner cap) (User Story 3, Assumptions).
- Q: Does this feature contact a provider or change offline behaviour? → A: No. Offline only, zero outbound connections, 0 USD; LLM evidence only from recorded data (R6-220 loader) labelled with model and date; the mock arm is a pipeline check (SC-003).
- Q: How are seam guards, a low seed-sensitivity census and identical L and R traces handled (research ruling 2026-12-06)? → A: The manifest lists the seam ids read by the L, R and G arms and the E29 guard report drops them, so a seam id is never in both the objective set and the guard set; when the census k is below 5 the primary is reported "not testable on this fixture set" (`not_estimable`); failed-constraint cases with identical L and R traces are labelled `by_construction` (FR-004, FR-006, FR-007).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Primary contrast L vs O on the anytime AUC (Priority: P1)

The research lead reads, for the 24 R6-004 briefs x 5 seeds, the brief-level anytime AUC of the best-so-far
note-level satisfaction over evaluations 1-12 for the full loop (L) and for one-shot best-of-12 (O), the paired
contrast L minus O, its raw p and the outcome word (`support`, `null`, `contrary` or `not_estimable`) decided by the
entry's falsifier and support predicate. The product is reached only through `midigenesis_ws studio auto` commands.
Offline engines only: a mechanism result of the loop, never a model result. Every satisfaction figure is a checked
diagnostic of the brief fields, not a statement about musical quality; no listening or participant data is used.

**Why this priority**: it is E29's registered primary (family C06-R1).

**Independent Test**: `research.r6_e29` runs the analysis on a simulated studio CLI with planted traces and checks the
AUC values, the paired contrast and the outcome.

**Acceptance Scenarios**:

1. **Given** simulated traces where L reaches full note-level satisfaction earlier than O on most briefs, **When** the
   analysis runs, **Then** the primary reports a positive shift with a raw one-sided p below 0.05 and the outcome
   `support`.
2. **Given** simulated traces where L and O have equal AUC on every brief, **When** the analysis runs, **Then** the
   outcome is `null` and the MDE is stated.
3. **Given** simulated traces where O is above L on most briefs, **When** the analysis runs, **Then** the outcome is
   `contrary`.
4. **Given** a seed-sensitivity census k below 5 (fewer than five briefs whose single-pass note-level satisfaction
   changes with the seed), **When** the analysis runs, **Then** the outcome is `not_estimable` with the reason
   "not testable on this fixture set" and k is reported.
5. **Given** a build without `studio auto run`, **When** the analysis runs, **Then** the outcome is `not_estimable`
   with that reason and a coverage table.

---

### User Story 2 - Secondaries on the same traces (Priority: P2)

The lead reads the secondaries computed once from the same traces: end-of-budget full-satisfaction rate, evaluations to
first full satisfaction, L vs R (resample), L vs G (greedy), L vs S (single pass), held-out guards not in the objective
(recurrence ceiling, seam metrics), failure counts per taxonomy code, the stop-rule table (the former E30) with the 10%
rerun census, the failed-constraint case table (the former E21: 48 single failed-constraint cases, located repair vs
resample by round 2) and the plan-level fields as a by_construction check.

**Independent Test**: planted traces give the expected stop-rule rows, case table and guard report.

**Acceptance Scenarios**:

1. **Given** a trace where a seam id is read by the L, R or G arm, **When** the guard report is written, **Then** that
   id is listed in the manifest as read by the arms and is absent from the E29 guard report (no seam id is in both the
   objective set and the guard set).
2. **Given** a failed-constraint case where the L and R traces are identical, **When** the case table is written,
   **Then** the case is labelled `by_construction` and kept out of the McNemar counts.
3. **Given** full traces to 24 evaluations, **When** the stop-rule table is computed, **Then** it has one row per
   registered rule (fixed-k for k in 1, 2, 3, 4, 8; patience 1-3 x margin 0, 0.01; default D; hindsight oracle) and
   the rerun census reports how many of the rerun cells reproduce their truncated traces.
4. **Given** a run call that crashes or times out, **When** the analysis runs, **Then** the cell is excluded, counted
   and listed in attempts.jsonl, never excluded for a metric value.

---

### User Story 3 - Recorded-plan stratum (Priority: P3)

The lead reads the descriptive L and O rates when the loop starts from the accepted Claude-written MG-286 plans read
through the R6-220 loader (verified against their recorded sha256; labelled with model and date; a missing source is
reported, never synthesised).

**Independent Test**: with no recorded sources present the stratum is reported `not_estimable` with the reason.

**Acceptance Scenarios**:

1. **Given** the recorded sources are absent, **When** the analysis runs, **Then** the stratum is `not_estimable`
   (sources missing) and the primary is unaffected.
2. **Given** a recorded plan whose sha256 differs from its record, **When** the loader reads it, **Then** the plan is
   excluded and listed.
3. **Given** recorded cells where some plans were not accepted, **When** the stratum is reported, **Then** the
   intention-to-treat count (every recorded prompt) and the per-protocol count (accepted plans only) are reported
   separately, each labelled with model and date.

---

### User Story 4 - Registered run of record (Priority: P1, open)

After MG-769 (evidence build) passes, the lead runs `python -I scripts/experiments/run_experiment.py E29` on the
evidence build from a clean tree; the result is recorded under docs/lab/engineering/rounds/round6/results/E-29/
(manifest.json, attempts.jsonl, deviations.md, result.json, result.md, anytime-curves.json, stop-rules.json,
repair-vs-resample.json). This task stays open in this pre-build.

**Acceptance Scenarios**:

1. **Given** the evidence build is recorded and the driving tree is clean, **When** the lead runs the entry, **Then**
   the result folder holds the manifest with the evidence source commit, seeds, fixture-set hash and entry sha256,
   and the outcome word.
2. **Given** a slot build or a dirty tree, **When** the entry runs, **Then** the run is a dry run (`mode` dry) and
   never the result of record.

### Edge Cases

- O saturates (best-of-12 satisfied almost always at evaluation 12): the anytime AUC still differs by when each arm
  first reaches satisfaction; end-of-budget satisfaction is a secondary only.
- Plan-level fields (tempo, metre, length, sections) do not vary with the engine seed; they are excluded from the
  primary and reported as a by_construction check.
- A brief whose single-pass realisation is already fully satisfied at evaluation 1 in every arm gives L = O = R; it
  stays in the primary (AUC 1.0 for both) and is labelled by_construction in the L vs R table.
- No provider contact: offline, 0 USD, zero outbound connections; the pre-build never opens out/r6-holdout; no mock
  result is reported as a model result.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The analysis MUST call the product only through `midigenesis_ws studio auto` commands (`auto run` with
  the arms loop, resample, greedy and single, and the inspection commands `auto curve` and `auto log`) with JSON in and
  out, through the R6-002 runner.
- **FR-002**: Arms per brief x seed at a budget of 12 evaluations: L (loop), O (best-of-12: 12 independent
  single-pass realisations at seeds seed..seed+11 in their frozen seed order, same check, same lexicographic
  selection), S (single pass), R (resample) and G (greedy); for the stop-rule secondary L also runs to 24 evaluations.
- **FR-003**: Primary: per brief, the mean over the 5 seeds of the anytime AUC (mean over evaluations 1-12 of the
  best-so-far share of note-level checks satisfied: realised key and chord fit), L minus O, analysed as registered in
  E29 (the plan copies the entry's fields unchanged).
- **FR-004**: Seed-sensitivity census: k = the number of briefs whose single-pass note-level satisfaction differs
  across the O seeds; when k < 5 the outcome is `not_estimable` with the reason "not testable on this fixture set".
- **FR-005**: Outcome: `support`, `null` or `contrary` by the entry's support predicate and falsifier on the raw
  analysis (Holm runs later, once, in the evidence pack); `not_estimable` with a reason and coverage table when the
  command is missing, the census fails (FR-004) or fewer than the registered units are observed; the raw p of the
  primary is always recorded. `not_run` (a runner refusal such as a wrong build, a frozen-entry mismatch or an
  unvalidated method) does not complete the feature: it is reported as a blocker naming the cause.
- **FR-006**: Guards: the manifest MUST list the seam ids read by the L, R and G arms; the E29 guard report MUST drop
  those ids, so a seam id is never in both the objective set and the guard set.
- **FR-007**: Failed-constraint secondary: the first 48 brief x seed cells (frozen order) whose single-pass
  realisation fails exactly one note-level check; located repair (L) vs resample (R) restoration without breaking
  another check by round 2 (round r = evaluation r + 1), with the restoration share per round 1..4 reported for
  both; cells with identical L and R traces are labelled `by_construction`. Taking the cases from the E29 traces
  instead of the R6-037 scripted case set is a recorded deviation (the studio CLI takes no located constraint).
- **FR-008**: Stop-rule secondary: the registered rules applied to the 24-evaluation L traces, with a 10% rerun census
  (default rule active) that must reproduce the truncated traces.
- **FR-009**: Outputs: result.json with outcome, primary and secondaries; anytime-curves.json, stop-rules.json and
  repair-vs-resample.json beside it; every song realised is kept under out/ per the runner's song rule (paths and
  hashes only committed).
- **FR-010**: `research.r6_e29` MUST test the analysis on a simulated studio CLI with planted traces covering stories
  1-3 and refuse network and process modules in the analysis; `research.r6_e29_dry_run` MUST dry-run the real entry
  bounded to one brief and one seed with the slot binaries (never of record), printing `skip: ...` when
  `midigenesis_ws` is absent.
- **FR-011**: The run-of-record task stays open with a divergence note: pass needs the frozen-build run after MG-769.
- **FR-012**: The feature's own test runs are recorded under `.autonomy/evidence/MG-787/` (command, exit code, log
  sha256, revision; gitignored, never committed).

### Key Entities

- **Cell**: brief, seed, arm; trace of evaluations (per evaluation: checks satisfied, note-level share, best-so-far
  share, revision); outcome word of the run.
- **Failed-constraint case**: brief, seed, the failed check id, L and R rounds to restoration, label.
- **Stop-rule row**: rule, mean satisfaction at stop, evaluations used, regret vs oracle.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: On each planted trace set (L better, tie, O better, low k, missing command) the analysis gives the
  registered outcome.
- **SC-002**: No seam id appears in both the objective set and the guard report of any planted or dry run.
- **SC-003**: The analysis makes no network or process call and contacts no provider (0 outbound connections, 0 USD).
- **SC-004**: `ctest --preset windows-msvc-release -R "^(research\.r6_e29_dry_run|research\.r6_e29)$"` passes (2
  tests).

## Assumptions

- The R6-004 frozen set provides the 24 briefs (sidecar targets) and their MGL songs as the plans.
- The recorded-plan stratum depends on the gitignored MG-286 evidence; without it the stratum is `not_estimable`.
- No live or paid model arm (optional extension, needs a new owner cap).
