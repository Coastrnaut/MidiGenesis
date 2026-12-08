# Feature Specification: Migrate E39 specification curve and E32 near-duplicate calibration to the CLI with their equivalence proofs

**Feature Branch**: `feat/mg-942-944-migration-wave5` (group M5, MG-942..MG-944)

**Created**: 2026-12-07

**Status**: Draft

**Input**: User description: "MG-942 (Round 7 group M5, migration wave 5): Migrate E39 specification curve and E32 near-duplicate calibration to the CLI with their equivalence proofs. scripts/experiments/e39/analysis.py (281 lines) and scripts/experiments/e32/analysis.py (364 lines) each become a short plain step script (50-120 lines); their analysis moves into the shared mg_evidence entry command of M1 (D1-D9). E39 reads no studio output and runs the specification curve with the G7b C++ multiverse; it ports the C29-fixed zero_differences behaviour. E32 records its studio calls through the MG-909 recording step; its statistics come from the C++ stats port; related_by_construction pairs are never negatives. Equivalence on D, S, P (I for intermediates) only, reports equivalence/e39.md and e32.md, conditions 1-10, old tests pointed at the --old-rev export with load-path-only diffs, verdict CTests print OK only on ok or use FAIL_REGULAR_EXPRESSION with a planted failing verdict. No provider calls, mg_core Qt-free, never out/r6-holdout."

Scope source: docs/lab/engineering/rounds/round7/round7-plan.md, entry MG-942 (group M5) and acceptance (a) "E39: raw.json
with its sha256 in raw_tables (C13)"; acceptance source: docs/lab/paper/v2/equivalence-checklist.md section 1 conditions
1-10, section 5 row O10 and section 5.5, section 6.3 (T3, E39 19 assertions) and the E39 and E32 rows; research plan-v3
review B1 and B2 (docs/lab/round7/plan-v3-review.md). Shared design: M1's D1-D9 (MG-930 research.md), followed as
written.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Read E39 and E32 as short lists of steps (Priority: P1)

A researcher opens scripts/experiments/e39/analysis.py or scripts/experiments/e32/analysis.py and reads, top to bottom,
what the entry does. E39: hand the run to the E39 analysis command, which reads the frozen registry, each source's
recorded result and raw table and the two planted controls, and writes the curves, frozen-beside.json and the result.
E32: check the route, plant each copy, build each album and measure it, run the guard-off and guard-on album loop, then
hand the recorded studio results to the E32 analysis command. Neither script holds statistics, calibration or
specification-curve code.

**Why this priority**: the owner's amendment ("the python experiments are too complex to follow") is the reason for the
migration; a script that is not short and plain fails the feature regardless of the rest.

**Independent Test**: count each script's lines (50-120) and check by a source scan that it contains no statistics,
calibration, threshold, curve or hashing code; run each in a development dry run on a planted root and see the same run
files appear.

**Acceptance Scenarios**:

1. **Given** the migrated E39 script, **When** a reviewer reads it, **Then** it is 50-120 lines and its only analysis
   step is one call of the E39 analysis command.
2. **Given** the migrated E32 script, **When** a reviewer reads it, **Then** it is 50-120 lines and every step is one
   studio call, one recording, or one call of the E32 analysis command; the per-song album and per-brief loops stay in
   the script because each album's calls depend on which plantings succeeded.
3. **Given** a development dry run on a planted root, **When** the runner runs each entry, **Then** the run folder holds
   the same files as the old script writes (E39: curves/<name>.json and .svg, frozen-beside.json, result.json; E32:
   result.json and the work folders) plus, for E32, the recorded listing and steps.json.

---

### User Story 2 - Prove old and new compute the same thing (Priority: P1)

Research checks at merge that each migrated entry computes exactly what the frozen Python computed. Each equivalence
report (docs/lab/engineering/rounds/round7/equivalence/e39.md and e32.md) lists the inputs used and their classes and
gives a per-field verdict (identical, within tolerance, different) from the mechanical comparator, with a constants
census, the old-silent-default census of condition 10 and the path-map row proposals.

**Why this priority**: an unproven move is a logged deviation and M-4 gives "holds"; research returns a group with any
different field.

**Independent Test**: run `mg_evidence equiv run` for E39 and for E32 against the pre-migration revision on the allowed
inputs and read the comparison; every field is identical or within the reproduction-rules tolerance where only
floating-point order differs.

**Acceptance Scenarios**:

