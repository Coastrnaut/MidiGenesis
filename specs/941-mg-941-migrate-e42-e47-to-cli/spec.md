# Feature Specification: Migrate E42 and E47 to the CLI with equivalence proofs (MG-941)

**Feature Branch**: `feat/mg-940-941-migration-wave4` (Round 7 group M4; spec folder `941-mg-941-migrate-e42-e47-to-cli`)

**Created**: 2026-12-07

**Status**: Draft

**Input**: User description: "MG-941: migrate E42 brief paraphrase robustness and E47 critique counterfactual recall to
the CLI with their equivalence proofs (round7-plan.md MG-941; research equivalence-checklist.md rows E42, E47, section 1
conditions 1-10, section 5.5, row O10; shared M1 design D1-D9; M4 decisions W1-W9 in
specs/940-mg-940-migrate-e51-e48-e49-to-cli/research.md)."

## Clarifications

### Session 2026-12-07

Autonomous run: each answer is the recommended default, recorded as a reversible lead decision (no question asked).

- Q: Which revision is the oracle for the old side of the comparison? → A: the merge-base of the group branch before
  the first script rewrite commit (shared with MG-940), exported with `mg_evidence equiv export --old-rev`.
- Q: Does E42's field comparison run as a new studio call per pair or inside the analysis? → A: inside the analysis,
  through the same plan-fields core functions that `studio validity plan-fields` wraps (MG-928, parity tested there),
  reading each listed plan file; no call is added, so row O10's call list stays the old one, and the path-map row for
  validity.py `plan_fields`/`compare` names both the studio command and the analysis.
