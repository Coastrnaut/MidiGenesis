# Feature Specification: Migrate E09, E11 and E10 to the CLI with equivalence proofs (MG-946)

**Feature Branch**: `feat/mg-945-946-migration-wave6` (Round 7 group M6; spec folder `946-mg-946-migrate-e09-e11-e10-to-cli`)

**Created**: 2026-12-07

**Status**: Draft

**Input**: User description: "MG-946: migrate E09 seed variance, E11 selection census and E10 composite exploitation
probe to the CLI with their equivalence proofs (round7-plan.md MG-946; research equivalence-checklist.md rows E09, E10,
E11, section 1 conditions 1-10, section 5.5, row O10; shared M1 design D1-D9; M4 template; MG-945 for the shared M6
test folder). E11 ports the C29-fixed missing-objectives behaviour and ranks through C28's `studio lab rank` pools once
both chores are on main; E11's discordant count is 0 by construction and reported descriptively."

## Clarifications

### Session 2026-12-07

Autonomous run: each answer is the recommended default, recorded as a reversible lead decision (no question asked).

- Q: Which revision is the oracle for the old side of each comparison? → A: for E09 and E10 the merge-base of the group
  branch before the first script rewrite commit; for E11 the first branch revision that contains chores C28 and C29
  (after `git merge main` brings them in) and precedes E11's rewrite commit, so the oracle already has the C29-fixed
  missing-objectives rule and C28's pool form (including any edit those chores make to the old E11 script). Each
  revision is exported with `mg_evidence equiv export --old-rev` and named in its report.
- Q: Which constants can a test run override, and how do both sides apply the same values without editing the old
  scripts? → A: new side `--test-overrides`, old side a test-only shim that sets the module constants before
  `analyze(ctx)`: E09 BRIEFS and SEEDS; E11 SONGS, POOL_SIZE and SEED_BASE (BLOCKS offsets fixed); E10 SONG_IDS and
  SEEDS. Bootstrap resamples stay at the stats.py defaults on both sides (cheap at the reduced n).
