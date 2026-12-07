# Feature Specification: Migrate E01, E07 and E44 to the CLI with equivalence proofs (MG-939)

**Feature Branch**: `feat/mg-938-939-migration-wave3` (Round 7 group M3; spec folder `939-mg-939-migrate-e01-e07-e44-to-cli`)

**Created**: 2026-12-07

**Status**: Draft

**Input**: User description: "MG-939: migrate E01 determinism census, E07 MIDI export roundtrip and E44 effective
number of metrics to the CLI with their equivalence proofs (round7-plan.md MG-939; research equivalence-checklist.md
rows E01, E07, E44, section 1 conditions 1-9, section 5.5, row O10, T3 row for tests/r6/e44; shared M1 design D1-D9)."

## Clarifications

### Session 2026-12-07

Autonomous run: each answer is the recommended default, recorded as a reversible lead decision (no question asked).

- Q: Which revision is the oracle for the old side of the comparison? → A: the merge-base of the group branch before
  the first script rewrite commit, exported with `mg_evidence equiv export --old-rev`; the report names its sha.
- Q: Where do E01's per-realisation hashes and pair identities come from, given the analysis reads only recorded
  results? → A: each hash is the `output.sha256` of the recorded `snapshot` result (checked equal to the file's sha256
  in a pinned test), and every compared pair (release with repeat, core-release, fp-fast-probe and each RT-C20-1
  perturbation) gets one declared `studio smf diff --what events` call whose `identical` and `first_difference` decide
  the mismatch row; the step list never compares bytes.
- Q: How do E07 and E44 obtain the R6-220 recorded-plan selection while no C++ corpus loader is on main? → A: if a
  C++ corpus selection command (G6, MG-913) is on main at implementation time the step list uses it; otherwise the
  step list keeps the one existing loader call (corpus.py, unchanged) to pick the plans and writes the selection
  (accepted plans in order, failures by arm, exclusions, missing sources) into steps.json, which the analysis reads;
  the loader's own migration stays with G6 (divergence note).
- Q: How do the old and new sides run the bounded dry runs when the old scripts have no override mechanism? → A: the
  same overrides on both sides (unit lists, seeds, for E44 resamples and shuffles): new side `--test-overrides`, old
  side a test-only shim setting the module constants before `analyze(ctx)`; old scripts unedited; E44's pinned 480-row
  test runs the full 24 x 5 x 4 design on development songs under planted names with reduced resamples only.
- Q: What is the not_run failure-path case? → A: the runner's not_run record for the entry selected on a planted root
  with a missing predecessor, compared old and new.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - E01 determinism census as a step list (Priority: P1)

The research lead runs E01 through the repository runner. Today scripts/experiments/e01/analysis.py compares SMF bytes,
finds the first differing event with the Python SMF reader and builds the census in Python (216 lines). After the
migration the script is a step list: per census unit and seed it makes the same `snapshot` calls in the four arms
(release, release-repeat, core-release through the Qt-free host, fp-fast-probe), the five RT-C20-1 perturbation calls
and the per-unit `metrics` calls; it asks `studio smf diff --what events` for the first difference of every pair that
differs; every result is recorded (MG-909) and the E01 analysis command of `mg_evidence entry` builds the hash tables,
mismatches, rates, RT-C20-1 and the outcome exactly as before.

**Why this priority**: E01 is the determinism check every other entry relies on.

**Independent Test**: on development plans (engine fixtures, non-registered) with test-mode overrides of the song
list and seeds, old and new give identical result.json, hashes-<config>.tsv and mismatches.json; the R6-004 songs are
used only as class I (realised-note hashes compared, no rate or outcome computed on them).

**Acceptance Scenarios**:

1. **Given** a planted root with development plans and the slot's binaries in every arm, **When** old and new run in
   dry mode, **Then** result.json, the hash tables and mismatches.json are byte-identical.
2. **Given** a planted byte difference between release and core-release, **When** E01 runs, **Then** both give
   contrary with the same mismatch row (sha256 pair, engine, first difference) and reason text.
