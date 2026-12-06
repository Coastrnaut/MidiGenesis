# Feature Specification: E47 critique counterfactual fault recall (MG-803, pre-build)

**Feature Branch**: `feat/mg-747-804-critique-check`

**Created**: 2026-12-06

**Status**: Draft (pre-build; run of record pending MG-769)

**Input**: MG-803 (R6-163), preregistered entry E47 (docs/lab/round6/experiments-r6.md#e47, entry sha256
`d7283f3534b4b0d0fcb8fb331be942f662257df15e81d0d590ad8fc5b21f98c6`), weight contrast, claim family C04-R3, moves
C04-R3. Pre-build under CLAUDE.md schedule rule 1: the only open predecessor that blocks the run of record is MG-769
(the R6-230 evidence build); MG-747 (critique check) and MG-748 (counterfactual harness) are in this branch.
Question (E47): does the independent critic mention a planted musical fault at its location and stop mentioning it
after the fix?

## Clarifications

### Session 2026-12-06

Answers recorded from the R6-163 Spec Kit prompt (Q1-Q4); nothing asked.

- Q: Is there an LLM critic arm? -> A: Mock only for pass; a live (paid or local) LLM critic arm needs a new owner cap
  and is named only as an optional extension, never part of pass (FR-008).
- Q: Which threshold is primary? -> A: The shipped default 0.15 is primary; 0.10 and 0.25 are ablations (FR-002,
  FR-004).
- Q: Where is the fault-to-metric map frozen? -> A: Frozen in tests/r6/e47/ with the entry and never edited after data
  are seen: tests/r6/e47/frozen-mapping.json pins the MG-748 mapping file by path and sha256, and the analysis stops
  as not_estimable when the product's mapping hash differs (FR-009; lead decision: one mapping file, pinned twice).
- Q: Does this feature contact a provider or change offline behaviour? -> A: No. Offline only, zero outbound
  connections, 0 USD; E47 uses no recorded LLM data (stored critiques have no counterfactual pair); the mock arm is a
  pipeline check (SC-003).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Song-level fault recall against a random locator (Priority: P1)

The research lead reads, for the 24 R6-004 songs, each song's fault recall of the independent critic at its shipped
threshold over the song's 12 planted pairs (6 fault classes x 2 sizes), minus the same song's expected recall under a
random locator, and one registered test of whether those 24 differences tend to be positive, with a shift estimate and
its interval. The outcome is support, null or contrary by the entry's rules.

**Why this priority**: it is E47's single primary; it decides whether the critic localises planted faults better than
chance.

**Independent Test**: `research.r6_e47` runs the analysis on a simulated studio CLI and checks the per-song
differences, the test result and the outcome on planted outcomes (a perfect critic, a critic no better than chance, a
critic worse than chance).

**Acceptance Scenarios**:

1. **Given** a simulated critic that mentions every planted fault at its place and never after the fix, **When** the
   analysis runs, **Then** every song difference is positive, the shift is above 0 and the outcome is support when the
   raw p is below 0.05.
2. **Given** a simulated critic whose recall equals the random-locator expectation on every song, **When** the
   analysis runs, **Then** the outcome is null and the result names the margin and the MDE.
3. **Given** a simulated critic that mentions none of the planted faults, **When** the analysis runs, **Then** the
   shift is below 0 with the interval below 0 and the outcome is contrary.

---

### User Story 2 - Secondaries described with intervals (Priority: P2)

The lead reads per-class recall with Wilson intervals, recall by fault size, post-fix persistence, recall against the
random-locator baseline per class, the guard-fact arm, the threshold ablation (0.10, 0.25), the mock commentary
carry-through rate and RT-C05-1 (the share of planted faults where the diagnosis tool points away from the planted
place; counterargument upheld above 0.25). Secondaries form one exploratory Benjamini-Hochberg family and never move a
claim.

**Independent Test**: planted secondaries in the simulation (one class never found, a mock arm that drops findings, a
diagnosis tool pointing away on most pairs) appear with the expected values in the result.

**Acceptance Scenarios**:

1. **Given** a simulated critic that never finds one fault class, **When** described, **Then** that class's recall is
   0 with its Wilson interval and the other classes are unaffected.
2. **Given** a diagnosis arm pointing away on more than a quarter of the pairs, **When** described, **Then** RT-C05-1 is
   reported as upheld.

---

### User Story 3 - Registered run of record (Priority: P1, open)

After MG-769 passes, the lead runs `python -I scripts/experiments/run_experiment.py E47` on the evidence build from a
clean tree; the result (support, null or contrary, or not_estimable with its reason) is recorded with its manifest
under docs/lab/engineering/rounds/round6/results/E-47/ (result.md, result.json, manifest.json,
attempts.jsonl, deviations.md). This task stays open in this pre-build.

### Edge Cases