1. **Given** E39 on its allowed input class S (planted MG-714 tables and planted source result folders on a planted
   root), **When** old and new run, **Then** result.json, frozen-beside.json and every curves/<name>.json and .svg
   compare identical.
2. **Given** E32 on D (the fold structure on dev songs on a planted root) and P (planted pairs), **When** old and new run
   in a development dry run, **Then** result.json, the recorded studio calls (argv, order and count per unit) and the
   manifest input hashes compare identical, code-identity fields excepted and listed in the path-map proposal.
3. **Given** one planted technical failure, one not_estimable case and one not_run case per entry, **When** old and new
   run, **Then** they give the same records, and a technical failure carries the same unit class as the old record
   (condition 5).

---

### User Story 3 - Keep registered constants, pinned behaviours and refusals safe (Priority: P2)

A reviewer sees every registered E39 and E32 constant from one source (the entry command's describe output), sees each
pinned behaviour of the two checklist rows and each of the 19 T3 assertions of E39 guarded by its own new test, and sees
that a missing required studio key, a missing raw table or an overflowing exact test produces the same refusal as before
rather than a silent default.

**Why this priority**: research blockers B1 (single source of constants, overrides only in test mode) and B2 (old test
stays the oracle) and conditions 9-10 (no silent defaults) apply to every migration.

**Independent Test**: call describe for each entry and compare each constant with the old value; run with test
overrides and see `overrides` in the result and the manifest; run the planted missing-key, missing-raw-table and
failing-verdict cases.

**Acceptance Scenarios**:

1. **Given** describe for E39 and E32, **When** it is called, **Then** it lists every registered constant with the old
   script's value (E39: RESAMPLES 1999, LEVELS, ZERO_SIGN 1e-12, sample seed 20261203, the not-representable and
   substitute-test tables, the notes and the five deviations; E32: SONGS, TYPES, PLANT_SEEDS, ALBUM_SEEDS, RELATED,
   MU 0.8, D_MDE 0.52, FOLD_SEED 20261203, REUSE_RATE 0.05, FALSE_FLAG_UPPER 0.1, AUC_LIMIT 0.6, RESAMPLES).
2. **Given** a source whose raw.json is listed in its manifest's raw_tables with a matching sha256, **When** E39 runs,
   **Then** that primary is labelled; **Given** the same source without the table or with a different hash, **Then** it
   is not_run with the old reason text; and result.json is byte-identical with and without the raw table apart from
   the affected primary's entries and the raw_tables key.
3. **Given** a planted raw table whose preregistered values contain a known number of exact-zero units, **When** E39
   runs, **Then** zero_differences equals that count (the C29-fixed assertion), including for a sign-zero primary.
4. **Given** a planted E32 guard report missing a key the emitter always writes, **When** the E32 analysis reads it,
   **Then** it exits 5 naming the key and the recorded file and writes a technical-failure record; **Given** a key the
   emitter can omit, **Then** the old default is kept exactly.
5. **Given** a verdict CTest and a planted failing verdict, **When** the test runs, **Then** the test fails (OK is
   printed only on an ok outcome, or FAIL_REGULAR_EXPRESSION catches the failing verdict).

---

### Edge Cases

- E39 control mislabelled: the run is void (not_estimable with the old reason text naming each control, label and
  expected label); no primary changes that.
- E39 frozen estimate within 1e-12 of zero: label not_estimable, share null, reason "frozen estimate within 1e-12 of zero
  (sign zero)", zero_differences still an integer count.
- E39 source declaring raw_tables {"not_representable": reason} (C13), or E32 pending without a run: listed in
  not_covered with m2 "mixed" and the old reason text.
- E39 above 512 specifications: the stratified sample of 512 with seed 20261203, as MG-714/MG-904 define it.
- E39 cluster interval with fewer clusters than validated_methods.json's min_clusters: that specification's interval is
  not estimable; the estimate, test and sign are unchanged.
- E39 family-table.json absent: frozen-beside.json carries `missing` and null Holm values, as before.
- E32 route incomplete (a studio command, a transform enum value, a parameter or a frozen fixture missing): not_run with
  "route_missing: " and every missing item, before any other call.
- E32 planting refused or timed out: that copy is excluded with the old reason; an album call failing excludes the
  album's pairs as "pair not measured by the guard".
- E32 calibration impossible on a fold (no positives or no intended-reuse negatives): not_estimable with the old reason.
- E32 fewer than two songs with a measured recall: not_estimable.
- E32 every per-song recall equal: the limit p (0.0 above 0.8, else 1.0) with the old note; t test without a p: the
  sign-test fallback with the "sign-test fallback: " note.
