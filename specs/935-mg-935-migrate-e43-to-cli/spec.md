# Feature Specification: Migrate E43 known-groups and graded sensitivity to the CLI with its equivalence proof

**Feature Branch**: `feat/mg-935-937-migration-wave2` (group M2, MG-935..MG-937)

**Created**: 2026-12-07

**Status**: Draft

**Input**: User description: "MG-935: Migrate E43 known-groups and graded sensitivity to the CLI with its equivalence proof. Inputs D and P (levels on non-holdout songs); methods wilcoxon exact, Hodges-Lehmann, percentile bootstrap, Spearman, Mann-Whitney; pinned: stratum M regenerated against the v1 frozen manifest gives level_set_mismatch, the v1 level-set paths, stratum H never run before the holdout is unsealed. Values from `studio validity levels --summary rho`; stratum M checked with `studio lab check-set` on the version 1 manifest. Shared M1 migration design D1-D9."

Scope source: docs/lab/engineering/rounds/round7/round7-plan.md, entry MG-935; acceptance source:
docs/lab/paper/v2/equivalence-checklist.md section 1 conditions 1-9, row O10, section 5.5, the E43 row and section 6.3
(T3: the 27 exact assertions of tests/r6/e43/test_e43.py); research plan-v3 review B1 and B2. Shared migration design:
specs/930-mg-930-migrate-e02-to-cli/research.md D1-D9 (group M1), followed unchanged.

## Clarifications

### Session 2026-12-07

- Q: Does the step list spawn `studio validity levels --summary rho` and `studio lab check-set`, or does the E43
  analysis command call the same summary and level-set check code in process? → A: In process (reversible lead
  decision, extends shared design D4): the E43 analysis command calls the summary, level-manifest and freeze-check
  functions that those two studio commands wrap (MG-929), so the run records only the old `validity levels` calls (row
  O10 unchanged, no declared new call) and overrides reach the summary through one constants table. The two studio
  commands stay the public tools for the same computation, and a test proves the in-process values equal their output
  on the same recorded files.