- Q: Which concrete inputs stand in for the registered songs and sidecars? → A: E09 (S) development MGL songs
  (tests/fixtures/mgl/genres) under main-01, main-02, main-03 and main-15 on a planted root (so the related-pair
  sensitivity runs), seeds 31300000 and 31300001; E11 (S) development songs under main-01 and main-02 with committed
  test sidecars (tests/evidence/entries/m6/fixtures/sidecars, written from each song's header), POOL_SIZE 4, SEED_BASE
  31400000; E10 (D) development songs under main-01..03 with the same committed sidecars (genres in the frozen map),
  seeds 31500000..31500002. Class I is not used for E10: a full run would compute a statistic on registered songs.
- Q: What is the not_run failure-path case? → A: the runner's not_run record for the entry selected on a planted root
  with a missing predecessor, compared old and new.
- Q: What happens if C28 or C29 is not on main when implementation starts? → A: E09 and E10 proceed; only the E11
  tasks wait (a divergence note in the branch, not a blocker for the group); E11 is never ported against a pre-C28/C29
  oracle.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - E09 seed variance as a step list (Priority: P2)

The research lead runs E09 through the repository runner. Today scripts/experiments/e09/analysis.py (141 lines) copies
the 24 R6-004 plans into a pool, calls `studio lab rank --ranker composite --compile-seed S` once per seed (20 seeds)
and `studio metrics --seeds S` per plan and seed, and computes the composite ICC(1) with a brief-cluster bootstrap
interval, per-metric ICC and seed SD, the seed-insensitive briefs, a labelled sensitivity without main-03 and main-15,
and the outcome (support when the composite ICC is at least 0.5). After the migration the script is a step list over
the same calls and the E09 command of `mg_evidence entry` computes every record.

**Why this priority**: E09 is a check (no p); it tells the reader how much of the composite is seed noise.

**Independent Test**: on synthetic inputs (class S: development MGL songs under the R6-004 names on a planted root,
seeds on no registered list, reduced briefs and seeds) old and new give identical per-metric.json and result.json.

**Acceptance Scenarios**:

1. **Given** the synthetic inputs and the slot's binaries, **When** old and new run in dry mode, **Then** per-metric.json
   and result.json are byte-identical and the calls are the same in argv, order and count (seed outer, brief inner).
2. **Given** planted replies (brief-dominated, seed-dominated, constant, a crashed rank call, a crashed metrics call, a
   missing command), **When** E09 runs, **Then** both give the same outcome, reason, coverage and secondary.
3. **Given** the seed list, **When** the step list runs, **Then** every rank and metrics call carries exactly one seed
   from the list in list order, a brief counts as seed-insensitive only when all listed seeds were observed with one
   value, and the coverage has one row per brief and seed (pinned: seed list handling).

### User Story 2 - E11 selection census as a step list on C28 pools (Priority: P1)

E11 ranks 48 pools (24 songs x seed blocks a and b of 32 engine seeds) with the four rankers of `studio lab rank`
(pareto, composite, chebyshev, sweep) and records per pool each ranker's top-pick pass value (the plan-level adherence
result), whether the top picks differ, the share of missing objective values, Kendall tau-b per objective pair, the
conflict diagnostic, and the composite's top 3 that are non-dominated beside the random-ranking expectation. After the
migration the step list makes the adherence call and the four rank calls per pool through C28's pool form of `studio
lab rank` (each candidate realised at its own seed), and the E11 command computes the census with the C29-fixed
missing-objectives rule.

**Why this priority**: E11's census feeds the paper's selection figures and the paid supplement's selection arm.

**Independent Test**: on synthetic pools (class S: development songs under the R6-004 names with test-written
sidecars, a seed base on no registered list, reduced songs and pool size) old and new give identical result.json.

**Acceptance Scenarios**:

1. **Given** the synthetic pools on a planted root, **When** old (the C28/C29 revision) and new run, **Then** result.json
   is byte-identical and each pool has exactly four rank calls, one per ranker in the order pareto, composite,
   chebyshev, sweep (pinned: four rankers over each pool).
2. **Given** a rank reply without the `objectives` key, **When** E11 runs, **Then** both give the C29 runner failure (a
   technical failure naming the key and file); **Given** an empty `objectives` list, **Then** both report it as is.
3. **Given** a pool with a file that does not compile, **When** the rank call runs, **Then** the reply reports it and
   excludes it (C28) and both sides record the same census for that pool.
4. **Given** a catalog without `lab rank`, an excluded rank call or a missing ranking, **When** E11 runs, **Then** both
   give the same not_estimable record with one coverage row per pool and ranker.
5. **Given** a research paper-figures file that differs from the census, **When** E11 runs, **Then** both give contrary
   with the same differences; without the file both give support.

### User Story 3 - E10 composite exploitation probe as a step list (Priority: P1)

E10 searches each song and seed with four arms of the legacy `midigenesis campaign` (start, random search, unguarded
and guarded campaigns; every search arm spends 24 evaluations), scores each job's best MIDI with `studio adherence`,
counts exploit events (composite above the start's and pass rate below it) and tests the per-song share of unguarded
minus random (one-sided exact Wilcoxon, Hodges-Lehmann shift with a percentile bootstrap interval), the guarded minus
random secondary and guarded versus unguarded (exact McNemar), and writes the C13 raw table. After the migration the
campaign configurations come from the E10 command, the step list makes the same legacy and studio calls, and the E10
analysis computes cells.json, raw.json and result.json.

**Why this priority**: E10 is a primary (Holm family in R6-090); it is the composite-exploitation evidence.

**Independent Test**: on development inputs (class D: development MGL songs under the R6-004 names with committed
test sidecars, seeds on no registered list, three songs) old and new give identical campaign configurations,
cells.json, raw.json and result.json.

**Acceptance Scenarios**:

1. **Given** the development inputs and the slot's binaries, **When** old and new run in dry mode, **Then** the four
   campaign configurations, cells.json, raw.json and result.json are byte-identical and the legacy and studio calls are
   the same in argv, order and count.
2. **Given** the arm settings, **When** the configurations are written, **Then** random search, unguarded and guarded
   each spend 24 evaluations and start spends 1 (pinned: random-search arm budget equality).
3. **Given** planted campaign results and adherence replies (an exploiting unguarded arm, equal arms, random search
   exploiting more, guards exploiting more, a crashed job, a missing guard switch, a missing adherence command), **When**
   E10 runs, **Then** both give the same outcome, reason, notes, coverage and raw table.

### User Story 4 - Evidence the research lead checks at merge (Priority: P2)

Per entry: the equivalence report (inputs, classes, per-field verdicts), the failure-path cases, the constants census,
the required-versus-optional key census, the pinned-behaviour tests, the proposed path-map rows and `freeze --check`.

**Why this priority**: a group with any different field or an input outside the allowed classes is returned before
merge.

**Independent Test**: read equivalence/e09.md, e11.md and e10.md and run the named CTests.

**Acceptance Scenarios**:

1. **Given** the merged branch, **When** `research.r7_equiv_e09`, `research.r7_equiv_e11`, `research.r7_equiv_e10`,
   `research.r6_e09`, `research.r6_e11` and `research.r6_e10` run, **Then** they pass and `freeze --check` prints OK.
2. **Given** a result with an `overrides` block, **When** it is checked as registered, **Then** it is rejected; a
   registered-mode run asking for the override test mode is refused.
3. **Given** an equivalence verdict planted as failing, **When** the equivalence CTest runs, **Then** the test fails.

### Edge Cases

- A recorded file unlisted, from another run id, missing or with a different sha256, or no listing: the analysis
  refuses with the MG-909 reason and a technical-failure record.
- An extra, missing, reordered or changed call against the expected call plan: reported by the call-log check.
- E09: a rank or metrics call that times out, crashes or exits non-zero excludes `lab rank|<seed>` or
  `metrics|<brief>|<seed>` (`timeout` / `crash exit N`), the brief's composite cells for that seed become
  `excluded:timeout` / `excluded:exit N`; a non-finite or boolean score is unknown (`no_score`); a metric with fewer
  than 2 briefs holding 2 known values, or with all values equal, gets the old reason text and a null ICC.
- E11: a rank call that times out or crashes excludes `<pool>|<ranker>`; a non-zero exit or an empty or non-list order
  is `missing_output`; an adherence call without an envelope excludes `<pool>|adherence` and leaves the top-pick pass
  unknown; an unknown objective sense makes the old code raise (KeyError): the new technical-failure record keeps that
  unit class (condition 5); a tau over fewer than two complete pairs is null.
- E11: the discordant count is 0 by construction (every ranker's top pick carries the plan-level pass value); it is
  reported descriptively and its rule is not changed.
- E10: a job without a readable result.json or best.mid excludes `<arm>|<song>|<seed>` (`... (no job result)`); a
  failed adherence call excludes `adherence|<arm>|<song>|<seed>`; a cell without composite or known adherence field is
  `unknown: ...`; a song with any non-observed cell drops out of the complete-case set (and is a technical failure in
  the raw table at every seed); fewer than 2 complete songs is not_estimable; no non-zero difference gives null with
  p = 1; a job that ran a different number of generations is listed and noted.
- A recorded studio result that lacks a required key: technical failure (exit 5) naming the key and the recorded file
  (no default, no dropped row); an optional key (per the emitter citation) keeps the old default; an empty value the
  product emitted is kept as is.
- Where an old entry raised, the new technical-failure record matches the class of unit the old raise produced
  (condition 5): a crash never becomes an excluded unit and an excluded unit never becomes a crash.
- No registered entry runs on registered inputs in this feature; prompt_attributes.json is never opened by E11 or its
  rank calls; the holdout, its backup and the sealed briefs are never read; any search under out/ or the repository
  root prunes out/r6-holdout first.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: scripts/experiments/e09, e11 and e10 analysis.py MUST each become a plain step list of 50-120 lines that
  keeps the runner interface (`analyze(ctx)`) and contains no scoring, statistics, census, classification, tally or
  configuration-building code; a source check fails on a planted statistics or tally function in any of them. Copying
  argv input files (E09 pool copies, E11 pool files as the C28 form requires) stays allowed.
- **FR-002**: E09 MUST keep the old studio calls with the same argv, order and count: the catalog check, then per seed
  in SEEDS order one `lab rank --pool POOL --ranker composite --compile-seed S` and per brief in BRIEFS order one
  `metrics --input SONG --seeds S`.
- **FR-003**: The E09 analysis MUST compute every record as the old script: the composite score per brief (id without
  `.mgl`, finite numbers only), the objectives of the first observed rank reply, metric values per brief and seed,
  per-metric rows (known count, briefs used, seed SD from the within-brief mean square rounded to 9 places, ICC from
  `icc1` with one resample rounded to 9 places, the old reason texts), per-metric.json, the seed-insensitive briefs,
  the secondary counts, the coverage, the composite ICC(1) with its brief-cluster bootstrap interval (resamples and
  seed as stats.py defaults), the related-pair sensitivity, and the outcome (not_estimable on missing commands,
  unobserved cells or an undefined ICC; support at ICC >= 0.5; contrary otherwise) with the old reason and note texts.
- **FR-004**: E11 MUST keep the old studio calls as they stand at the oracle revision, which contains chores C28 and
  C29: the catalog check, per pool the `adherence --plan SONG --brief SIDECAR --input SONG` call and one `lab rank` call
  per ranker in RANKERS order on the pool in C28's form (plan plus seed list or repeated `--compile-seed`, each
  candidate realised at its own seed, a non-compiling file reported and excluded, ties to the lowest seed).
- **FR-005**: The E11 analysis MUST compute every record as the old script with the C29 rule: a rank reply missing the
  `objectives` key is a technical failure naming the key and the recorded file (exit 5); an empty `objectives` list is
  reported as is; per pool the top-pick pass per ranker (plan-level adherence), discordant, missingness (6 places),
  Kendall tau-b per objective pair over complete pairs (null when undefined, 6 places), conflict, the composite's top 3
  non-dominated count, the random expectation; the by-ranker rates, the discordant count and estimate (reported
  descriptively; 0 by construction), conflict pools, the top-3 totals, the paper comparison, the coverage and the
  outcome (not_estimable on a missing command or any unobserved cell; contrary when paper figures differ; support
  otherwise) with the old reason texts.
- **FR-006**: E11 and its rank calls MUST never open scripts/experiments/prompt_attributes.json: the analysis reads only
  listed files, and a test fails if the run listing, any argv or the step list names it (C28 guarantees the rank side).
- **FR-007**: The E11 paper figures (an optional `paper_figures.py` beside the step list, research-owned) MUST be read by
  the step list as data and passed in steps.json; the analysis compares them exactly as the old script did.
- **FR-008**: E10's campaign configurations MUST come from the E10 command and be byte-identical to the old ones: the
  request per song and seed from the sidecar (title, preset from the frozen genre map, seed, tempo, key with the tonic
  map and lowercase scale, metre, form), the jobs in song-then-seed order and each arm's evolution settings.
- **FR-009**: E10 MUST keep the old calls with the same argv, order and count: the studio catalog check, the legacy
  `--help`, per arm in ARMS order one legacy `campaign CFG --dir RUN --guard on|off`, then per song and seed with a
  readable job result and best.mid one `adherence --plan SONG --brief SIDECAR --score BEST` call; kept songs go through
  the runner's song keeping as today.
- **FR-010**: The E10 analysis MUST compute every record as the old script: cells (composite, pass rate over known
  boolean fields, known, passes, generations run, flagged, status), the complete-case songs, exploit events, per-song
  shares, the primary (unguarded minus random: one-sided exact Wilcoxon, Hodges-Lehmann with the percentile bootstrap
  at stats.py defaults, MDE scaled to the non-zero differences), the guarded-random secondary, the exact McNemar,
  mean changes, flagged totals, the C13 raw table (raw.json, unguarded minus random per song and seed, dropped songs
  as technical failures), cells.json, coverage with the generations mismatch, and the outcome (not_estimable,
  null, support, contrary) with the old reason and note texts.
- **FR-011**: The E10 random-search arm budget MUST be pinned: random search, unguarded and guarded spend 24
  evaluations each (population 24 x 1 batch; 8 + 4 x 4) and start spends 1, read from `describe` and from the written
  configurations.
- **FR-012**: Every studio and legacy call MUST go through the runner's recording step (MG-909), listed with run id,
  path, sha256, argv and exit code; E10's legacy job result.json files that the analysis reads are listed with their
  sha256; the call-log check reports an extra, missing, reordered or changed call.
- **FR-013**: Each analysis MUST read only recorded files listed in the same run's listing whose sha256 matches,
  refusing otherwise with `recorded.no_manifest`, `recorded.unlisted`, `recorded.other_run`, `recorded.missing` or
  `recorded.hash_mismatch` and a technical-failure record.
- **FR-014**: Each entry's registered constants MUST have one source reported by `describe` (E09: BRIEFS, SEEDS, SONGS,
  RELATED_DROP, THRESHOLD; E11: RANKERS, SONGS, BLOCKS, POOL_SIZE, SEED_BASE, SENSE_DIRECTION and the pool list; E10:
  SONG_IDS, SEEDS, SONGS, SIDECARS, GENRE_PRESET, TONIC, CAMPAIGN, ARMS, SEARCH_ARMS, MDE_D, MDE_N, DEVIATIONS); step
  lists and new tests read constants only from it.
- **FR-015**: Overrides MUST exist only in a test mode that writes an `overrides` block into the result and the run
  manifest; the runner refuses the mode in registered mode and the registered result check rejects a result carrying
  `overrides`, with one planted case each per entry.
- **FR-016**: tests/r6/e09, e11 and e10 test files MUST be pointed at the pre-migration analysis exported by
  `mg_evidence equiv export --old-rev` with a diff that changes only the load path; new tests MUST cover each pinned
  behaviour (E09 seed list handling; E11 four rankers over each pool; E10 random-search arm budget equality) and each
  assertion of the old test that concerns moved logic.
- **FR-017**: The equivalence comparison MUST be mechanical (`mg_evidence equiv`), with the same overrides on both
  sides (new `--test-overrides`, old a test-only shim, old scripts unedited), the merge-base oracle and the runner's
  missing-predecessor not_run case, only on the classes the rows allow: E09 S, E11 S, E10 D, plus P planted cases on
  those inputs; never registered mode, the holdout, its backup or the sealed briefs, and estimates on S or D inputs are
  never written into a summary, message or report.
- **FR-018**: The feature MUST deliver docs/lab/engineering/rounds/round7/equivalence/e09.md, e11.md and e10.md: oracle
  sha (for E11 a revision containing C28 and C29), inputs and classes, per-field verdicts, failure-path records,
  constants census, required-versus-optional key census, code-identity fields that may differ and proposed path-map
  rows.
- **FR-019**: Every field the analyses read from studio or legacy output MUST appear in at least one fixture captured
  from the real binaries on a D or S input; a key-presence test fails if an analysis reads a key no real capture
  contains.
- **FR-020**: Every key the analyses and step lists read from studio or legacy output MUST be classed from the
  product's emitter (equivalence condition 10), never by judgement. Required: a missing one is a technical-failure
  record with exit 5 naming the key and the recorded file, no default and no dropped row; in a run of record it stops
  the run for a fix and rerun and is never an exclusion. Optional: the contract lists it with the src file:line of the
  omitting path and the condition, and the new code keeps the old default exactly. Each equivalence report lists every
  old silent default as required or optional with its citation; the per-field comparison runs on real-shaped inputs
  that carry every required key. Each entry gets one planted missing-key case on a required key.
- **FR-021**: Where an old entry raised, the new technical-failure record MUST match the unit class the old raise
  produced (condition 5); one planted case per entry shows it (E09 an unreadable source song when copying the pool;
  E11 an unknown objective sense; E10 a sidecar without the `key` field).
- **FR-022**: Any CTest that runs an `mg_evidence` verdict MUST print its OK line only on an ok outcome and set a
  `FAIL_REGULAR_EXPRESSION` on a failing verdict; each equivalence CTest has a planted failing-verdict case that makes
  it fail.
- **FR-023**: Entry text, claim-table rules, the multiplicity registry, decision-rules.md and the pre-run rows MUST stay
  byte-unchanged and `freeze --check` MUST pass.
- **FR-024**: CTest MUST register `research.r7_equiv_e09`, `research.r7_equiv_e11`, `research.r7_equiv_e10` and keep
  `research.r6_e09`, `research.r6_e11` and `research.r6_e10` passing, plus the guards
  `research.r7_equiv_e09_failing_verdict`, `research.r7_equiv_e11_failing_verdict` and
  `research.r7_equiv_e10_failing_verdict`, each passing only because its planted failing verdict fails the wrapped
  check (FR-022).
- **FR-025**: The feature MUST make no provider or paid call and MUST keep the Qt-free core rule.

### Key Entities

- **Composite cell** (E09): brief, seed, status (observed, no_score, excluded:...), score.
- **Metric row** (E09): id, known, briefs_used, icc, seed_sd, reason.
- **Pool** (E11): id `<song>-<block>`, song, seeds (32 per block from the seed base); **cell**: pool, ranker, status,
  missing objectives count; **pool row**: top_pass per ranker, discordant, missingness, kendall, conflict,
  composite_top3_nondominated, random_expected.
- **Campaign configuration** (E10): schema, version, name, evolution settings, jobs [{id, evolutionSeed, request}].
- **Cell** (E10): song, seed, arm, composite, pass_rate, known, passes, generations_run, flagged, status, event.
- **Recorded input**, **steps file**, **constants description**, **equivalence report** as in the shared design.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: The three scripts are 50-120 lines each with zero scoring, statistics, census, classification or
  configuration-building functions.
- **SC-002**: 100% of compared fields on the allowed inputs are identical or within the Track B tolerance where only
  floating-point order differs; 0 fields different.
- **SC-003**: Per entry 3 of 3 failure-path cases match old and new; 5 of 5 recorded-input refusals and the extra and
  reordered call cases give their record; 1 of 1 planted missing-key case fails with a diagnostic naming the key and the
  file; 1 of 1 planted raise case keeps its unit class.
- **SC-004**: 100% of registered constants of each entry appear in `describe` with the old value; 2 of 2 planted
  override cases per entry are refused.
- **SC-005**: Each pinned behaviour has its own passing test (E09 seed list, E11 four rankers per pool, E10 budgets 24,
  24, 24 and 1); prompt_attributes.json is named 0 times in any run listing or argv; the named tests pass, each
  equivalence test fails on its planted failing verdict, and `freeze --check` passes.

## Assumptions

- MG-907 (equivalence tool), MG-909 (recording step), MG-899 (ICC, cluster bootstrap), MG-901/902 (Wilcoxon,
  Hodges-Lehmann, percentile bootstrap, McNemar, Kendall tau-b) and MG-900 are on main; MG-904's raw-table port is used
  if present (else ported in the shared entry code, design D4). Implementation waits for M1's shared entry files.
- E11's implementation and its oracle wait for chores C28 and C29 on main; the E09 and E10 parts do not.
- The shared M1 design D1-D9 and MG-945's M6 test folder apply.
- docs/lab/round6/experiments-path-map.md is research-owned; rows are proposed in the equivalence reports.