- E32 related_by_construction pairs (main-02/main-03, main-13/main-15) and pairs outside the 24 songs are never
  negatives.
- An exact test whose oracle raises (the McNemar overflow: stats.py raises, the C++ port throws an overflow error, the
  studio command exits 1 with studio.stats.oracle_error): the entry analysis gives the same record as the old runner
  (not_run, reason "analysis_error: OverflowError"), never a computed value.
- A recorded file unlisted, from another run, missing or with a different hash: refused with the MG-909 record, in the
  MG-909 order.

## Clarifications

### Session 2026-12-07

- Q: Does the C29 fix change E39's computation? → A: No. Chore C29 (exception register X33) strengthens the old E39
  zero_differences test so it asserts the count on a planted table; the computation stays the C20 one (counted before
  the sign-zero branch). The new code ports that behaviour, and its own test asserts the exact count on a planted
  table. If C29 has not reached main when implementation starts, the new test still asserts the count, the old test is
  pointed at the export unchanged, and a divergence note records it; once C29 is on main the oracle export is taken from
  the C29-fixed revision.
- Q: E39 reads no studio output; do row O10 and conditions 9-10 apply? → A: Row O10 applies with an empty call plan
  (the E39 step list makes no studio call and the call-log check must show zero calls). Conditions 9-10 apply to the
  files E39 reads: every key read from a source result.json, manifest.json, raw.json, the controls, the registry,
  validated_methods.json and family-table.json is classed required or optional against the frozen writer of that file,
  and every old silent default (`.get(...)` default, `or {}`) is kept exactly and listed in the equivalence report.
- Q: Where does E32's t interval (bisection on the t survival function) live, given statistics are never re-implemented
  in the entry? → A: The bisection is E32's own code in the oracle, not a stats.py method; it moves to e32.cpp as a
  200-step bisection over the ported t survival function, unchanged, and is flagged in the equivalence report. No other
  statistic is written in the entry; every R6-127 method comes from the C++ stats port in process (D4).
- Q: Which studio calls does E32 record? → A: The catalog (`--help`), `lab plant`, `album create`, `album add-track`,
  `album duplicates` and `auto album` with the old argv, order and count per unit; no new studio call is added.
- Q: What does the E32 analysis receive for the album loop? → A: steps.json maps each recorded call to its unit (song,
  type, seed, pair id, brief, guard, seed) as D2 defines; the analysis rebuilds pairs and rows from the recorded
  results only.
- Q: Which constants may a test override, given the old E32 test sets `mod.RESAMPLES = 200`? → A: Only RESAMPLES (E32's
  Hodges-Lehmann bootstrap count; E39's 1999 curve resamples) is marked overridable; every other registered constant is
  fixed. A test lowers it only through `--test-overrides`, which writes `overrides` into result.json and the manifest
  and is refused in registered mode (exit 7, entry.refused.overrides_registered).
- Q: What tolerance applies when old and new differ only in floating-point summation order? → A: The
  reproduction-rules.md Track B tolerance, applied per field by `mg_evidence equiv`; outcome, estimate sign, p, Holm
  input, units counted and every not_estimable, not_run and technical_failure record must be exactly equal regardless.
  E39's curves and SVG are expected byte-identical (MG-904 reproduces curve_svg byte for byte); any field reported
  within tolerance is named in the report with its largest difference.
- Q: What are E32's P inputs, since the old test drives a simulated studio? → A: Recorded files built from the old
  test's simulated studio cases (planted scores, planted refusals, a missing fixture, a fold without intended-reuse
  negatives), written as MG-909 recordings with a manifest of one test run id; the old side runs the exported analysis
  on the same simulated studio. D inputs are real studio recordings on dev songs on a planted root (D9 captures).
