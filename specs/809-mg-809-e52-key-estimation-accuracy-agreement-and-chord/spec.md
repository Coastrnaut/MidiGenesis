# Feature Specification: E52 key-estimation accuracy, agreement and chord-map circularity (MG-809, pre-build)

**Feature Branch**: `feat/mg-809-793-exp-tooling-guards`

**Created**: 2026-12-06

**Status**: Draft (pre-build; run of record pending MG-769 and MG-721)

**Input**: MG-809 (R6-180), preregistered entry E52 (docs/lab/round6/experiments-r6.md#e52, entry sha256
`2d4cbe11db220c1c5cee10e9f00ad66f2f063bc549bc3237ca20c8dcea969e06`), weight contrast, claim family C01-R4, moves
C01-R4. Pre-build under CLAUDE.md schedule rule 1: open predecessors MG-769 (evidence build R6-230) and MG-721
(statistics validation: `exact_binomial`, `wilson_ci`, `exact_mcnemar`, `cluster_bootstrap_ci`, `cohen_kappa`,
`holm`); MG-736 (key module), MG-728 (frozen fixtures), MG-757 (studio theory CLI) and MG-662 are on main.
Question (E52): how accurate is the shipped key estimate on constructed passages, does it agree with an independent
key finder, and does it follow the declared chord map when notes and chords disagree?

## Clarifications

### Session 2026-12-06

Answers recorded from the R6-180 Spec Kit prompt (Q1-Q4) and one lead default (Q5); nothing asked.

- Q: How are modal passages scored? → A: For tonic only and reported separately; not in the primary (FR-005).
- Q: How are ambiguous relative pairs scored? → A: As a separate class with the partial-credit table; excluded from
  the primary (FR-005).
- Q: What does E52 change for R6-007? → A: Nothing in its design: R6-007 already uses the notes-only estimate, which
  the key module's notes_only mode reproduces; classes where it misses keys are reported by R6-007 as low confidence,
  and the shipped mode's chord-following is reported as a property of the shipped key estimate and its existing
  callers.
- Q: Does this feature contact a provider or change offline behaviour? → A: No. Offline only, zero outbound
  connections, 0 USD; E52 uses no recorded LLM data (SC-003).
