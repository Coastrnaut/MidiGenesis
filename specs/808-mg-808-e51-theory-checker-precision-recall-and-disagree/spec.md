# Feature Specification: E51 theory-checker precision, recall and disagreement (MG-808, pre-build)

**Feature Branch**: `feat/mg-882-809-theory-fixes-exp`

**Created**: 2026-12-06

**Status**: Draft (pre-build; run of record pending MG-769 and MG-721)

**Input**: MG-808 (R6-179), preregistered entry E51 (docs/lab/round6/experiments-r6.md#e51, entry sha256
`231178cfb98354ca4ef53f1d87a3940b5c63500fe7e79ac2657d17b044a36cc1`). Pre-build under CLAUDE.md schedule rule 1: open
predecessors MG-769 (evidence build R6-230) and MG-721 (statistics validation); MG-757 (studio theory CLI) is in this
branch. Question (E51): how accurately do the product's theory checkers find planted instances of the ten rules, and
where do they disagree with the independent reference implementation?

## Clarifications

### Session 2026-12-06

Answers recorded from the R6-179 Spec Kit prompt (Q1-Q4) and one lead default (Q5); nothing asked.

- Q: How are disagreements on unlabelled songs adjudicated? -> A: By the written definition applied by a third
  mechanical brute-force check (the fixture generator's exhaustive detector); no listening, no judgement calls;
  categories are reported as counts, not as accuracy (FR-004).
- Q: Where are thresholds tuned? -> A: On the development split only, frozen before the test split is read (Edge
  Cases).
- Q: What happens to a failing rule? -> A: It is named in the result and on its metric card; product fixes are
  separate bugs (FR-005).
- Q: Does this feature contact a provider or change offline behaviour? -> A: No. Offline only, zero outbound
  connections, 0 USD; no recorded LLM data is used by E51 (SC-003).
- Q: Which unlabelled inputs form the disagreement set in the run of record? -> A: The 24 R6-004 songs
  (tests/fixtures/r6/main/songs/*.mgl) realised with the 3 seeds of the 20261203 family listed in the manifest, through
  `studio theory export-notes` and `studio theory check`; engine output from R6-004 briefs comes in through the same
  songs (lead default: the songs are the engines' output for those briefs). The pre-build test uses two songs.

### Session 2026-12-22

- Q: Where does the E51 disagreement evidence live, given that the committed run record cannot be split? → A: disagreements.json (counts, labelled, songs) stays a run output file that `mg_evidence entry analyze --entry E51` writes into the run's output folder (not committed, not in the record's manifest); the committed evidence is the frozen record's result.json fields `secondary.disagreements`, `secondary.kappa` and `secondary.three_way_agreement` (lead decision under owner decision 322, reversible: frozen records are never rewritten or split).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Per-rule accuracy against construction labels (Priority: P1)

The research lead reads, per rule, the product checker's precision and recall against construction labels with Wilson
95% intervals and the verdict `holds` (both lower bounds >= 0.90), `fails` (an upper bound below 0.90) or
`undetermined`. The product is reached only through `midigenesis_ws studio theory check`.

**Why this priority**: it is E51's primary metric.

**Independent Test**: `research.r6_e51` runs the analysis on a simulated studio CLI over the development split and
checks counts, intervals and verdicts on planted outcomes.

**Acceptance Scenarios**:

1. **Given** a simulated product that reports exactly the labelled findings, **When** the analysis runs, **Then**
   every rule has precision = recall = 1 and its Wilson bounds come from the observed counts.
2. **Given** a simulated product that misses every planted instance of one rule, **When** the analysis runs, **Then**
   that rule's verdict is `fails` and the outcome is `contrary`, naming the rule.
3. **Given** the permissive control (flags every candidate) and the strict control (flags none), **When** scored,
   **Then** neither scores inside the passing range; otherwise the scoring is void (`not_estimable`).

---

### User Story 2 - Product-reference agreement and disagreement categories (Priority: P2)

The lead reads the reference's precision and recall on the same labels, per-rule Cohen's kappa product vs reference on
all candidate locations with a passage-cluster bootstrap interval (descriptive, never accuracy), and every disagreement
categorised as definition difference, product error or reference error by a mechanical brute-force application of the
written definition (the exhaustive detector of the fixture generator).

**Independent Test**: planted disagreements in the simulation land in the expected category of the disagreements.json run output (the planted test reads that file in the run's output folder).

**Acceptance Scenarios**:

1. **Given** one planted product false positive that the brute-force detector does not find, **When** categorised,
   **Then** it is a product error.
2. **Given** an unlabelled R6-004 song (exported with `studio theory export-notes`), **When** the product and the
   reference disagree, **Then** the disagreement is counted by category only (no accuracy is computed).

---

### User Story 3 - Registered run of record (Priority: P1, open)

After MG-769 (evidence build) and MG-721 (validated `wilson_ci`, `cluster_bootstrap_ci`, `cohen_kappa`) pass, the lead
runs `python -I scripts/experiments/run_experiment.py E51` on the evidence build from a clean tree; the result
(including null or contrary, or not_estimable with its reason) is recorded with its manifest under
docs/lab/engineering/rounds/round6/results/E-51/ (result.md, result.json); disagreements.json stays in the run's output folder. This task stays open in this pre-build.

### Edge Cases

- `theory check --notes` reports `cad.type` not applicable (the cadence checker reads songs): cadence passages are
  checked on their fixture MGL file (`--input`, the chord_map reading; the fixture SMF carries no chord map or phrase
  end), and a passage without an MGL file is listed in coverage.
- A crash or timeout of one passage is an excluded technical failure, counted and listed in attempts.jsonl and the
  coverage; tallies use the observed passages only (no exclusion based on a metric value).
- Definitions version: the primary runs on the version 1 fixtures (the frozen R6-176 definitions); version 2 is a
  secondary only after MG-877 lands (not in this feature).
- Thresholds are frozen on the development split before the test split is read; the pre-build never reads the test
  split and never opens out/r6-holdout.
- No provider contact: offline, 0 USD.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The analysis MUST call the product only through `midigenesis_ws studio theory check` and
  `studio theory export-notes` (runner `ctx.studio`), and the frozen reference in-process on the same note lists.
- **FR-002**: Per rule (vl.parallel_fifths, vl.parallel_octaves_unisons, vl.hidden_outer, vl.voice_crossing,
  vl.spacing_upper, vl.range, vl.unresolved_leading_tone, vl.unresolved_seventh, cad.type) the analysis MUST count
  true positives, false positives and false negatives by the TD 15 match key (rule, subtype, voices, tick; cadence
  also IAC and none reasons), report precision and recall with Wilson 95% intervals and apply the verdict rule of
  E51. The entry says "10 rules" but names nine rule families (hidden fifths and octaves are one rule,
  `vl.hidden_outer`, with two subtypes); the analysis scores the nine and reports cad.type per subtype as well. The
  count is reported to research as a preregistration wording mismatch (no change to the entry).
- **FR-003**: The two control checkers MUST be scored; a control inside the passing range voids the scoring.
- **FR-004**: Secondaries: F1, false alarms on hard negatives, reference precision and recall, per-rule kappa with a
  passage-cluster percentile bootstrap (10,000 resamples, seed 20261203), disagreement categories with counts
  (written to the disagreements.json run output; recorded in result.json `secondary.disagreements`, with the kappa in
  `secondary.kappa` and the three-way agreement in `secondary.three_way_agreement`), and three-way agreement product/reference/brute-force detector per rule; descriptive
  only.
- **FR-005**: Outcome: `support` when every rule holds and both controls are outside; `contrary` when a rule fails
  (named); `null` when no rule fails but some are undetermined (listed); `not_estimable` with a reason when the studio
  commands are missing, a control is inside the passing range, or a rule has no scored instance. No p is reported
  (check weight).
- **FR-006**: `research.r6_e51` MUST test the analysis on a simulated studio CLI over development fixtures, cover the
  planted outcomes of stories 1-2, refuse network and process modules in the analysis, and dry-run the real entry
  with the slot binaries when `midigenesis_ws` is present (never of record), printing `skip: ...` otherwise.
- **FR-007**: The run-of-record task stays open with a divergence note: pass needs the frozen-build run after MG-769
  and the validated methods of MG-721.

### Key Entities

- **Rule tally**: rule, checker (product, reference, permissive, strict), tp, fp, fn, precision, recall, intervals.
- **Disagreement**: passage, rule, location, product verdict, reference verdict, brute-force verdict, category.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: On a simulated perfect product, all nine rules report precision 1 and recall 1 with Wilson bounds.
- **SC-002**: Each planted fault (missed rule, control inside range, missing command) yields the registered outcome.
- **SC-003**: The analysis makes no network or process call and contacts no provider (0 outbound connections).
- **SC-004**: `ctest --preset windows-msvc-release -R "^(research\.r6_e51)$"` passes.

## Assumptions

- If MG-721 is not on main, the analysis uses the existing scripts/experiments/stats.py API (`wilson`,
  `cluster_bootstrap_ci`); Cohen's kappa is not in stats.py yet, so the analysis computes it with the textbook
  formula (Cohen 1960) and the run of record waits for MG-721's validated `cohen_kappa` (deviation if it differs).
- The test split is materialised by the fixture generator at run time and checked against the frozen group hashes of
  tests/r6/theory/fixtures/manifest.json.