- Q: How is E32's route check kept before any other studio call, when the analysis normally runs once at the end? →
  A: The step list records the catalog call, then calls the E32 analysis command once in its route stage
  (`--stage route`), which applies the old route rule (same missing-item text and order) and, when anything is missing,
  writes the not_run result ("route_missing: ...") so the step list stops; otherwise the full analysis runs once after
  the last call (D2's per-step call, used because the next calls depend on this verdict).
- Q: Is there a run-time budget for the analysis? → A: No new budget: the analysis is a pure function of recorded files
  and each test must finish within the existing CTest timeout of its entry (research.r6_e39 1800 s, research.r6_e32
  600 s; the new research.r7_equiv_e39/e32 use the same values); bootstrap draws come only from the stats port's
  specified generators.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: scripts/experiments/e39/analysis.py and scripts/experiments/e32/analysis.py MUST each become a plain step
  list of 50-120 lines that keeps the runner's analyze(ctx) entry point and contains no statistics, calibration,
  threshold search, specification-curve, raw-table or hashing code.
- **FR-002**: E39's analysis MUST move into `mg_evidence entry analyze --entry E39`, which reads the frozen
  multiplicity registry (claim-reason families `Cnn-Rn`, family then member order), each source's result.json,
  manifest.json and raw.json, the two planted controls, validated_methods.json and family-table.json, and writes
  curves/<name>.json and .svg, frozen-beside.json and result.json with the old content.
- **FR-003**: E39 MUST accept a source's raw table only when raw.json exists, is listed in the source manifest's
  raw_tables with the same sha256 and has schema mg.multiverse.raw/1; each other case MUST give not_run with the old
  reason text (a source with a run but no raw table: "no raw table"), and a declared not_representable source (or the
  pending E32) MUST be listed in not_covered as mixed under M-2 (C13); the T3 assertion "a missing raw table gives
  mixed" is the old test's pair of conditions on these two cases, copied exactly.
- **FR-004**: E39 MUST compute the specification curve, its validation and its SVG with the C++ multiverse of the stats
  port (MG-904) in process: the six frozen dimensions and levels, 1999 resamples, the 216-or-512 specification rule
  (the frozen levels give 3 x 2 x 2 x 3 x 3 x 2 = 216 specifications, all enumerated; a declaration with more than 512
  is reduced to a stratified sample of 512 with seed 20261203), the same-sign label thresholds (robust >= 0.9,
  fragile < 0.5) and the 8-of-17 coverage of the C13 mapping (docs/lab/engineering/rounds/round6/contracts/
  e39-raw-tables.md: of the 17 confirmatory primaries, 8 have raw tables and are labelled (E02, E10, E17, E29, E31, E43,
  E47, E50); 9 are not covered and listed with their reason, mixed under M-2: the 8 declared not representable by their
  runners and E32 through the pending reason while it has no recorded run).
- **FR-005**: E39 MUST count zero_differences per primary before the sign-zero branch (C20), equal to the count of units
  whose preregistered value is exactly zero, and its new test MUST assert that count on a planted table (C29).
- **FR-006**: E39 MUST never write a p-value or adjusted value into result.json; the Holm-adjusted p MUST be copied
  read-only into frozen-beside.json from family-table.json, or `missing` written when the table is absent.
- **FR-007**: E32's analysis MUST move into `mg_evidence entry analyze --entry E32`, which rebuilds the pairs and album
  rows from the recorded studio results and computes the E04 folds, the per-fold smallest k with intended-reuse
  false-flag share <= 0.05, the cross-fit flags, the per-song recall primary (one-sided cluster_mean_t against 0.8,
  limit p and sign-test fallback as before), the t interval, the Wilson rates, the reference and fingerprint detector
  McNemar secondaries, the RT-C18-1 Mann-Whitney AUC, the guard-off/on Wilcoxon and Hodges-Lehmann secondary, the MDE
  and the outcome with the old reason and notes text.
- **FR-008**: Every R6-127 method E32 and E39 use MUST come from the C++ stats port, called in process (D4), and MUST
  have passed its stats feature on the MG-721 fixtures before this migration (condition 7; predecessors MG-899..905);
  the only numeric routine written in the entry is E32's t-interval bisection, ported unchanged from the oracle.
- **FR-009**: E32 MUST never treat a related_by_construction pair or a pair outside the 24 songs as a negative.
- **FR-010**: Every E32 studio call MUST go through the runner's recording step (MG-909) with the old argv, order and
  count per unit; the analysis MUST read only listed recorded files of the same run whose sha256 matches, refusing the
  others with the MG-909 records in the MG-909 order. E39's step list MUST make no studio call.
- **FR-011**: Every key the E32 analysis reads from studio output, and every key E39 reads from source files, MUST be
  classed required or optional from its emitter or writer with a src file:line citation; a missing required key MUST
  give exit 5 naming the key and file and a technical-failure record; an optional key MUST keep the old default
  exactly; in a run of record a required-key failure is a fix-and-rerun, never an exclusion (condition 10).
- **FR-012**: Where the old analysis raised (including the McNemar overflow), the new analysis MUST produce the same
  record as the old runner (not_run, reason "analysis_error: <type>"), with the same unit class (condition 5).
- **FR-013**: Each entry command MUST report every registered constant through `describe`; overrides MUST exist only in
  a test mode that writes `overrides` into result.json and the run manifest and is refused in registered mode (B1).
- **FR-014**: tests/r6/e39/test_e39.py and tests/r6/e32/test_e32.py MUST be pointed at the pre-migration analysis
  exported by `mg_evidence equiv export --old-rev` with a diff that changes only the load path (B2).
- **FR-015**: The equivalence comparison MUST be mechanical (`mg_evidence equiv`) and use only the classes the rows
  allow (E39: S; E32: D, P; I only for intermediates with no statistic); never registered entries on registered inputs,
  never out/r6-holdout, its backup or the sealed briefs, and any find or grep under out/ or the repository root prunes
  out/r6-holdout first; estimates on S inputs never written into a summary or report.
- **FR-016**: The feature MUST deliver docs/lab/engineering/rounds/round7/equivalence/e39.md and e32.md (inputs and
  classes, per-field verdicts, constants census, old-silent-default census, failure-path records, path-map row
  proposals), which research checks at merge; a field or condition not proven is reported as a deviation and the
  group is returned before merge (condition 8).
- **FR-017**: CTest MUST register new-code tests for each pinned behaviour of the E39 and E32 rows and each of the 19
  E39 T3 assertions; any CTest that runs an mg_evidence verdict MUST print OK only on an ok outcome or check the verdict
  with FAIL_REGULAR_EXPRESSION, and MUST include a planted failing-verdict case.
- **FR-018**: Entry text, claim-table rules, the multiplicity registry, decision-rules.md and the pre-run rows MUST
  stay byte-unchanged and `freeze --check` MUST pass; no provider or paid call; mg_core stays Qt-free; no attribution
  lines and no user home paths in committed files.
- **FR-019**: Every key the E32 analysis reads from studio output MUST appear in at least one fixture captured from the
  real studio on a D input (D9 captures with a sha256 manifest), and a key-presence test MUST fail if the analysis reads
  a key no real capture contains (condition 9).

### Key Entities

- **Entry command**: `mg_evidence entry describe|analyze` for E39 and E32 (M1 D1), the single source of constants.
- **Source folder (E39)**: a primary's results/E-NN with result.json, manifest.json (raw_tables) and raw.json
  (mg.multiverse.raw/1).
- **Recorded listing and steps.json (E32)**: the MG-909 recorded studio results and the D2 call-to-unit map.
- **Pair record (E32)**: kind (positive, reuse, unrelated), song, fold, type, seed, score (largest value/threshold
  ratio), reference and fingerprint verdicts, exclusion reason.
- **Equivalence report**: per entry, inputs and classes, per-field verdicts, constants and silent-default census.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: Both scripts are 50-120 lines and contain zero statistics, calibration, curve or hashing code.
- **SC-002**: 100% of compared fields on the allowed inputs are identical or within the reproduction-rules tolerance
  where only floating-point order differs; 0 fields different.
- **SC-003**: 3 of 3 failure-path cases per entry (technical failure, not_estimable, not_run) give the same records
  old and new, with the same unit class.
- **SC-004**: 100% of registered constants of each entry appear in describe with the old value; 2 of 2 planted override
  cases (registered-mode refusal, result check rejection) refuse.
- **SC-005**: Each pinned behaviour of both rows and each of the 19 E39 T3 assertions has its own passing new-code
  test; each verdict test fails on its planted failing verdict.
- **SC-006**: 100% of keys read appear in a real capture (E32) and are classed required or optional with a citation; each planted missing required key
  gives exit 5 naming the key and file.

## Assumptions

- M1's shared entry command (tools/evidence/entries/entry.cpp, recorded.cpp) and its D1-D9 design reach main before this
  group implements; if not, the branch merges main once they land, and no shared file is forked.
- The C++ multiverse (MG-904), power and validate (MG-903, MG-905) of G7b and the stats of G7a (MG-899..902) are on main
  and validated on the MG-721 fixtures before implementation (condition 7); G1 (MG-906..909), G6 and G4 likewise.
- The raw-table writer of stats.py (raw_row, write_raw_table) is ported once, in M1's entry.cpp or mg_core, and reused.
- E32's oracle is the merge-base revision before the script rewrite; the E32 route items it refuses on are dev-checkout
  facts, so the D dry run uses a planted root carrying the frozen pair fixture and album briefs.
- Native builds and ctest are run by the build slot that implements; this feature's specification work is doc-only.