- Q: The MG-929 summary code fixes the seeds, levels and resamples; how do bounded test runs (one seed, fewer
  resamples) stay equivalent to the old script's bounded runs? → A: The summary, level-manifest and freeze-check
  functions take an options value (seeds, levels, resamples, minimum clusters) whose defaults are today's registered
  constants, so the studio commands' output is unchanged; the E43 constants table is the single source and passes it.
  MG-935 also re-binds the summary module's private stats copy to the G7a stats module wherever the MG-929 goldens stay
  byte-identical (the plan's hand-over named in the MG-929 header).
- Q: Which constants may the test-overrides mode change? → A: CONSTRUCTS, MAX_SONGS, SEEDS and RESAMPLES (the four the
  old bounded dry run edits); every other constant is refused as not overridable with
  the shared `entry.validation.override_fixed` (exit 5).
- Q: Where does the holdout lookup run? → A: In the step list, as today: the caller's folder, else the Python holdout
  verification (corpus.py, retained until group G6 ports it) and the unseal record's exclusions. It is custody logic
  with no statistic; it is never pointed at out/r6-holdout or its backup in tests (synthetic stand-in only).
- Q: Which inputs make up the D class for E43? → A: Development songs (tests/fixtures/mgl/genres/*.mgl and other
  non-registered engine fixtures) placed on a planted root both as the stand-in holdout folder and at the main-set path,
  with a planted level manifest and frozen record built from those songs (match case) and the same songs against a
  planted manifest with one changed entry (mismatch case). The R6-004 main-set songs are never run in the slot.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Read and run E43 as a short list of steps (Priority: P1)

A reviewer reads scripts/experiments/e43/analysis.py top to bottom and sees the experiment: find the holdout songs (a
verified holdout or the folder the caller names) and stop with not_estimable before any studio call when there are
none; plant every construct at levels 0..5 for each holdout song and each main-set song at the three registered seeds
with one `studio validity levels` call per song and seed; write the steps file; and finally ask the E43 analysis
command for the result, which computes the per-song and per-metric summaries of each stratum and checks the main-set
level set against the version 1 frozen manifest with the same code as `studio validity levels --summary rho` and
`studio lab check-set`. No Spearman, bootstrap, Wilcoxon, level-manifest hashing or outcome rule is left in
the script.

**Why this priority**: the owner's amendment asks for readable experiment Python; E43's 384 lines are mostly
statistics and bookkeeping that belong in C++.

**Independent Test**: count the script's lines (50-120); a source scan finds no statistics, hashing or outcome rule;
a run on a planted root with a synthetic stand-in holdout writes the same files as the old script.

**Acceptance Scenarios**:

1. **Given** the migrated script, **When** a reviewer reads it, **Then** it is 50-120 lines and each step is one studio
   call, one recording, or one call of the E43 analysis command.
2. **Given** a planted root with a synthetic stand-in holdout of non-registered songs, **When** E43 runs, **Then** the
   run folder holds the same songs.json, metrics.json, levels-manifest-h.json and result.json as the old script, plus
   the recorded listing and steps file.
3. **Given** no usable holdout (no sealed list, or a sealed list with nothing unsealed), **When** E43 runs, **Then** the
   result is not_estimable with the old reason text and no studio call is made (stratum H is never run before the
   holdout is unsealed).

---

### User Story 2 - Prove old and new compute the same thing (Priority: P1)

Research checks that every song row, metric row, control verdict, level-set comparison, the primary test, the MDE and
the outcome are identical old vs new on development, synthetic and planted inputs only.

**Why this priority**: an unproven move is a deviation; a group with a different field is returned before merge.

**Independent Test**: the mechanical comparator (`mg_evidence equiv run --entry E43 --old-rev <oracle> --inputs
dev|planted`) and its report: every field identical or within the Track B tolerance where only floating-point summation
order differs.

**Acceptance Scenarios**:

1. **Given** dev songs placed as a stand-in holdout and as the main set on a planted root, at dev seeds bounded through
   the test-overrides mode, **When** old and new run, **Then** songs.json, metrics.json, levels-manifest-h.json and
   result.json compare identical.
2. **Given** the old test's planted cases (responding, contrary and permuted-level metrics, a crashed song, a level-set
   manifest with one differing entry, a control that meets the rule, the fallback), **When** they run old and new,
   **Then** the outcome, reasons, counts and records match.
3. **Given** one planted technical failure (a recorded file with the wrong sha256), one not_estimable case (no
   verified holdout) and one not_run case (a planted root whose preflight stops E43 before analysis, such as a frozen
   entry hash that differs), **When** old and new run,
   **Then** they give the same records.

---

### User Story 3 - Keep constants and pinned behaviours safe (Priority: P2)

Every registered E43 constant is reported by the E43 analysis command's describe output; overrides exist only in a
visible test mode; the pinned behaviours of the E43 row and the 27 T3 assertions each have a test on the new code.

**Why this priority**: research blocker B1, the E43 row's pinned behaviours and T3.

**Independent Test**: describe vs the old constants; the override refusal cases; the pinned tests.

**Acceptance Scenarios**:

1. **Given** describe, **Then** every registered constant (SEEDS, LEVELS, CONSTRUCTS, MAX_SONGS, THRESHOLD,
   RESAMPLES, MAIN_SONGS, LEVELS_MANIFEST, LEVELS_FROZEN, CONTROLS, CONSTRUCT_MAP, REDTEAM, DEVIATIONS and the validated
   minimum cluster count source) appears with the old value.
2. **Given** a regenerated main-set level set that differs from the version 1 frozen manifest in one entry, **Then**
   stratum M is `not_estimable: level_set_mismatch` with differing count 1, no M metric row is written and the primary
   is unchanged.
3. **Given** a manifest whose bytes differ from frozen.json's manifest_sha256, **Then** stratum M is not used and the
   level-set record names the reason; the paths checked are exactly tests/r6/metamorphic/levels/manifest.json and
   frozen.json.
4. **Given** a test-overrides file in a run whose manifest says registered mode, **Then** the analysis refuses it;
   a result carrying `overrides` is rejected as a registered result.

---

### Edge Cases

- No verified holdout and no caller folder: not_estimable "holdout not verified: ..." with the coverage line, no call.
- A song's `validity levels` call crashes or times out: the song is excluded (`crash or timeout`), recorded through the
  runner's exclusion, and the remaining seeds of that song are not run (old `break`); a non-zero exit with an envelope
  is `refused`.
- A construct piece with a non-ok status drops that construct for the song (signed rho unknown).
- A song with no defined declared pair: status `inapplicable`, value null.
- Fewer than 2 holdout song values: not_estimable "N holdout song value(s) left after exclusions; 2 needed".
- A control metric that meets the monotonicity rule in either stratum: not_estimable "void: control metric(s) met the
  monotonicity rule: ...".
- Fewer songs than the validated minimum of clusters: point values with the reason, never a smaller-cluster interval.
- No power 0.8 reached for d <= 5 at n: the MDE is the bound 5.0 with the old note.
- A recorded file or steps file that is unlisted, from another run, missing or with another sha256: refused with the
  MG-909 reason and a technical-failure record.
- Dry or mock mode: no raw.json and no raw_tables (chore C20).

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: scripts/experiments/e43/analysis.py MUST become a plain step list of 50-120 lines keeping
  `analyze(ctx, holdout=None)` and containing no statistics, level-manifest hashing, verdict or outcome rule; a source
  check fails on a planted one, and no network or process module is imported.
- **FR-002**: The holdout songs MUST be found exactly as today (the caller's folder, else a holdout that the holdout
  verification reports `verified`, minus the unseal record's excluded files); a problem MUST give the old not_estimable
  result with no studio call.
- **FR-003**: The `validity levels --input SONG --seed S` calls (plus `--construct` when constructs are bounded) MUST keep
  their argv, order (H songs then M songs, each song's seeds in order) and count, including the stop after a song's
  first failed seed; there is no new studio call, and the call-log comparison reports an extra, missing, reordered or
  changed call.
- **FR-004**: Song rows, metric rows (verdict, rho, violations, AUC, Cliff's delta, permutation p, leakage, BH p) and
  control rows MUST equal the old `song_rows` and `metric_rows` for every compared input, with the control values of the
  old seeded rule; they MUST be computed by the same code as `studio validity levels --summary rho`, taking the seeds,
  levels, resamples and minimum clusters from the E43 constants, with defaults that leave the studio command's output
  byte-unchanged.
- **FR-005**: Stratum M MUST be used only when the version 1 manifest's bytes match frozen.json's `manifest_sha256` and
  every regenerated (song, construct) entry equals its frozen entry; otherwise its status is
  `not_estimable: level_set_mismatch` and the level-set record carries the frozen sha, compared and differing counts and
  up to 20 differing entries.
- **FR-006**: The E43 analysis command MUST compute the H level manifest (old structure, outputs over levels then seeds)
  and its sha256, the agreement between strata, the controls void rule, the primary (one-sided exact Wilcoxon
  signed-rank, or exact sign test when the runner's fallback is active; Hodges-Lehmann shift with its interval; MDE by
  simulated Wilcoxon power with the bound note), the outcome (support, contrary, null, not_estimable) and the secondary
  block (strata, level set, H manifest sha, agreement, controls, construct map, red-team items not_estimable,
  exclusions, deviations) and coverage, equal to the old result.
- **FR-007**: The C13 raw table MUST be written only in the run of record; dry and mock runs write no raw.json and list
  no raw_tables.
- **FR-008**: Every analysis read MUST be of a listed recorded file or a listed steps file of the same run with a
  matching sha256, refusing otherwise with the MG-909 reasons (no manifest, unlisted, other run, missing, hash
  mismatch) and a technical-failure record.
- **FR-009**: Every registered constant MUST have one source, the E43 analysis command, reported by describe; overrides
  apply only in test mode and only to CONSTRUCTS, MAX_SONGS, SEEDS and RESAMPLES, are written into the result and
  manifest, and are refused in registered mode (`entry.refused.overrides_registered`) or for any other name
  (the shared `entry.validation.override_fixed`, exit 5).
- **FR-010**: The old test tests/r6/e43/test_e43.py MUST change only its load path, to the export of the oracle
  revision made by `mg_evidence equiv export --old-rev <oracle>`, and keep passing; the new code MUST have its own test for each pinned behaviour of the E43 row and each of
  the 27 T3 assertions that concerns it.
- **FR-011**: Every key the E43 analysis reads from studio output MUST appear in at least one fixture captured from the
  real studio on a development input, checked by a key-presence test (condition 9).
- **FR-012**: The equivalence report docs/lab/engineering/rounds/round7/equivalence/e43.md MUST list the inputs used and
  their classes (D, S, P), the per-field verdicts, the constants census (old Python value vs new value), the failure-path
  cases and the proposed path-map rows (old path, new command, commit and test names); estimates on synthetic inputs are
  not written into it.
- **FR-013**: Comparisons MUST use only development, synthetic and planted inputs; never registered evaluation inputs
  in a registered run, out/r6-holdout, its backup or the sealed briefs; the slot never runs E43 in registered mode.
- **FR-014**: Run files and the equivalence report MUST contain no holdout song content and no absolute path (the old
  bounded-run check), and the report MUST name the oracle commit.
- **FR-015**: Studio output MUST be read by the strict-reader rule (lead rule of 2026-12-07 and research's equivalence condition 10): whether a key is required or optional comes from the product's emitter, never from judgement. A key is optional only if a src/ path can omit it; each optional key is listed in the entry contract with that emitter's src file:line and the omission condition, and the new code keeps the old script's default for it exactly (no failure, no new default). A required key (written on every emitter path) that is missing fails with exit 5 and a technical-failure record naming the key and the recorded file; in a run of record that is fix-and-rerun, never an exclusion. An empty value the product emitted is reported as is. The equivalence report classifies every old silent default as required (a declared difference, seen only on planted input) or optional (default kept, with its citation). E43 each get one planted missing-required-key case that fails.

### Key Entities

- **Steps file**: run id, entry, context (seeds, fallback active, mode, holdout problem or song list), units (stratum, song) and calls (call number,
  stratum, song, seed, kind).
- **Recorded levels result**: the `validity levels` envelope per song and seed.
- **Levels summary**: song rows, metric rows, controls and verdict counts of one stratum.
- **Level-set check** (the `lab check-set` computation): outcome, matches, frozen and actual sha256, compared, differing and differing entries.
- **E43 result**: outcome, primary, secondary, coverage, reason.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: The E43 script reads top to bottom in 50-120 lines with zero statistics or outcome code.
- **SC-002**: On every compared input (D, S, P), 100% of fields of result.json, songs.json, metrics.json and
  levels-manifest-h.json are identical or within the Track B tolerance; zero different fields.
- **SC-003**: The three failure-path cases (technical failure, not_estimable, not_run) give the same records old and
  new (3 of 3).
- **SC-004**: The constants census lists every registered constant with identical values (100%).
- **SC-005**: The named tests `research.r7_equiv_e43` and `research.r6_e43` pass, and `freeze --check` passes with the
  entry text, claim-table rules, multiplicity registry, decision rules and pre-run rows byte-unchanged.

## Assumptions

- MG-907 (equiv comparator) and MG-909 (recording step) land on main before implementation; MG-929 (`levels --summary
  rho`, `lab check-set`, the level summary module) is on main.
- The holdout lookup stays in the step list through corpus.py until group G6 ports it.
- The version 1 manifest tests/r6/metamorphic/levels/manifest.json and frozen.json stay byte-unchanged.
- The oracle is the group branch's last commit before the E43 script is rewritten; the old script stays in git history.
- Bounded runs use the test-overrides mode (constructs, songs, seeds, resamples), never edits of the script.
- docs/lab/round6/experiments-path-map.md is research-owned; rows are proposed in the equivalence report only.