3. **Given** no core-release binaries, **When** E01 runs, **Then** both give the same not_estimable `no_binaries`
   record; **Given** a catalog without `reproduce`, **Then** both give the same `missing reproduce` record.
4. **Given** the fp-fast-probe arm differs, **When** E01 runs, **Then** the outcome is unchanged and the fp identity
   secondary records it.

### User Story 2 - E07 export roundtrip census as a step list (Priority: P1)

E07 keeps per unit the `export --format package` call and the `snapshot` re-import; the exact event diff, onset/pitch
F1, tempo and metre identity and drop-report coverage come from a declared `studio smf diff --what notes
--drop-report` call; the recorded-plan secondary path keeps the R6-220 selection (X8 plans first); the E07 analysis
command builds units.json, roundtrip-paths.json, RT-C08-2, the fixed RT-C19-2 and MusicXML records and the outcome.

**Why this priority**: E07 guards that exported MIDI is what the studio realised.

**Independent Test**: on development plans and planted re-imports, old and new give identical units.json,
roundtrip-paths.json and result.json.

**Acceptance Scenarios**:

1. **Given** development plans on a planted root, **When** old and new run, **Then** the three files are identical.
2. **Given** a planted re-import that loses a note on a track not covered by the drop report, **When** E07 runs,
   **Then** both give contrary naming the same unreported difference; **Given** a drop-report item for that track,
   **Then** both count it as reported and give support.
3. **Given** recorded sources absent from the checkout, **When** E07 runs, **Then** both record the recorded path as
   not_estimable with the same missing-sources list, and the census outcome is unaffected.

### User Story 3 - E44 effective number of metrics as a step list (Priority: P1)

E44 keeps the `validity matrix --input SONG --seed S --engine-family F` call per song, seed and family (24 x 5 x 4) and
the recorded-plan stratum; the E44 analysis command computes the Spearman matrix with exclusions, the participation
ratio, its two-stage song-cluster percentile bootstrap (10,000 resamples, seed 20261203), the duplicated-metric
control, the column-shuffle null (1,000 shuffles), clusters and partners, per-seed stability with the Rand index, the
family report, the C19 census and the exploratory dedup sensitivity, writing realisations.json, matrix.json and the
result as before.

**Why this priority**: E44 is the weight census for every metric family claim; its T3 assertions are frozen.

**Independent Test**: on development songs placed under the R6-004 file names on a planted root (as research.r6_e44's
dry run already does), old and new give identical realisations.json, matrix.json and result.json; the registered
R6-004 realisations are compared only as class I (realisation hashes).

**Acceptance Scenarios**:

1. **Given** development songs, **When** E44 runs with the four families, **Then** it gives 480 rows (24 x 5 x 4) in 24
   clusters, and the default family output is byte-identical to the build without the option.
2. **Given** kept-declared, fallback and authored cells, **When** the family report is built, **Then** both count them
   identically per family and song.
3. **Given** a duplicated-metric control that does not cluster, **When** E44 runs, **Then** both give the same void
   not_estimable record; **Given** fewer than 2 songs or metrics, **Then** both give the same not_estimable record.

### User Story 4 - Evidence the research lead checks at merge (Priority: P2)

Per entry: the equivalence report (inputs, classes, per-field verdicts), the failure-path cases, the constants census,
the pinned-behaviour tests, the proposed path-map rows and `freeze --check`.

**Why this priority**: a group with any different field or an input outside the allowed classes is returned before
merge.

**Independent Test**: read equivalence/e01.md, e07.md, e44.md and run the six named CTests.

**Acceptance Scenarios**:

1. **Given** the merged branch, **When** `research.r7_equiv_e01`, `research.r7_equiv_e07`, `research.r7_equiv_e44`,
   `research.r6_e01`, `research.r6_e07` and `research.r6_e44` run, **Then** they pass and `freeze --check` prints OK.
2. **Given** a result with an `overrides` block, **When** it is checked as registered, **Then** it is rejected; a
   registered-mode run asking for the override test mode is refused.

### Edge Cases

