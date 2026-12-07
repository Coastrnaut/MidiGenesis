# Feature Specification: Migrate E03 and E64 to the CLI with equivalence proofs (MG-938)

**Feature Branch**: `feat/mg-938-939-migration-wave3` (Round 7 group M3; spec folder `938-mg-938-migrate-e03-e64-to-cli`)

**Created**: 2026-12-07

**Status**: Draft

**Input**: User description: "MG-938: migrate E03 parameter adherence and E64 metric null control and graded
perturbations to the CLI with their equivalence proofs (round7-plan.md MG-938; research equivalence-checklist.md rows
E03 and E64, section 1 conditions 1-9, section 5.5, row O10; shared M1 design D1-D9)."

## Clarifications

### Session 2026-12-07

Autonomous run: each answer is the recommended default, recorded as a reversible lead decision (no question asked).

- Q: Which revision is the oracle for the old side of the comparison? → A: the merge-base of the group branch before
  the first script rewrite commit, exported with `mg_evidence equiv export --old-rev`; the report names its sha.
- Q: How does the E03 analysis read the realised notes when it may read only recorded studio results? → A: one declared
  `studio smf dump --input <cell song.mid> --notes` call per observed cell, recorded like every other call; the dump's
  notes, track names, ppq and input sha256 give the measures and the dead-zone byte identity. The realised files are
  never read by the analysis directly.
- Q: How do the old and new sides run the bounded dry runs when the old script has no override mechanism? → A: both
  sides get the same overrides (SONGS, SEEDS and, for E03, the parameter grids reduced to the same levels): the new side
  through `--test-overrides`, the old side through a test-only shim that sets the same module constants before
  `analyze(ctx)`; the old script file is never edited. Registered values are compared in the constants census.
- Q: What is the not_run failure-path case for E03 and E64? → A: the runner's not_run record when the entry is selected
  on a planted root with a missing predecessor result (the runner decides, before analyze), compared old and new.
