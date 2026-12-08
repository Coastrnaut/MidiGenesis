# Feature Specification: Migrate E02 plan ablation suite to the CLI with its equivalence proof

**Feature Branch**: `feat/mg-930-934-migration-wave1` (group M1, MG-930..MG-934)

**Created**: 2026-12-07

**Status**: Draft

**Input**: User description: "MG-930: Migrate E02 plan ablation suite to the CLI with its equivalence proof. scripts/experiments/e02/analysis.py (628 lines) becomes a short plain script of steps calling studio commands and recording each studio result through the MG-909 recording step; the analysis that turns recorded results into result.json, raw.json and the other run files moves into an E02 C++ analysis command of mg_evidence (describe for the registered constants, analyze over the recorded inputs of one run, test-only overrides mode). The old test points at the mg_evidence equiv --old-rev export with a load-path-only diff. Equivalence on D, S, P inputs only (I for intermediates); report docs/lab/engineering/rounds/round7/equivalence/e02.md. Never registered runs, never the holdout."

Scope source: docs/lab/engineering/rounds/round7/round7-plan.md, entry MG-930 (group M1); acceptance source:
docs/lab/paper/v2/equivalence-checklist.md section 1 conditions 1-9, section 5 row O10 and section 5.5, and the E02
row; research plan-v3 review B1 and B2 (docs/lab/round7/plan-v3-review.md).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Read and run E02 as a short list of steps (Priority: P1)

A researcher or reviewer opens scripts/experiments/e02/analysis.py and reads, top to bottom, what E02 does: load the
units, ablate each plan with the studio, compile-check, realise and score every arm and seed with the studio, then hand
the recorded studio results to the E02 analysis command, which writes the run files and returns the result. The
script has no plan rewriting, no segmentation, no SMF writing and no statistics of its own.

**Why this priority**: the owner's amendment ("the python experiments are too complex to follow") is the reason for
the whole migration; a script that is not short and plain fails the feature regardless of the rest.

**Independent Test**: count the script's lines (50-120) and check by a source scan that it contains no statistics,
segmentation, MGL rewriting or SMF writing code; run it in a development dry run and see the same run files appear.

**Acceptance Scenarios**:

1. **Given** the migrated script, **When** a reviewer reads it, **Then** it is 50-120 lines and every step is one
   studio call, one recording, or one call of the E02 analysis command.
2. **Given** a development dry run on a planted root, **When** the runner runs E02, **Then** the run folder holds the
   same files as the old script writes (ablations.json, realisations.json, pairs.json, offtarget.json, redteam.json,
   the raw table and result.json) plus the recorded listing.

---

### User Story 2 - Prove old and new compute the same thing (Priority: P1)

Research checks at merge that the migrated E02 computes exactly what the frozen Python computed. The equivalence report
lists the inputs used and their classes, and gives a per-field verdict (identical, within tolerance, different) from
the mechanical comparator, with a constants census and the path-map row proposals.

**Why this priority**: an unproven move is a logged deviation and M-4 gives "holds"; research returns a group with any
different field.

**Independent Test**: run `mg_evidence equiv run --entry E02 --old-rev <pre-migration revision>` on development,
synthetic and planted inputs and read the comparison; every field is identical or within the reproduction-rules
tolerance where only floating-point order differs.

**Acceptance Scenarios**:

1. **Given** a development dry run (dev songs on a planted root, dev seeds), **When** old and new run, **Then**
   result.json, raw.json, the other run files, stored songs and manifest input hashes compare identical (code-identity
   fields excepted, each listed in the path-map proposal).
2. **Given** one planted technical failure, one not_estimable case and one not_run case, **When** old and new run,
   **Then** they give the same records.
3. **Given** the R6-004 songs (class I), **When** only the ablated plan text and the realised-note hashes are compared,
   **Then** they are identical and no statistic, interval, p or outcome is computed on them.

---

### User Story 3 - Keep the registered constants and pinned behaviours safe (Priority: P2)