- A recorded file unlisted, from another run id, missing or with a different sha256, or no listing: the analysis
  refuses with the MG-909 reason and a technical-failure record.
- An extra, missing, reordered or changed studio call against the expected call plan: reported by the call-log check.
- E01: a snapshot crash (exit 1, or non-zero with no envelope) is excluded and listed; a refused snapshot is
  `refused:exit N`; a metrics call failing on either configuration counts the unit as not observed for metric identity.
- E01 perturbations that need an environment, a working directory or a spaced path keep the old call options; the
  step list still owns them.
- E07: a package without export_report.json has no drop-report items, so every difference counts as unreported, as
  today (the comparison call then has no drop report).
- E07: the decompile path is not_estimable whether or not a command mentioning decompile exists (two reason texts).
- E44: a metric unknown on more than 20% of realisations or constant is excluded and listed; an undefined bootstrap
  replicate is counted, not dropped silently.
- A recorded studio result that lacks a required key: technical failure (exit 5) naming the key and the recorded file
  (no default, no dropped row); an optional key (per the emitter citation) keeps the old default; an empty value the product emitted (empty list, null, empty string) is kept as is.
- E07: a malformed SMF that smf.py accepted with lost notes but the strict studio reader refuses (exit 5): the unit
  keeps its counted loss, or the difference is declared with research sign-off (FR-020); never silently unobserved.
- No registered entry runs on registered inputs in this feature; the holdout, its backup and the sealed briefs are
  never read.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: scripts/experiments/e01, e07 and e44 analysis.py MUST each become a plain step list of 50-120 lines that
  keeps the runner interface (`analyze(ctx)`) and contains no SMF reading, comparison, statistics or census code; a
  source check fails on a planted statistics or SMF function in any of them.