- Q: What is the outcome when the primary is neither distinguished above 0.90 nor below it? → A: `null`; `contrary`
  needs the Wilson upper bound below 0.90 or a notes_only chord-following upper bound above 0.10 (FR-004; lead
  default, reversible: the entry's "contrary" case says notes_only misses keys or follows the chord map).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Non-circular key accuracy on the clear class (Priority: P1)

The research lead reads the exact key accuracy (tonic and mode) of the `notes_only` estimate (Krumhansl-Kessler
profile, bass weight 2.0) on the 240 clear diatonic passages at 8 bars, with a Wilson 95% interval, a seed-cluster
bootstrap interval and the raw p of the one-sided exact binomial test against 0.90, and the outcome word. The product
is reached only through `midigenesis_ws studio theory key`.

**Why this priority**: it is E52's primary metric and the only member of claim family C01-R4 from this entry.

**Independent Test**: `research.r6_e52` runs the analysis on a simulated studio CLI over the development split with
planted estimator behaviour and checks counts, intervals, p and outcome.

**Acceptance Scenarios**:

1. **Given** a simulated product that returns the construction key on every passage, **When** the analysis runs,
   **Then** the primary accuracy is 1, the Wilson bounds come from the observed counts and the raw p equals the exact
   upper binomial tail at 0.90.
2. **Given** a simulated product whose `notes_only` estimate misses more than a tenth of the clear passages, **When**
   the analysis runs, **Then** the outcome is not `support` (null or contrary by the outcome rule) and the reason names
   the accuracy.
3. **Given** a build without `studio theory key`, **When** the analysis runs, **Then** the outcome is `not_estimable`
   with that reason and no estimate.

---

### User Story 2 - Chord-following, ablations and agreement (Priority: P2)

The lead reads, per estimator (notes_only KK bass 2.0, notes_only KK bass 1.0, notes_only Temperley, notes_only
Albrecht-Shanahan, shipped, frozen reference, most-frequent-pitch-class baseline), the accuracy per class and length,
the partial-credit score, the chord-following rate on contradiction cases (estimate equals the chord-map key and not
the notes' key), Cohen's kappa of shipped vs reference and notes_only vs reference with a seed-cluster bootstrap
interval, and the exact McNemar tests notes_only vs shipped on the contradiction cases and on the clear class.

**Independent Test**: a planted chord-following shipped estimator in the simulation gives chord-following rate 1 for
`shipped` and 0 for `notes_only`; kappa equals a hand-computed table.

**Acceptance Scenarios**:

1. **Given** a simulated `shipped` mode that returns the chord-map key on every contradiction case, **When** scored,
   **Then** its chord-following rate is 1, the notes_only rate is 0 and the McNemar secondary on the contradiction
   cases has a raw p below 0.05.
2. **Given** the Albrecht-Shanahan profile refused by the product (`key.unknown_option`, MG-876), **When** the
   analysis runs, **Then** that estimator is listed in the coverage as refused and the remaining estimators are
   scored.
3. **Given** a notes_only chord-following Wilson upper bound above 0.10, **When** the analysis runs, **Then** it is
   reported as a defect of the non-circular check (outcome contrary).

---

### User Story 3 - Registered run of record (Priority: P1, open)

After MG-769 (evidence build) and MG-721 (validated methods) pass, the lead runs
`python -I scripts/experiments/run_experiment.py E52` on the evidence build from a clean tree; the result (including
null or contrary, or not_estimable with its reason) is recorded under
docs/lab/engineering/rounds/round6/results/E-52/ (manifest.json, attempts.jsonl, deviations.md, result.json,
result.md and per-passage.jsonl). This task stays open in this pre-build.

### Edge Cases

- A passage without an MGL file (the K6 controls, whose durations MGL cannot express) is given to the product as its
  fixture SMF; that input carries no chord map, so `shipped` cannot boost a chord root there (recorded per passage).
- A tied product result is correct when any key tied for best is acceptable (theory definitions section 12); a null
  key is correct only when the acceptable set is empty (the chromatic control).
- Modal passages (K4) are scored for tonic only and reported separately; the relative-pair class (K5) is a separate
  class with the partial-credit table; neither enters the primary.
- A crash or timeout of one call is an excluded technical failure, counted and listed in attempts.jsonl and the
  coverage; no exclusion based on a metric value.
- The pre-build never reads the test split and never opens out/r6-holdout.
- No provider contact: offline, 0 USD.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The analysis MUST call the product only through `midigenesis_ws studio theory key` (runner
  `ctx.studio`) with the options of each product estimator, and the frozen reference key finder in-process on the same
  note lists.
- **FR-002**: Data MUST be the R6-176 key passages of the test split (6 classes x 3 lengths x 24 cells x 10 variants
  = 4,320) and its contradiction cases, materialised by the frozen fixture generator and checked against the frozen
  group hashes; a mismatch makes the outcome `not_estimable`.
- **FR-003**: Primary: exact accuracy of notes_only (KK, bass 2.0) on class K1 (the "clear diatonic" class of the
  fixture contract) at 8 bars (24 keys x 10 variants = 240), Wilson 95% interval, seed-cluster percentile bootstrap
  interval (a cluster is one variant index, that is 24 passages drawn with the same variant; 10 clusters; 10,000
  resamples, seed 20261203), raw p of the one-sided exact binomial test against 0.90, and the minimum detectable
  effect at the achieved n: the smallest accuracy gain over 0.90 detected with 80% power by that test at one-sided
  alpha 0.05 (accuracy units).
- **FR-004**: Outcome: `support` when raw p < 0.05 and accuracy > 0.90 (the family has one member, so the family
  adjustment leaves p unchanged; the evidence pack recomputes it); `contrary` when the Wilson upper bound of the
  primary is below 0.90 or the notes_only chord-following Wilson upper bound exceeds 0.10; `null` otherwise;
  `not_estimable` with a reason when the studio command is missing, the fixtures differ from the frozen hashes or the
  primary has no scored passage.
- **FR-005**: Secondaries: accuracy per class, length and estimator (tonic-only for K4); partial-credit score (exact
  1, fifth 0.5, relative 0.3, parallel 0.2); chord-following rate per estimator with Wilson interval; Cohen's kappa
  over the 25 categories (24 keys and null) for shipped vs reference and notes_only vs reference with a seed-cluster
  bootstrap; exact McNemar notes_only vs shipped on contradictions and on the clear class (raw p, registry ids
  `E52.secondary.*`); shipped clear-class accuracy; accuracy vs length; baseline accuracy.
- **FR-006**: The result MUST carry raw p only (no adjusted value), exactly one primary p.
- **FR-007**: `research.r6_e52` MUST test the analysis on a simulated studio CLI over development fixtures, cover the
  planted outcomes of stories 1-2, refuse network and process modules in the analysis, and dry-run the real entry
  with the slot binaries when `midigenesis_ws` is present (bounded, never of record), printing `skip: ...` otherwise.
- **FR-008**: The run-of-record task stays open with a divergence note: pass needs the frozen-build run after MG-769
  and the validated methods of MG-721.

### Key Entities

- **Estimator**: name, product options or in-process reference or baseline, status (scored or refused).
- **Passage score**: passage, class, length, variant, estimator, key, tied keys, correct, tonic correct, partial
  credit, chord-following (contradiction cases).

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: On a simulated perfect product, the primary accuracy is 1 with Wilson bounds and raw p from the exact
  binomial tail.
- **SC-002**: Each planted fault (low accuracy, chord-following notes_only, missing command, refused profile) yields
  the registered outcome or coverage entry.
- **SC-003**: The analysis makes no network or process call and contacts no provider (0 outbound connections).
- **SC-004**: `ctest --preset windows-msvc-release -R "^(research\.r6_e52)$"` passes.

## Assumptions

- If MG-721 is not on main, the analysis uses scripts/experiments/stats.py (`wilson`, `mcnemar_exact`,
  `cluster_bootstrap_ci`) and computes the exact binomial tail and Cohen's kappa locally (Cohen 1960); the run of
  record compares them with MG-721's validated methods (deviation if they differ).
- Preregistration mismatches are reported to research, never fixed by editing the frozen entry: the frozen fixtures
  hold 576 contradiction cases (step, relative, parallel, fifth) where the entry says 720 at fifth, relative and
  tritone distance; the Albrecht-Shanahan profile is refused until MG-876.