- Q: How are E42's planted parser replies fed to both sides, given that the row lists only class I? → A: the old test's
  planted replies (plans built from each paraphrase's targets, with the tempo-defect and dropped-section variants) are
  given to the old side through a test-only context shim and to the new side as planted recorded files of the same bytes
  with a listing of the same run; no real parse of a registered brief feeds a rate or an outcome. The report flags this
  P use for research's check at merge; if research rejects it, the result-level fields are a logged deviation
  (condition 8), never a silent pass.
- Q: Which bounds do the dry runs use on both sides? → A: E42 RESAMPLES 1000 (the old test's value for planted-defect
  runs) and 10000 once for the null case; E47 SONGS main-01 and main-02 (development songs under those names) and
  RESAMPLES 400 (the old test's value); the same overrides on both sides, old scripts unedited.
- Q: What is the not_run failure-path case? → A: the runner's not_run record for the entry selected on a planted root
  with a missing predecessor, compared old and new.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - E42 brief paraphrase robustness as a step list (Priority: P1)

The research lead runs E42 through the repository runner. Today scripts/experiments/e42/analysis.py (189 lines) checks
the frozen paraphrase set against its manifest, parses each original brief and its ten paraphrases through the offline
parser (`song create --until generate --plan-out`), reads the plan fields and compares them with the validity.py
helpers, computes the explicit-field agreement with a brief-cluster bootstrap, the per-field, per-class, silent-default
and parse-failure rates, runs a labelled mock pipeline check and decides the outcome. After the migration the script is
a step list that makes the same `song create` calls (and the same mock setup calls), records them, lists each written
plan file, and the E42 analysis command of `mg_evidence entry` reads the plan fields, compares them, computes every rate
and interval and writes pairs.json, agreement.json and the result exactly as before.

**Why this priority**: E42 is the robustness check of the offline parser that every prose brief goes through.

**Independent Test**: on planted parser replies (planted plan files keyed to the frozen set's targets, as the old test
already plants them) old and new give identical result.json, pairs.json and agreement.json; on the registered briefs
only parse records (plan fields per pair, parse statuses) are compared, with no rate, interval or outcome computed.

**Acceptance Scenarios**:

1. **Given** planted plan replies that preserve every field, **When** old and new run, **Then** the three files are
   byte-identical and the outcome agrees.
2. **Given** planted replies with a tempo defect or a dropped section on some briefs, **When** E42 runs, **Then** both
   give the same per-field rates, weakest class and contrary or null outcome with the same reason text.
3. **Given** a paraphrase file whose sha256 differs from the manifest, **When** E42 runs, **Then** both give the same
   not_estimable record naming the file; **Given** a failing neutral probe, **Then** both give the same not_estimable
   probe record.
4. **Given** the registered briefs, **When** both sides parse them in dry mode, **Then** the plan fields and parse
   statuses per pair are identical and no statistic is computed on them (class I).

### User Story 2 - E47 critique counterfactual recall as a step list (Priority: P1)

E47 keeps one `critique counterfactual` call per song (six fault classes at sizes 2 and 8, six arms) and the catalog
check; the E47 analysis command reads the recorded results and computes the mapping pin check, the per-song recall at
threshold 0.15 minus the random-locator expectation, the raw table of the primary, the one-sided exact Wilcoxon
signed-rank test (the sign test when the runner's fallback is active), the Hodges-Lehmann shift with its song-resampling
percentile bootstrap, the MDE, the per-arm, per-class (exact binomial raw p) and per-size rates, persistence, mock
carry-through, RT-C05-1 and the outcome, writing raw.json and the result exactly as before.

**Why this priority**: E47 is a primary of claim family C04-R3; its raw p feeds Holm in R6-090.

**Independent Test**: on development songs placed under the R6-004 names on a planted root (faults planted by the
studio on non-R6-004 songs, class D and P), with reduced resamples in test mode, old and new give identical result.json
and raw.json.

**Acceptance Scenarios**:

1. **Given** development songs on a planted root, **When** old and new run, **Then** result.json and raw.json are
   byte-identical (or within the Track B tolerance where only floating-point order differs).
2. **Given** a song whose counterfactual call fails and a song with no scored pair at the primary arm, **When** E47
   runs, **Then** both write the same raw rows (technical_failure and null) and the same coverage.
3. **Given** a product mapping sha256 different from tests/r6/e47/frozen-mapping.json, **When** E47 runs, **Then** both
   give the same not_estimable record; **Given** no song with a scored pair, or a catalog without `critique
   counterfactual`, **Then** both give the same not_estimable record.
4. **Given** the runner's fallback flag, **When** E47 runs, **Then** both use the sign test and record the same p.

### User Story 3 - Evidence the research lead checks at merge (Priority: P2)

Per entry: the equivalence report (inputs, classes, per-field verdicts), the failure-path cases, the constants census,
the required-versus-optional key census, the pinned-behaviour tests, the proposed path-map rows and `freeze --check`.

**Why this priority**: a group with any different field or an input outside the allowed classes is returned before
merge.

**Independent Test**: read equivalence/e42.md and e47.md and run the named CTests.

**Acceptance Scenarios**:

1. **Given** the merged branch, **When** `research.r7_equiv_e42`, `research.r7_equiv_e47`, `research.r6_e42` and
   `research.r6_e47` run, **Then** they pass and `freeze --check` prints OK.
2. **Given** a result with an `overrides` block, **When** it is checked as registered, **Then** it is rejected; a
   registered-mode run asking for the override test mode is refused.
3. **Given** an equivalence verdict planted as failing, **When** the equivalence CTest runs, **Then** the test fails.

### Edge Cases

- A recorded file unlisted, from another run id, missing or with a different sha256, or no listing: the analysis
  refuses with the MG-909 reason and a technical-failure record.
- An extra, missing, reordered or changed studio call against the expected call plan: reported by the call-log check.
- E42: a `song create` timeout or crash excludes the cell (`timeout`, `crash exit N`); a non-zero exit or a missing plan
  file is a parse failure; an excluded original marks its paraphrases `excluded: original`; a parse failure on either
  side is recorded on the pair with the side named; a cluster with no observed pair is dropped from the bootstrap; the
  mock pipeline rows are labelled mock, never analysed and never a model result.
- E47: a refused counterfactual call excludes the song as `refused <code>`; a pair not scored counts by its reason in
  `skip_reasons`; an undefined interval end or p is written as null; an arm with no scored pair has a null rate.
- A recorded studio result that lacks a required key: technical failure (exit 5) naming the key and the recorded file
  (no default, no dropped row); an optional key (per the emitter citation) keeps the old default; an empty value the
  product emitted is kept as is.
- Where an old entry raised (for example a malformed paraphrase document in E42 or a pair missing `class` in E47), the
  new technical-failure record matches the unit class the old raise produced (condition 5).
- No registered entry runs on registered inputs in this feature; class I compares parse records only; the holdout, its
  backup and the sealed briefs are never read; any search under out/ or the repository root prunes out/r6-holdout first.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: scripts/experiments/e42 and e47 analysis.py MUST each become a plain step list of 50-120 lines that keeps
  the runner interface (`analyze(ctx)`) and contains no field comparison, rate, statistics or outcome code; a source
  check fails on a planted statistics or comparison function in either. Writing the brief JSON and mock script files
  that are arguments of studio calls stays allowed by name.
- **FR-002**: E42 MUST keep the old calls with the same argv, order and count: the neutral probe, then per brief the
  original and each paraphrase as `song create --brief FILE --until generate --seed 20261203 --plan-out FILE
  --overwrite --input SONG`, then the mock pipeline check (workspace import, `consent record`, `budget set`, the two
  reply plans and the two mock-provider plans); brief and mock script files byte-identical to the old ones.
- **FR-003**: The E42 analysis command MUST compute every record as the old script: the set check (manifest sha256 per
  file with the LF read rule; missing briefs), the probe defaults, the plan fields of every written plan with the
  genre used and the announced-genre rule, the per-pair comparison (validity.py `plan_fields` and `compare` semantics,
  MG-928), agreement on the five explicit fields, the brief-cluster percentile bootstrap (10,000 resamples, seed
  20261203, rounded to 6 places) for the primary, each field, each class, silent defaults among stated fields and parse
  failures, pairs.json, agreement.json, the coverage, the excluded list, the mock summary and the outcome (support when
  the lower bound >= 0.90; contrary when the upper bound < 0.90 or an explicit field < 0.90, naming the weakest class;
  null otherwise; not_estimable on a changed set, a failed probe or no observed pair) with the old reason texts.
- **FR-004**: E47 MUST keep the old calls with the same argv, order and count: the catalog check and one `critique
  counterfactual --input SONG --song-id ID --seed S --classes LIST --sizes 2,8 --arms LIST --json` per song, with the
  seed from the runner's first seed or 20261203.
- **FR-005**: The E47 analysis command MUST compute every record as the old script: coverage with pair and skip counts,
  the mapping pin check, the per-song differences, raw.json (mg.multiverse.raw/1, reference `random_locator`, skipped
  `aggregation`, technical_failure for failed songs, null for songs without a scored pair), the exact one-sided
  Wilcoxon signed-rank test or the sign test under the fallback flag, the test detail without p-value keys, the
  Hodges-Lehmann shift with its percentile bootstrap (10,000 resamples, seed 20261203), the Wilcoxon MDE and its unit
  text, the arm table (recall, persistence, mean baseline, points away, label), the per-class exact binomial raw p in
  family E47.secondary.*, the per-size rates, mock carry-through, RT-C05-1 (bar 0.25), and the outcome (support when
  p < 0.05 and the shift > 0; contrary when the shift < 0 and the upper bound < 0; null otherwise with the old reason;
  not_estimable on a missing command, a mapping mismatch or no scored song).
- **FR-006**: Every studio call MUST go through the runner's recording step (MG-909), listed with run id, path, sha256,
  argv and exit code; the call-log check reports an extra, missing, reordered or changed call; no call is added to
  either entry.
- **FR-007**: Each analysis command MUST read only recorded files (envelopes and, for E42, the written plan files)
  listed in the same run's listing whose sha256 matches, refusing otherwise with `recorded.no_manifest`,
  `recorded.unlisted`, `recorded.other_run`, `recorded.missing` or `recorded.hash_mismatch` and a technical-failure
  record.
- **FR-008**: Each entry's registered constants MUST have one source reported by `describe` (E42: THRESHOLD,
  RESAMPLES, BRIEFS, SEED, SONG, SET_DIR, EXPLICIT, FIELDS, DEVIATIONS; E47: SONGS, SONG_DIR, CLASSES, SIZES, ARMS,
  PRIMARY, RESAMPLES, BOOT_SEED, ALPHA, RT_C05_1_BAR, BH_Q, MAPPING_PIN, DEVIATIONS); step lists and new tests read
  constants only from it.
- **FR-009**: Overrides MUST exist only in a test mode that writes an `overrides` block into the result and the run
  manifest; the runner refuses the mode in registered mode and the registered result check rejects a result carrying
  `overrides`, with one planted case each per entry.
- **FR-010**: tests/r6/e42 and e47 test files MUST be pointed at the pre-migration analysis exported by `mg_evidence
  equiv export --old-rev` with a diff that changes only the load path; the pinned fixture tests/r6/e47/frozen-mapping.json
  stays byte-unchanged; new tests MUST cover each pinned behaviour (E42: the agreement unit is the brief, as the
  bootstrap cluster; E47: the random-locator baseline as the exact per-pair expectation) and each old assertion that
  concerns moved logic.
- **FR-011**: The equivalence comparison MUST be mechanical (`mg_evidence equiv`), with the same overrides on both
  sides (new `--test-overrides`, old a test-only shim, old scripts unedited), the merge-base oracle and the runner's
  missing-predecessor not_run case, only on the classes the rows allow: E42 class I (parse records of the registered
  briefs: plan fields and statuses per pair, no rate, interval or outcome; neither side's `analyze` runs on them: the
  old side through a test shim that calls only the old `plan` and `validity.compare` per cell, the new side through
  `mg_evidence entry step --entry E42 --step pair-fields`, which writes pair fields only) plus P (planted parser replies, as the old
  test plants them); E47 D (two development MGL songs from tests/fixtures/mgl/genres placed as `main-01` and `main-02` on a planted root) plus P (faults planted on those
  non-R6-004 songs, planted failing calls); never registered mode, the holdout, its backup or the sealed briefs.
- **FR-012**: The feature MUST deliver docs/lab/engineering/rounds/round7/equivalence/e42.md and e47.md: inputs and
  classes, per-field verdicts, failure-path records (technical failure, not_estimable, not_run), constants census,
  required-versus-optional key census, code-identity fields that may differ and proposed path-map rows.
- **FR-013**: Every field the analyses read from studio output MUST appear in at least one fixture captured from the
  real studio on a D input (E42: development briefs and songs; E47: development songs); a key-presence test fails if an
  analysis reads a key no real capture contains.
- **FR-014**: Every key the analyses read from studio output MUST be classed from the product's emitter (equivalence
  condition 10). Required: a missing one is a technical-failure record with exit 5 naming the key and the recorded
  file, no default and no dropped row; in a run of record it stops the run for a fix and rerun and is never an
  exclusion. Optional: the contract lists it with the src file:line of the omitting path and the condition, and the new
  code keeps the old default exactly. Each report lists every old silent default as required or optional with its
  citation; each entry gets one planted missing-key case on a required key.
- **FR-015**: Where an old entry raised, the new technical-failure record MUST match the unit class the old raise
  produced (condition 5); one planted case per entry shows it.
- **FR-016**: Any CTest that runs an `mg_evidence` verdict MUST print its OK line only on an ok outcome or check the
  verdict with a failure pattern; `research.r7_equiv_e42_failing_verdict` and `research.r7_equiv_e47_failing_verdict`
  each pass only because a planted failing verdict fails the wrapped check.
- **FR-017**: Entry text, claim-table rules, the multiplicity registry, decision-rules.md and the pre-run rows MUST stay
  byte-unchanged and `freeze --check` MUST pass.
- **FR-018**: CTest MUST register `research.r7_equiv_e42` and `research.r7_equiv_e47` (plus the two guard tests of
  FR-016) and keep `research.r6_e42` and `research.r6_e47` passing.
- **FR-019**: The feature MUST make no provider or paid call (E42's mock arm uses the mock provider, labelled mock and
  never a model result) and MUST keep the Qt-free core rule.

### Key Entities

- **Pair row** (E42): id, brief, arm, label, is_model_result, classes, templates, status, parse_failure, fields
  (per-field verdict, target check, stated), agree.
- **Rate** (E42): rate, interval, pairs, briefs.
- **Song difference** (E47): song, pairs, mentioned, recall, baseline, difference.
- **Arm row** (E47): recall, persistence, mean baseline, points away (each k, n, rate, ci), label.
- **Raw row** (E47): unit, status, values.random_locator, seed.
- **Recorded input**, **steps file**, **constants description**, **equivalence report** as in the shared design.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: The two scripts are 50-120 lines each with zero comparison, rate, statistics or outcome functions.
- **SC-002**: 100% of compared fields on the allowed inputs are identical or within the Track B tolerance where only
  floating-point order differs; 0 fields different.
- **SC-003**: Per entry 3 of 3 failure-path cases match old and new; 5 of 5 recorded-input refusals and the extra and
  reordered call cases give their record; 1 of 1 planted missing-key case and 1 of 1 planted raise case behave as
  required.
- **SC-004**: 100% of registered constants of each entry appear in `describe` with the old value; 2 of 2 planted
  override cases per entry are refused.
- **SC-005**: Each pinned behaviour has its own passing test; the four named tests and the two guard tests pass and
  `freeze --check` passes.

## Assumptions

- MG-907, MG-909, MG-928 (`studio validity plan-fields` and the plan-fields core), MG-899/902 (Wilcoxon, sign test,
  Hodges-Lehmann, percentile bootstrap, Wilson, exact binomial, cluster bootstrap) are on main; implementation waits for
  M1's shared entry files.
- The shared M1 design D1-D9 and the M4 decisions W1-W9 apply.
- `critique counterfactual` (MG-748) and the mock provider are on main; no real provider is needed.
- docs/lab/round6/experiments-path-map.md is research-owned; rows are proposed in the equivalence reports.