- **FR-002**: E01 MUST keep the old calls with the same argv, order and count per unit and seed: the catalog checks,
  the `reproduce` build-label call per configuration, the four arms' `snapshot --input PLAN --seed S --out FILE
  --overwrite` (with their configuration and program), the five RT-C20-1 perturbations with their environment,
  working directory and spaced path, and the `metrics --mgl PLAN --seeds S` calls in release and core-release; the
  identity and first difference of every compared pair MUST come from one declared `studio smf diff --what events`
  call per pair, and each realisation's hash from the recorded `snapshot` result's `output.sha256`.
- **FR-003**: The E01 analysis command MUST compute every record as the old script: coverage, the hash tables per
  configuration with their build-label header lines, mismatches.json, the identity rates (primary release vs
  core-release, repeat, fp-fast with its not_estimable form), mismatches by arm and engine, RT-C20-1, metric identity,
  build labels, unit counts, the authorship note, and the outcome (not_estimable on missing binaries, missing catalog
  commands or an unobserved decisive cell; contrary with the old reason text on any release vs core-release or repeat
  mismatch; support otherwise; the fp arm never decides).
- **FR-004**: E07 MUST keep per unit the `export --input PLAN --seed S --format package --out DIR` and the `snapshot
  --input A.mid --out B.mid --overwrite` calls with the same argv, order and count; the note multiset diff, tempo and
  metre identity, onset/pitch F1 and drop-report coverage MUST come from a declared `studio smf diff --what notes
  --drop-report` call and equal the old values for every unit compared.
- **FR-005**: The E07 analysis command MUST compute the census rows, the primary (fraction of notes round-tripped
  exactly), unreported differences, tempo/metre counts, drop-report counts, path counts per stratum and provider
  (Claude and local never pooled), the X8 rows, the decompile path, RT-C08-2, RT-C19-2, the MusicXML deviation,
  units.json, roundtrip-paths.json and the outcome (not_estimable on missing binaries, catalog or an unobserved unit;
  contrary on any unreported difference; support otherwise), with the recorded-plan selection (R6-220, X8 first,
  mgl_sha256 and missing-plan exclusions, failures by arm) unchanged.
- **FR-006**: E44 MUST keep the old `validity matrix --input SONG --seed S --engine-family F` calls (timeout 300 s) per
  song, seed and family in the old order and the recorded-plan calls at seed 20261203 without a family.
- **FR-007**: The E44 analysis command MUST compute every record as the old script: realisations.json, matrix.json,
  the duplicated-metric control and its void branch, the participation ratio with the cluster bootstrap over songs
  (fast ratio, 10,000 resamples, seed 20261203, level 0.95), the eigenvalue profile, components at 80% and 90%, Kaiser
  count, clusters and partners, the shuffle null (1,000 shuffles, seed 20261203), per-seed stability and Rand index,
  the recorded-plan stratum, the family report with per-song kept-declared, fallback and authored counts, the C19
  census (own engine, fallbacks with refusing engine and diagnostic, duplicates, collapsed families), the dedup
  sensitivity labelled exploratory, `fast_minus_toolkit`, and the outcome (support, or not_estimable when the command
  is missing, the control is void, or fewer than 2 songs or metrics remain).
- **FR-008**: Every studio call MUST go through the runner's recording step (MG-909), listed with run id, path,
  sha256, argv and exit code; new calls are declared in each entry's expected call plan; the call-log check reports
  an extra, missing, reordered or changed call.
- **FR-009**: Each analysis command MUST read only recorded files listed in the same run's listing whose sha256
  matches, refusing otherwise with `recorded.no_manifest`, `recorded.unlisted`, `recorded.other_run`,
  `recorded.missing` or `recorded.hash_mismatch` and a technical-failure record.
- **FR-010**: Each entry's registered constants MUST have one source reported by `describe` (E01: ENGINE_DIRS, SONGS,
  SONG_IDS, N_SEEDS, COMMANDS, ARMS, DECISIVE, PERTURBATIONS; E07: ENGINE_DIRS, SONGS, SONG_IDS, SEED, COMMANDS, X8,
  DEVIATIONS, RT_C19_2_REASON; E44: SONGS, SEEDS, FAMILIES, FAMILY_COUNTS, COLLAPSED, DEDUP_LABEL, SEED, RESAMPLES,
  NULL_SHUFFLES, PLAN_SEED, CONTROL, TIMEOUT, DEVIATIONS); step lists and new tests read constants only from it.
- **FR-011**: Overrides MUST exist only in a test mode that writes an `overrides` block into the result and the run
  manifest; the runner refuses the mode in registered mode and the registered result check rejects a result carrying
  `overrides`, with one planted case each.
- **FR-012**: tests/r6/e01, e07 and e44 test files MUST be pointed at the pre-migration analysis exported by
  `mg_evidence equiv export --old-rev` with a diff that changes only the load path; new tests MUST cover each pinned
  behaviour (E01: identity census across runs and the two configurations; E07: export roundtrip census; E44: the four
  MG-897 families, 480 rows in 24 clusters, default output byte-identical, kept-declared cells counted) and the E44 T3
  assertions with the same constants, reason strings and tolerances.
- **FR-013**: The equivalence comparison MUST be mechanical (`mg_evidence equiv`), with the same overrides on both
  sides (new `--test-overrides`, old a test-only shim, old scripts unedited), the merge-base oracle and the runner's
  missing-predecessor not_run case, on D (development fixtures and dev
  songs under planted names), P (planted cases on D) and class I (R6-004 realised-note and realisation hashes only, no
  statistic, rate or outcome computed on them); never registered mode, the holdout, its backup or the sealed briefs.
- **FR-014**: The feature MUST deliver docs/lab/engineering/rounds/round7/equivalence/e01.md, e07.md and e44.md: inputs
  and classes, per-field verdicts, failure-path records (technical failure, not_estimable, not_run), constants census,
  code-identity fields that may differ and proposed path-map rows.
- **FR-015**: Every field the analyses read from studio output MUST appear in at least one fixture captured from the
  real studio on a D input; a key-presence test fails if an analysis reads a key no real capture contains.
- **FR-016**: Entry text, claim-table rules, the multiplicity registry, decision-rules.md and the pre-run rows MUST stay
  byte-unchanged and `freeze --check` MUST pass.
- **FR-017**: CTest MUST register `research.r7_equiv_e01`, `research.r7_equiv_e07` and `research.r7_equiv_e44` and keep
  `research.r6_e01`, `research.r6_e07` and `research.r6_e44` passing.
- **FR-018**: Every key the analyses and step lists read from studio output MUST be classed from the product's emitter
  (equivalence condition 10, research ruling 2026-12-07), never by judgement. Required (the emitter writes it on every
  path): a missing one is a technical-failure record with exit 5 naming the key and the recorded file, no default and no
  dropped row; in a run of record it stops the run for a fix and rerun and is never an exclusion. Optional (the emitter
  can omit it): the contract lists it with the src file:line of the omitting path and the condition, and the new code
  keeps the old script's default value for it exactly. An empty value the product emitted is reported as is. Each
  equivalence report lists every old silent default as required (a declared, rule-driven difference seen only on
  planted missing-key inputs) or optional (default kept, with the emitter citation); the per-field comparison runs on
  real-shaped inputs that carry every required key. Each entry gets one planted missing-key case on a required key.
- **FR-019**: E44's census and labels MUST port the behaviour fixed by chore C29 once C29 is on main (implementation
  waits for it; the report says so).
- **FR-020**: E07 reader parity (research acceptance, 2026-12-07): the old smf.py reader and the studio SMF reader
  (`studio smf dump`, and `studio smf diff`, which reads the same way) MUST be run on studio exports of D/S inputs and on
  planted malformed files. Every file the old reader accepted with lost notes MUST give the same lost-note count on the
  new path, or equivalence/e07.md declares it a rule-driven difference with research sign-off. The strict reader's
  exit 5 MUST NOT turn a unit whose loss the old script counted into an unobserved one. Where an old entry raised, the
  technical_failure record produced by exit 5 MUST match what the old raise produced: a crash never becomes an excluded
  unit and an excluded unit never becomes a crash (condition 5).

### Key Entities

- **Realisation** (E01): arm, configuration, unit, seed, status, SMF sha256.
- **Mismatch row** (E01): unit, kind, seed, arm pair, sha256 pair, engine, first difference.
- **Roundtrip row** (E07): unit, kind, seed, status, note counts, diffs, F1, tempo/metre identity, reported and
  unreported differences.
- **Realisation row** (E44): unit, seed, family, status, piece and notes sha256, family counts, fallbacks, values.
- **Recorded input**, **steps file**, **constants description**, **equivalence report** as in the shared design.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: The three scripts are 50-120 lines each with zero SMF, comparison, statistics or census functions.
- **SC-002**: 100% of compared fields on the allowed inputs are identical or within the Track B tolerance where only
  floating-point order differs; 0 fields different.
- **SC-003**: Per entry 3 of 3 failure-path cases match old and new; 5 of 5 recorded-input refusals and the extra and
  reordered call cases give their record; 1 of 1 planted missing-key case fails with a diagnostic naming the key
  and the file.
- **SC-004**: 100% of registered constants of each entry appear in `describe` with the old value; 2 of 2 planted
  override cases per entry are refused.
- **SC-005**: Each pinned behaviour has its own passing test; the six named tests pass and `freeze --check` passes.

## Assumptions

- MG-907 and MG-909 are on main before implementation; MG-917 (`studio smf dump|diff`), MG-897 (engine families) and
  the statistics features MG-901/902 are on main. MG-907/909 are on main since
  4b6e6d62c; implementation waits for M1's shared entry files, and E44's census and labels also for chore C29 (FR-019).
- The shared M1 design D1-D9 applies (specs/930-mg-930-migrate-e02-to-cli/research.md).
- E01's core-release and fp-fast-probe arms run, in dry runs, on the slot's binaries for those configurations where
  present; a missing configuration exercises the not_estimable path.
- The R6-220 recorded-plan selection used by E07 and E44 stays the existing loader's selection, passed to the analysis
  in steps.json (Clarifications).
- docs/lab/round6/experiments-path-map.md is research-owned; rows are proposed in the equivalence reports.