A reviewer can see every registered E02 constant from one source (the E02 analysis command's describe output), and a
test cannot change a constant in a registered run without that being visible.

**Why this priority**: research blocker B1: a test-only parameter that works in a registered run would be a silent
deviation.

**Independent Test**: call describe and compare each constant with the old Python value; run the analysis with test
overrides and see `overrides` in the result and the manifest; see the runner and the result check refuse it in
registered mode.

**Acceptance Scenarios**:

1. **Given** describe, **When** it is called, **Then** it lists every registered E02 constant with the same value as
   the old script.
2. **Given** the test-overrides mode, **When** the analysis runs, **Then** the result and the run manifest carry an
   `overrides` block; **When** the runner is in registered mode, **Then** the mode is refused; **When** such a result is
   checked as a registered result, **Then** it is rejected.
3. **Given** a plan whose track uses FOLLOW HARMONY, **When** it is ablated, **Then** FOLLOW HARMONY is never removed.

---

### Edge Cases

- A plan with no SECTION statement: the flat and looped arms are `not_ablatable` (old status name kept in
  ablations.json) and no file is written.
- An ablated plan that does not compile: the arm is `uncompilable`, listed under `secondary.uncompilable`.
- A studio crash or timeout on a unit: the unit is excluded with the same reason text as today ("timeout" or
  "crash exit N").
- A brief with no section order: the form score is not computed for that unit (target null), the raw-table seed is
  null as today.
- No S3 full/flat pair left: outcome `not_estimable` with reason "no S3 full/flat pair left".
- Recorded MG-286 sources absent: strata S1 and S2 are `not_estimable` with reason "recorded MG-286 sources absent".
- A recorded file that is unlisted, from another run, missing, or whose sha256 differs, or no listing at all: the
  analysis refuses with the MG-909 reason and a technical-failure record; no result is computed from it.
- A sample too small for the MDE search: the MDE is the search bound with the same note text as today.

## Clarifications

### Session 2026-12-07

- Q: Where does the E02 C++ analysis live? -> A: In `mg_evidence` as an entry command (`mg_evidence entry e02
  describe|analyze`), using the Qt-free statistics of `studio stats` (MG-899/901/902) in process (reversible lead
  decision; recorded in the group's notes).
- Q: Row O10 asks for "the same studio calls as today" while the migration adds new studio calls (mgl ablate, analyze
  form-score, lab perturb, lab attributes) that replace Python computation. -> A: The old calls appear with the same
  argv, order and count per unit; the new calls are declared in the expected call plan of the call-log check, so an
  undeclared extra, a missing or a reordered call is still reported (reversible lead decision).
- Q: Which revision is the oracle of the comparison? → A: The last commit on the group branch before the E02 script
  is rewritten (the merge-base with main at implementation time); the equivalence report names it and the old test
  loads the analysis exported from it.
- Q: What is E02's not_run case? → A: The runner's own not_run record for the entry (a dry run on a planted root
  whose preflight stops the entry before analysis); old and new must give the same record.
- Q: How large are the equivalence runs? → A: At most 3 development songs x 2 development seeds per dry run (the
  bound comes only from the test-overrides mode or the runner's dry-run bound, never from editing a constant), plus
  the old test's simulated planted cases.
- Q: Which tolerance applies where numbers differ? → A: Only the reproduction-rules.md Track B absolute tolerances
  (1e-9 ratios, 1e-7 log/exp, statistics follow their inputs) and only where floating-point order differs; any
  difference in notes, counts, categories or signs is "different".
- Q: What happens to the old Python helper modules (smf.py, stats.py, corpus.py) the old script imported? → A: They
  stay unchanged in this feature; their removal is group R (MG-962..965) after every user has migrated.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: scripts/experiments/e02/analysis.py MUST become a plain step list of 50-120 lines that keeps the runner
  interface (`analyze(ctx)` returning the result) and contains no plan rewriting, segmentation, SMF writing or
  statistics; a source check fails on a planted statistics or segmentation function in the script.
- **FR-002**: The arms MUST come from `studio mgl ablate` with the registered kinds (full, flat, no-theme, no-register,
  looped, mapped to E02's arms full, flat, theme, register, looped); FOLLOW HARMONY MUST NOT be ablated; ablated files
  MUST be written with their sha256 manifest (ablations.json) before any realisation, as today; the command's
  `not_applicable` status is written as the old `not_ablatable` in ablations.json.
- **FR-003**: The primary form score MUST come from `studio analyze form-score` on the realised notes only (the
  notes-only segmentation the entry names as scripts/r6/e02/segment_notes.py, with the registered parameters half
  kernel 2, threshold 0.0 SD, minimum 2 bars, same-label cosine 0.95) and equal the old score, boundaries and labels
  for every realisation compared; this move has its own path-map row and its own section in the equivalence report.
- **FR-004**: The red-team swap (RT-C17-1) MUST come from `studio lab perturb` (section swap of the first equal-length
  pair of different types) and the realised key match from the recorded `adherence` result under the MG-923 key-met rule,
  replacing swap_notes, the SMF writer and the Python key match; RT-C15-1 keeps its threshold 0.6 and RT-C17-1 its threshold 0.1.
- **FR-005**: Every studio call MUST go through the runner's recording step (MG-909): each result recorded to a file,
  listed with run id, path, sha256, argv and exit code. The old calls (`metrics card --all` once; per unit and arm
  `reproduce` compile check, per seed `snapshot` and `adherence`, per arm `metrics --seeds`; per S3 unit the RT-C17-1
  `adherence` on the swapped song) MUST appear with the same argv, order and count
  per unit; the new calls are declared in the expected call plan; an extra, missing, reordered or changed call is
  reported by the call-log check.
- **FR-006**: The E02 analysis command MUST read only recorded files listed in the same run's listing whose sha256
  matches, refusing a run with no listing, an unlisted file, a file from another run id, a missing file or a hash
  mismatch with the MG-909 reasons (`recorded.no_manifest`, `recorded.unlisted`, `recorded.other_run`,
  `recorded.missing`, `recorded.hash_mismatch`) and a technical-failure record.
- **FR-007**: The E02 analysis command MUST compute every estimand, unit, arm, input set, seed, test, MDE, outcome
  branch and not_estimable rule as the old script: the S3 primary full minus flat (exact one-sided Wilcoxon, or the sign
  test when the registered fallback is active; Hodges-Lehmann shift with its percentile bootstrap interval; MDE at
  power 0.8 with the search bound 5.0), the theme and register secondaries with Holm step-down flags, the off-target
  TOST rows at margin 0.05 per family (control families excluded), RT-C15-1 Mann-Whitney separation with its
  percentile bootstrap, the checks, seam block, strata, counts, excluded and uncompilable lists, the C13 raw table, and
  the outcome rule (support, contrary with its reason text, null, not_estimable).
- **FR-008**: The E02 analysis command MUST report every registered constant through `describe` (N_SEEDS, ABLATIONS,
  MARGIN, CONTROLS, REPETITION, CHECKS, the segmentation parameters, STRATA, MDE_BOUND, the red-team thresholds, the
  preregistered MDEs and the method notes); the script and the tests read constants only from it.
- **FR-009**: Overrides of registered constants MUST exist only in a test mode that writes an `overrides` block into
  the result and the run manifest; the runner MUST refuse the mode in registered mode and the registered result check
  MUST reject a result carrying `overrides`, with one planted case each.
- **FR-010**: tests/r6/e02/test_e02.py MUST be pointed at the pre-migration analysis exported by `mg_evidence equiv
  export --old-rev`, with a diff that changes only the load path and no assertion; new tests MUST cover each pinned
  behaviour of the E02 row (ablation kinds, FOLLOW HARMONY not ablated, notes-only segmentation equality) and the
  recorded-input refusals against the new code.
- **FR-011**: The equivalence comparison MUST be mechanical (`mg_evidence equiv run|compare`) and use only development,
  synthetic (non-registered seeds), planted inputs, and class I intermediates of the R6-004 songs (ablated plan text and
  realised-note hashes only, no statistic); it MUST never use registered mode, the holdout, its backup or the sealed
  briefs, and estimates on S inputs MUST NOT be written into any report or message. Each dry run is bounded to at most
  3 development songs x 2 development seeds; numbers may differ only within the reproduction-rules.md Track B
  tolerances where floating-point order differs. The oracle is the pre-rewrite revision named in the report.
- **FR-012**: The feature MUST deliver docs/lab/engineering/rounds/round7/equivalence/e02.md: inputs and classes,
  per-field verdicts, the failure-path records (one technical failure, one not_estimable, one not_run), the constants
  census (each constant, old value, new value, identical), the code-identity fields that may differ, and the proposed
  path-map rows (old path, new command, commit, test names), including the segment_notes row.
- **FR-013**: Every field the analysis reads from studio output MUST appear in at least one fixture captured from the
  real studio on a D or S input; a key-presence test fails if the analysis reads a key the real output never emits.
- **FR-014**: Entry text, claim-table rules, the multiplicity registry, decision-rules.md and the pre-run rows MUST stay
  byte-unchanged and `freeze --check` MUST pass; entry text naming old paths is not edited.
- **FR-015**: CTest MUST register `research.r7_equiv_e02` (new-code pinned tests, refusals, describe, overrides,
  key presence, equivalence on D/S/P) and keep `research.r6_e02` passing.

### Key Entities

- **Unit**: one plan (S3 R6-004 song or S1/S2 recorded plan) with its brief, attributes, form target and seeds.
- **Arm record**: stratum, unit, arm, status (ablated, not_ablatable, uncompilable, excluded), file and sha256.
- **Realisation row**: stratum, unit, arm, seed, status, boundaries, labels, count_ok, order_ok, score, key fields.
- **Recorded input**: a studio result file listed in the run's recorded listing (MG-909).
- **Constants description**: the registered constants reported by describe.
- **Equivalence report**: inputs, classes, per-field verdicts, constants census, path-map proposals.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: The E02 script is 50-120 lines and contains zero statistics, segmentation, plan-rewriting or SMF-writing
  functions.
- **SC-002**: 100% of compared fields on D, S and P inputs are identical or within the reproduction-rules tolerance
  (floating-point order only); 0 fields are different.
- **SC-003**: 3 of 3 failure-path cases (technical failure, not_estimable, not_run) give the same records old and new,
  and 5 of 5 recorded-input refusal cases plus the extra and reordered call cases give their record.
- **SC-004**: 100% of registered E02 constants appear in describe with the old value; 2 of 2 planted override cases
  (runner refusal, result-check rejection) are refused.
- **SC-005**: Each pinned behaviour of the E02 row has its own passing test, and `ctest -R
  "^(research\.r7_equiv_e02|research\.r6_e02)$"` passes; `freeze --check` passes.

## Assumptions

- MG-909 (recording step, helpers), MG-907 (equiv comparator and export), MG-918 (mgl ablate), MG-919 (lab perturb),
  MG-920 (analyze form-score), MG-923 (lab attributes) and the statistics features MG-899, MG-901, MG-902 are on main
  before implementation; until then only specify..analyze run (pipelined Spec Kit rule).
- Development inputs are non-registered songs (for example tests/fixtures/mgl/genres) placed on a planted root and
  dev seeds outside the registered seed lists; the old test's simulated studio fixtures count as planted inputs.
- The `analysis_sha256` field and the runner's script hashes change only because the code moved; they are listed as
  code-identity fields in the path-map proposal (equivalence-checklist 5.3).
- E02 has no entry-specific `realise` variant: realisations come from `studio snapshot` with plan and seed, unchanged.
- Research commits the path-map rows to docs/lab/round6/experiments-path-map.md; this feature only proposes them.
- The old script stays in git history and is the oracle of the comparison.