- A song too short for a fault size, or a class with no eligible place (for example no bass track), gives a skipped
  pair: the song's recall uses its scored pairs only and the skip is listed in the coverage (construction, not a
  metric value). A song with no scored pair is excluded from the primary and listed.
- A crash or timeout of one song is an excluded technical failure, counted and listed in attempts.jsonl; no exclusion
  on a metric value.
- The fault-to-metric mapping is frozen with its sha256 before any data; a changed mapping is refused by the product
  and the run stops as not_run, never with an edited mapping.
- The pre-build never reads out/r6-holdout and never runs on the evidence build.
- When the runner refuses the registered test (method not validated), the pre-named fallback (exact sign test on the
  same 24 differences) is used and named as a deviation.
- No provider contact: offline, 0 USD; the mock arm is a pipeline check and never counts as a model.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The analysis MUST reach the product only through `midigenesis_ws studio critique counterfactual` (the
  MG-748 harness, which plants each fault, scores the faulted and original song and reports each arm's mentions) and
  the studio catalog, on the 24 R6-004 songs at the first seed of the 20261203 family listed in the manifest.
- **FR-002**: Primary: per song, fault recall of the critic arm at threshold 0.15 over its scored pairs minus the
  song's mean exact random-locator expectation over the same pairs; one one-sided exact Wilcoxon signed-rank test over
  the 24 song differences (raw p), the Hodges-Lehmann shift with a song-resampling percentile bootstrap 95% interval
  (10,000 resamples, seed 20261203), and the MDE at the achieved n stated in the result.
- **FR-003**: Outcome: `support` when the raw p < 0.05 and the shift > 0 (Holm is applied once in R6-090); `contrary`
  when the shift < 0 with the interval wholly below 0; `null` otherwise, naming the margin as not declared and the MDE;
  `not_estimable` with a reason when the counterfactual command is missing or no song has a scored pair.
- **FR-004**: Secondaries (descriptive, one exploratory BH family `E47.secondary.*`, q 0.05): per-class recall and by
  size with Wilson 95% intervals, per-class recall vs the baseline with an exact binomial p against the class's mean
  baseline, post-fix persistence, guard-fact arm recall, threshold ablation at 0.10 and 0.25, mock carry-through, and
  RT-C05-1 (points-away share, upheld above 0.25).
- **FR-005**: The random-locator baseline is the exact expectation (the share of the song's bar-and-track places
  covered by the planted window) instead of 1,000 permutations: the exact value is the limit the permutations
  estimate. This is recorded as a declared deviation in the run's deviations.md.
- **FR-006**: `research.r6_e47` MUST test the analysis on a simulated studio CLI, cover the planted outcomes of stories
  1-2, refuse network and process modules in the analysis, and dry-run the real entry with the slot binaries on a
  two-song subset when `midigenesis_ws` is present (never of record), printing `skip: ...` otherwise.
- **FR-007**: The run-of-record task stays open with a divergence note: pass needs the frozen-build run after MG-769.
- **FR-008**: Arms are the critic at 0.10, 0.15 and 0.25, the guard-fact detector, the diagnosis tool and the mock
  commentary; there is no recorded-response arm and no live LLM arm in the run (an LLM critic arm is an optional
  extension outside pass that needs a new owner cap).
- **FR-009**: tests/r6/e47/frozen-mapping.json pins the fault-to-metric mapping (path and sha256); the analysis compares
  it with the `mapping_sha256` the product reports and returns not_estimable on a difference, never editing either.

### Key Entities

- **Song difference**: song, scored pairs, mentioned, recall, mean baseline, difference.
- **Arm summary**: arm (critic at 0.10, 0.15, 0.25, guard, diagnose, mock), pairs, mentioned, recall, persistence,
  points away, carry-through.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: On a simulated perfect critic all 24 song differences are positive and the outcome is support.
- **SC-002**: Each planted outcome (chance-level critic, blind critic, missing command) yields the registered outcome.
- **SC-003**: The analysis makes no network or process call and contacts no provider (0 outbound connections, 0 USD).
- **SC-004**: `ctest --preset windows-msvc-release -R "^(research\.r6_e47)$"` passes.

## Assumptions

- The frozen fault-to-metric mapping is the MG-748 mapping (tests/r6/critique/counterfactual/mapping.json, sha256
  fa00a4e3...a247), which the product refuses to run with when changed; tests/r6/e47/frozen-mapping.json pins it for
  E47 and the result records its sha256.
- The entry's studio step `studio lab plant` (R6-011) is reached through the counterfactual command, which plants the
  six R6-161 fault classes itself; the analysis does not call `lab plant` separately.
- The registered methods (wilcoxon_signed_rank_exact, hodges_lehmann, percentile_bootstrap_ci, wilson_ci,
  exact_binomial, bh_fdr) and the fallback sign_test are marked validated in scripts/experiments/validated_methods.json
  on this branch, so the runner's method gate passes without the fallback.