- Q: How does the E64 writer identity get the first SMF's notes? → A: a declared `studio smf dump --input smf1.mid
  --notes` call; the step list writes its notes list unchanged to the `--from` file of `studio smf write --like
  smf1.mid`, so the written identity equals the old `smf.write(rebuild(song, notes(song)))` byte for byte.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - E03 runs as a short step list over the CLI and gives the same record (Priority: P1)

The research lead (and the run of record after the MG-769 freeze) runs E03 parameter adherence through the repository
runner. Today scripts/experiments/e03/analysis.py edits plans, reads MIDI, computes ranks, tests and the outcome in
Python (302 lines). After the migration the script is a plain list of steps: it sets each parameter through
`studio plan set`, realises each cell with the same `studio export --format mid --seed S` call as today, records every
studio result through the runner's recording step (MG-909) and hands the recorded files to the E03 analysis command
of `mg_evidence entry`, which computes the measures, the per-song Spearman rho, the primary and secondaries and the
outcome exactly as the old script did.

**Why this priority**: E03 is one of the 17 primaries; its result must not move because the code moved.

**Independent Test**: on development plans (the MG-894 ENERGY fixtures and other non-R6-004 dev plans) and synthetic
cases from non-registered seeds, placed on a planted root, run the old script (exported from the oracle revision) and
the new step list; `mg_evidence equiv` reports every field identical or within the Track B tolerance.

**Acceptance Scenarios**:

1. **Given** a planted root with development plans under the E03 song file names and the test-mode overrides for the
   song list and seeds, **When** old and new run in dry or mock mode, **Then** result.json, per-song.json, the kept
   songs and the manifest input hashes are byte-identical (or within Track B tolerance where only floating-point
   order differs) and outcome, estimate sign, p, Holm input, units counted and coverage records match.
2. **Given** a build without `studio export`, **When** E03 runs, **Then** both give the same not_estimable record
   with the `no_export_command` coverage.
3. **Given** one planted crash of an export call, **When** E03 runs, **Then** both list the same excluded cell and the
   same not_estimable coverage record.
4. **Given** adjacent grid levels whose realisations are byte-identical, **When** E03 runs, **Then** both report the
   same dead zones, no-effect shares and RT-C16-2 verdicts (upheld above share 0.25).

### User Story 2 - E64 runs as a short step list over the CLI and gives the same record (Priority: P1)

E64 (metric null control and graded perturbations) becomes a step list: `metrics card --all` once, perturbations.json
with the frozen format-loss rule written before any arm, per song the project and SMF round trips with the old
`export` and `analyze --all` calls, the writer identity written by `studio smf write`, the nine graded perturbations
written by `studio lab perturb` (displace, transpose-top, jitter at strength 1-3, seed base plus song number), and the
E64 analysis command computing moved metrics, format loss, graded secondaries, unexpected movers and the outcome.

**Why this priority**: E64 guards that the registered metrics do not move on lossless round trips; a silent change
would invalidate metric-based claims.

**Independent Test**: on synthetic songs from non-registered seeds placed on a planted root (the E64 row allows S
only), old and new give identical perturbations.json, cells.json, result.json and kept songs.

**Acceptance Scenarios**:

1. **Given** synthetic songs on a planted root, **When** old and new run, **Then** perturbations.json (including its
   sha256 carried into the result), cells.json, result.json and the kept songs are byte-identical.
2. **Given** a planted metric that moves on the SMF-to-SMF round trip, **When** E64 runs, **Then** both give outcome
   contrary naming that metric with the same crossings.
3. **Given** a song with no pitched voice, **When** the displace and transpose-top perturbations run, **Then** both
   record those cells as not_applicable.
4. **Given** a build without `studio metrics card --all`, **When** E64 runs, **Then** both write the
   "unknown only" card-inputs status and decide format loss on unknown values alone.

### User Story 3 - Evidence the research lead checks at merge (Priority: P2)

The research lead checks, per entry, the equivalence report (inputs and classes, per-field verdicts), the failure-path
cases, the constants census, the pinned-behaviour tests and the proposed path-map rows, and that `freeze --check`
passes.

**Why this priority**: the checklist (section 4) returns a group with any different field or an input outside the
allowed classes before merge.

**Independent Test**: read docs/lab/engineering/rounds/round7/equivalence/e03.md and e64.md and run
`ctest -R "^(research\.r7_equiv_e03|research\.r6_e03|research\.r7_equiv_e64|research\.r6_e64)$"`.

**Acceptance Scenarios**:

1. **Given** the merged branch, **When** the four named tests run, **Then** they pass, and `freeze --check` prints OK.
2. **Given** a result carrying an `overrides` block, **When** it is checked as a registered result, **Then** it is
   rejected; **Given** a registered-mode run asking for the override test mode, **Then** the runner refuses it.

### Edge Cases

- A recorded file that is not listed, belongs to another run id, is missing or has a different sha256, or a run with
  no recorded listing: the analysis refuses with the MG-909 reason and a technical-failure record.
- An extra, missing, reordered or changed studio call against the expected call plan (old calls plus the declared new
  ones): the call-log check reports the first differing position and its kind.
- E03: a measure that is absent on an observed realisation (no notes, no channel-9 notes for velocity, no off-beat
  probe notes for swing) gives status `no_measure`; an undefined rho is recorded as 0.0 with `undefined: true`.
- E03 under the registered fallback (`fallback_active`): the sign test replaces the Wilcoxon test, with the
  `E03.sign.<param>` secondary ids.
- E03 MDE not reached up to shift 5: estimate 5.0 with the lower-bound note.
- E64: the chain of null-control calls stops at the first unobserved step and the nine perturbation cells are
  `not_reached`; a writer identity that moves a metric marks all nine cells `writer_moved`.
- E64 on a build without `studio analyze` or `studio export`: not_estimable with a `no_command` coverage row for
  every planned cell (null and nine perturbation cells per song), as today.
- A recorded studio result that lacks a required key: technical failure (exit 5) naming the key and the recorded file
  (no default, no dropped row); an optional key (per the emitter citation) keeps the old default; an empty value the product emitted (empty list, null, empty string) is kept as is.
- No registered entry runs on registered inputs in this feature; the R6-004 songs are not used for E03 (D and S only)
  or E64 (S only).

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: scripts/experiments/e03/analysis.py and scripts/experiments/e64/analysis.py MUST each become a plain
  step list of 50-120 lines that keeps the runner interface (`analyze(ctx)` returning the result) and contains no plan
  editing, MIDI reading or writing, perturbation, ranking or statistics code; a source check fails on a planted
  statistics, MIDI or plan-editing function in either script.
- **FR-002**: E03 plans MUST come from `studio plan set` (the parameter and level; the interaction arm's ENERGY level;
  the probe track exactly where the old edit added it: always for swing, for velocity only when the plan has no drum
  track), and each edited plan MUST equal the old edit byte for byte on every compared input.
- **FR-003**: E03 realisation MUST keep the old `export --input PLAN --format mid --out DIR --seed S` call per cell
  with the same argv, order and count per unit (24-song grid order: song, parameter, level, seed, then the 3 x 3
  interaction arm); each observed cell's SMF MUST be read through one declared `studio smf dump --notes` call, and the
  measures MUST be computed from that recorded dump as the old script did
  (density note count, energy mean velocity, velocity mean channel-9 velocity, swing mean off-beat fraction on the
  E03_SWING track, TENSION per pitched track distinct onsets, mean pitch and mean velocity with the MG-673 index).
- **FR-004**: The E03 analysis command MUST compute every estimand, unit, arm, seed, test, MDE, outcome branch and
  not_estimable rule as the old script: per-song Spearman rho over levels x seeds (rounded to 9 places, undefined as
  0.0), per parameter the one-sided exact Wilcoxon signed-rank of rho - 0.9 (sign test under the registered fallback),
  the intersection-union p (largest of five), the percentile bootstrap interval of the median, the five sign-flip
  permutation secondaries, the MDE search (joint power 0.8 at alpha 0.05, bound 5.0), dead zones and shares, RT-C16-2
  (share above 0.25), the TENSION x ENERGY coefficient with its bootstrap row, per-song.json, the C13
  raw-table-not-representable reason, and the outcome rule (not_estimable with coverage, contrary, support, null with
  its reason text).
- **FR-005**: E64 MUST keep the old studio calls with the same argv, order and count per song (`metrics card --all`
  once; per song `analyze --all` on the plan, `export` as mgproj, SMF, SMF again, `analyze --all` on the project and
  both SMF files, on the writer identity and on each observed perturbation). The writer identity MUST come from
  `studio smf write` and the perturbations from `studio lab perturb` with the registered kinds, strengths and seed
  (seed base 20261203 plus the song number); each written file MUST equal the old file byte for byte on every
  compared input. The writer identity's notes come from a declared `studio smf dump --notes` call on the first SMF.
- **FR-006**: perturbations.json (seed base, RNG rule, the three kinds with strengths, descriptions and expected
  metrics, and the format-loss rule with the card-input pattern, fields and card list or its unknown-only status)
  MUST be written before any arm runs, byte-identical to the old file, and its sha256 MUST be carried into the result
  and cells.json as today.
- **FR-007**: The E64 analysis command MUST compute moved metrics per crossing, format loss (unknown at the plan-to-SMF
  crossing or named by the card list), the primary (distinct metrics with a violation on any song), the graded
  secondaries (per kind and expected metric the songs with all three levels, the monotone count and share, Spearman of
  level against |change| rounded to 6 places), unexpected movers, writer movers, coverage, cells.json and the outcome
  (contrary on any violation, else not_estimable when a cell is not observed, else support).
- **FR-008**: Every studio call MUST go through the runner's recording step (MG-909): each result recorded to a file
  and listed with run id, path, sha256, argv and exit code; the new calls (plan set, smf write, lab perturb and any
  read call the analysis needs) MUST be declared in each entry's expected call plan; an extra, missing, reordered or
  changed call MUST be reported by the call-log check.
- **FR-009**: Each analysis command MUST read only recorded files listed in the same run's listing whose sha256
  matches, refusing a run with no listing, an unlisted file, a file from another run id, a missing file or a hash
  mismatch with the MG-909 reasons (`recorded.no_manifest`, `recorded.unlisted`, `recorded.other_run`,
  `recorded.missing`, `recorded.hash_mismatch`) and a technical-failure record.
- **FR-010**: Each entry's registered constants MUST have one source reported by `describe` (E03: SONGS, SEEDS,
  SONG_DIR, GRID, PARAMS with the velocity levels, CROSS, THRESHOLD, ALPHA, DEAD_ZONE_UPHELD, the probe tracks,
  DRUM_CHANNEL, the raw-table reason; E64: SONGS, SEED, SONG_DIR, DRUM_CHANNEL, CARD_INPUT, KINDS); the step lists and
  new tests read constants only from it.
- **FR-011**: Overrides of registered constants MUST exist only in a test mode that writes an `overrides` block into
  the result and the run manifest; the runner MUST refuse the mode in registered mode and the registered result check
  MUST reject a result carrying `overrides`, with one planted case each.
- **FR-012**: tests/r6/e03/test_e03.py and tests/r6/e64/test_e64.py MUST be pointed at the pre-migration analysis
  exported by `mg_evidence equiv export --old-rev` with a diff that changes only the load path and no assertion; new
  tests MUST cover each pinned behaviour (E03: ENERGY on non-R6-004 fixtures, deviation-log row 38; E64: the
  card-inputs format-loss rule fixed before the arms, edec00ca4) and the T3 assertions that concern them.
- **FR-013**: The equivalence comparison MUST be mechanical (`mg_evidence equiv`) and use only the allowed classes
  (E03: D non-R6-004 ENERGY and dev plans, S synthetic from non-registered seeds, P planted; E64: S and P on S); never
  registered mode, the R6-004 songs, the holdout, its backup or the sealed briefs; estimates on S inputs are never
  written into a report or message; each dry run is bounded (at most 3 songs x 2 seeds, with reduced grids only where
  the comparison is between old and new under the same overrides: new side `--test-overrides`, old side a test-only
  shim setting the same constants, the old script unedited); the oracle is the merge-base revision before the first
  script rewrite, named in the report; the not_run case is the runner's record for a missing predecessor.
- **FR-014**: The feature MUST deliver docs/lab/engineering/rounds/round7/equivalence/e03.md and e64.md: inputs and
  classes, per-field verdicts, the failure-path records (one technical failure, one not_estimable, one not_run), the
  constants census (constant, old value, new value, identical), the code-identity fields that may differ, and the
  proposed path-map rows (old path, new command, commit, test names) for research to copy into the research-owned
  path map.
- **FR-015**: Every field the analyses read from studio output MUST appear in at least one fixture captured from the
  real studio on a D or S input; a key-presence test fails if an analysis reads a key the real output never emits.
- **FR-016**: Entry text, claim-table rules, the multiplicity registry, decision-rules.md and the pre-run rows MUST
  stay byte-unchanged and `freeze --check` MUST pass; entry text naming old paths is not edited.
- **FR-017**: CTest MUST register `research.r7_equiv_e03` and `research.r7_equiv_e64` (pinned tests, refusals,
  describe, overrides, key presence, equivalence on the allowed inputs) and keep `research.r6_e03` and
  `research.r6_e64` passing.
- **FR-018**: Every key the analyses and step lists read from studio output MUST be classed from the product's emitter
  (equivalence condition 10, research ruling 2026-12-07), never by judgement. Required (the emitter writes it on every
  path): a missing one is a technical-failure record with exit 5 naming the key and the recorded file, no default and no
  dropped row; in a run of record it stops the run for a fix and rerun and is never an exclusion. Optional (the emitter
  can omit it): the contract lists it with the src file:line of the omitting path and the condition, and the new code
  keeps the old script's default value for it exactly. An empty value the product emitted is reported as is. Each
  equivalence report lists every old silent default as required (a declared, rule-driven difference seen only on
  planted missing-key inputs) or optional (default kept, with the emitter citation); the per-field comparison runs on
  real-shaped inputs that carry every required key. Each entry gets one planted missing-key case on a required key.

### Key Entities

- **Cell** (E03): parameter, song, level (or T/E pair), seed, status, realised SMF sha256, measured value.
- **Unit row** (E03): parameter, song, rho, undefined flag, probe flag, dead zones, pairs.
- **Cell** (E64): song, arm (null or kind-level), status, moved lists per crossing, format loss, notes changed,
  per-metric change.
- **Recorded input**: a studio result file listed in the run's recorded listing (MG-909).
- **Steps file**: the step list's map from recorded call numbers to unit, arm, level and seed (shared design D2).
- **Constants description**: the registered constants reported by `describe`.
- **Equivalence report**: inputs, classes, per-field verdicts, failure paths, constants census, path-map proposals.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: Both scripts are 50-120 lines and contain zero statistics, MIDI, plan-editing or perturbation functions.
- **SC-002**: 100% of compared fields on the allowed inputs are identical or within the reproduction-rules tolerance
  (floating-point order only); 0 fields are different.
- **SC-003**: Per entry, 3 of 3 failure-path cases give the same records old and new, and 5 of 5 recorded-input
  refusal cases plus the extra and reordered call cases give their record; 1 of 1 planted missing-key case fails with
  a diagnostic naming the key and the file.
- **SC-004**: 100% of registered constants of each entry appear in `describe` with the old value; 2 of 2 planted
  override cases per entry are refused.
- **SC-005**: Each pinned behaviour has its own passing test; the four named tests pass and `freeze --check` passes.

## Assumptions

- MG-907 (equiv comparator and export) and MG-909 (recording step, refusals, call-log check) are on main before
  implementation; MG-917/918/919 (`studio smf`, `plan set`, `lab perturb`, `smf write`) and the statistics features
  MG-899/901/902 are on main. MG-907/909 are on main since 4b6e6d62c;
  implementation waits only for M1's shared entry files (pipelined Spec Kit rule).
- The shared design D1-D9 of M1 (specs/930-mg-930-migrate-e02-to-cli/research.md) applies: `mg_evidence entry
  describe|analyze`, steps.json, Python-compatible JSON, the merge-base oracle and planted roots.
- E03's old test-time seed list (the first three run seeds) and song list are overridden only in test mode for dry
  runs; registered values stay as frozen.
- The kept songs (owner 2026-12-05) stay under out/ with a sha256 index; only hashes are committed.
- docs/lab/round6/experiments-path-map.md is research-owned; this feature proposes its rows in the equivalence reports.
