# Feature Specification: Migrate E05 and E08 to the CLI with equivalence proofs (MG-945)

**Feature Branch**: `feat/mg-945-946-migration-wave6` (Round 7 group M6; spec folder `945-mg-945-migrate-e05-e08-to-cli`)

**Created**: 2026-12-07

**Status**: Draft

**Input**: User description: "MG-945: migrate E05 validator error rates and E08 kill-and-recover to the CLI with their
equivalence proofs (round7-plan.md MG-945; research equivalence-checklist.md rows E05, E08, section 1 conditions 1-10,
section 5.5, row O10; shared M1 design D1-D9 in specs/930-mg-930-migrate-e02-to-cli/research.md; template M4 specs
940/941). E05's class list and item generator as registered; E08's kill points as registered and no-resend on
recovery; E08 keeps its kill-and-recover loop in the step list; E08 n = len(seen) <= 1000, near the exact binomial
limit, kept as registered."

## Clarifications

### Session 2026-12-07

Autonomous run: each answer is the recommended default, recorded as a reversible lead decision (no question asked).

- Q: Which revision is the oracle for the old side of the comparison? → A: the merge-base of the group branch before
  the first script rewrite commit, exported with `mg_evidence equiv export --old-rev`; each report names its sha.
- Q: How do both sides run reduced, non-registered draws when the old scripts have no override for every value? → A:
  the same overrides on both sides; new side `--test-overrides` (E05 PER_CLASS and the test-only SEED_SHIFT; E08
  N_HISTORIES, N_CALIBRATION, SEED, CAL_SEED), old side a test-only shim that sets the module constants before
  `analyze(ctx)` and, for E05's inline seed formula, wraps the module's `random.Random` so every draw seed is shifted
  by SEED_SHIFT; on both sides the listed item `seed` stays the formula value and the shift appears only in the
  `overrides` block; the old scripts stay unedited. Song lists (E05 BRIEFS, E08 ALL_SONGS) are not overridable
  because E08 indexes `h % 24`; the planted root holds a song under each of the 24 names.
- Q: How is E08 compared when kill outcomes depend on wall-clock time? → A: two comparisons. (1) Byte comparison of
  old and new on the planted simulated store (the old test's Sim, as a test-only planted studio both sides call) with a
  deterministic clock shim (perf_counter returns a counter, sleep is a no-op) in both the old module and the new step
  list. (2) Replay on the real studio: the new step list runs bounded on the slot's binaries and records every reply,
  exit (or timeout) and duration; the old script then runs against a test-only replay studio that returns those
  recorded replies in call order with the recorded durations as clock deltas, and its histories.json and result.json
  must equal the new analysis's byte for byte; a replay call whose argv differs from the recorded one fails the
  comparison. Timing fields are therefore compared, but only on the same recorded durations.
- Q: Which concrete inputs stand in for the 24 R6-004 songs? → A: development MGL songs (tests/fixtures/mgl/genres)
  copied under `main-01` .. `main-24` on a planted root (cycled in a fixed order), plus, only if a class applies to no
  development song, a constructed song written by the test from a development song (class S); E05 PER_CLASS 2 and
  SEED_SHIFT 10000000 (draw seeds 30261203 + ..., on no registered list); E08 3 calibration and 6 histories with SEED 31100000 and CAL_SEED 31200000. The 24 R6-004
  songs are never inputs to an old or new run here.
- Q: What is the not_run failure-path case? → A: the runner's not_run record for the entry selected on a planted root
  with a missing predecessor, compared old and new.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - E05 validator error rates as a step list (Priority: P1)

The research lead runs E05 through the repository runner. Today scripts/experiments/e05/analysis.py (256 lines) builds
900 labelled items by seeded text edits of the 24 R6-004 songs (12 invalid and 6 valid-but-unusual classes, 50 items
each), sends each item through `studio plan lint` and each observed invalid item through `studio plan apply --replace
--dry-run`, and computes the per-class rates, the patch-path visibility, the false-reject rate and the primary
false-pass rate (Wilson 95% interval, one-sided exact binomial p against 0.05). After the migration the item generator
and every tally live in the E05 command of `mg_evidence entry`; the script is a step list that asks that command for
the items, makes the same studio calls per item, records each result and asks the E05 analysis for every run file and
the outcome.

**Why this priority**: E05 is a primary (family C05-R2); its false-pass rate is the validator's error bar.

**Independent Test**: on synthetic items (class S: development MGL songs under the R6-004 file names on a planted root,
draw seeds shifted off every registered list, two items per class) old and new give identical items.json,
per-class.json and result.json, and the item files are byte-identical.

**Acceptance Scenarios**:

1. **Given** the synthetic inputs on a planted root and the slot's binaries, **When** old and new run in dry mode,
   **Then** the item files, items.json, per-class.json and result.json are byte-identical and the studio calls are the
   same in argv, order and count.
2. **Given** the generator on development songs, **When** the new command writes the items, **Then** class order, labels,
   seeds, song choice (the next song when a rule does not apply or leaves the text unchanged), file names, text and
   sha256 equal the old generator's for all 18 classes (pinned behaviour).
3. **Given** a catalog without `plan lint` or `plan apply`, **When** E05 runs, **Then** both give the same not_estimable
   record; **Given** planted lint replies where no invalid item is observed, **Then** both give the same
   `no invalid item observed` record.
4. **Given** planted replies with a false pass above the bar, a false reject, an invisible patch, an internal reject
   (exit 1) and a crashed call, **When** E05 runs, **Then** both give the same outcome, reason text, exclusions and
   per-class rows.

### User Story 2 - E08 kill-and-recover as a step list with the loop kept in Python (Priority: P1)

E08 runs 20 calibration histories and then 1,000 scripted histories, each on a fresh workspace imported from an R6-004
song, with one step per history stopped at a moment uniform in [0, d] (d the calibration median of that operation),
followed by a reopen and a read-back of every accepted revision. The next call depends on earlier replies (revision
heads, the kill, the reopen), so the loop stays in the step list (plan input-file contract); the history scripts, the
calibration medians, the recovery classification, the tallies and the outcome move to the E08 command of
`mg_evidence entry`.

**Why this priority**: E08 is a primary (family C09-R1); it is the durability evidence for the workspace service.

**Independent Test**: on a planted studio (class P: the old test's simulated in-memory store, with a deterministic
clock) old and new give identical histories.json and result.json; on the slot's real studio (class S: development
songs under the R6-004 names, seed bases on no registered list, 3 calibration and 6 histories) the old script replaying
the new run's recorded replies gives the same files as the new analysis.

**Acceptance Scenarios**:

1. **Given** the planted studio with no loss, planted losses, a half-present write, a refused reopen, missed kills and a
   missing command, **When** old and new run with the same deterministic clock, **Then** histories.json and result.json
   are byte-identical and the calls are the same in argv, order, count and timeout.
2. **Given** a bounded real-studio run of the new step list, **When** the old script replays its recorded replies and
   durations, **Then** histories.json and result.json are byte-identical to the new analysis's.
3. **Given** the history scripts, **When** the new command writes them, **Then** song, steps, stopped step and stop
   fraction of every history and calibration history equal the old `script()` draws (pinned: kill points as
   registered).
4. **Given** any killed step, **When** recovery runs, **Then** the stopped call is never sent again and recovery makes
   only reopen (`info`, up to 3 attempts) and read-back (`revision show`) calls (pinned: no-resend on recovery).
5. **Given** a calibration that completes no call of an operation, or a catalog or runner without a needed command,
   **When** E08 runs, **Then** both give the same not_estimable record and coverage.

### User Story 3 - Evidence the research lead checks at merge (Priority: P2)

Per entry: the equivalence report (inputs, classes, per-field verdicts), the failure-path cases, the constants census,
the required-versus-optional key census, the pinned-behaviour tests, the proposed path-map rows and `freeze --check`.

**Why this priority**: a group with any different field or an input outside the allowed classes is returned before
merge.

**Independent Test**: read equivalence/e05.md and e08.md and run the named CTests.

**Acceptance Scenarios**:

1. **Given** the merged branch, **When** `research.r7_equiv_e05`, `research.r7_equiv_e08`, `research.r6_e05` and
   `research.r6_e08` run, **Then** they pass and `freeze --check` prints OK.
2. **Given** a result with an `overrides` block, **When** it is checked as registered, **Then** it is rejected; a
   registered-mode run asking for the override test mode is refused.
3. **Given** an equivalence verdict planted as failing, **When** the equivalence CTest runs, **Then** the test fails
   (a failed verdict never passes silently).

### Edge Cases

- A recorded file unlisted, from another run id, missing or with a different sha256, or no listing: the analysis
  refuses with the MG-909 reason and a technical-failure record.
- An extra, missing, reordered or changed studio call against the expected call plan: reported by the call-log check.
- E05: a lint call that times out or exits outside 0..10 excludes the item (`timeout` or `crash exit N` on unit
  `<id>|lint`) and no apply call is made for it; an apply call that does so excludes `<id>|apply` and leaves the item's
  visibility unknown; exit 1 on lint is an internal reject, not an exclusion.
- E05: a class whose rule applies to no song makes the old generator raise; the new command stops with a technical
  failure of the whole run (the same unit class as the old raise, condition 5), never a dropped class.
- E08: a failed import or `info` after import, or a failed `branch create`, excludes the history with the old reason
  (`import exit N`, `info exit N`, `branch create exit N`); a non-stopped step that times out or crashes excludes it
  (`timeout`, `crash exit N`); a reopen that times out or crashes excludes `<id>|recovery`.
- E08: a stopped call that finishes before its moment is a missed kill (recovery state null, counted in
  `missed_kills`); a reopen that never succeeds lists every accepted revision as lost (`never reopened (<code>)`); a
  refused merge (exit 7) is not an acceptance.
- E08: the exact binomial runs at n = len(seen) <= 1000, near the exact limit of about 1,030 (registered; not changed).
- A recorded studio result that lacks a required key: technical failure (exit 5) naming the key and the recorded file
  (no default, no dropped row); an optional key (per the emitter citation) keeps the old default; an empty value the
  product emitted is kept as is.
- Where an old entry raised, the new technical-failure record matches the class of unit the old raise produced
  (condition 5): a crash never becomes an excluded unit and an excluded unit never becomes a crash.
- No registered entry runs on registered inputs in this feature; the holdout, its backup and the sealed briefs are
  never read; any search under out/ or the repository root prunes out/r6-holdout first.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: scripts/experiments/e05 and e08 analysis.py MUST each become a plain step list of 50-120 lines that keeps
  the runner interface (`analyze(ctx)` and the `RAW_TABLE_NOT_REPRESENTABLE` attribute) and contains no generator,
  scoring, statistics, census, classification or tally code; a source check fails on a planted statistics, tally or
  random-draw function in either.
- **FR-002**: E05's item generator MUST move to the E05 command and give byte-identical item files and listing rows
  (id, class, label, song, seed, sha256) to the old generator: the frozen class list (12 invalid, 6 valid, in order),
  50 items per class, seed 20261203 + 1000 (k + 1) + i, start song (i mod 24) + 1 and the next song when the rule does
  not apply or leaves the text unchanged, with Python's seeded random draws reproduced exactly.
- **FR-003**: E05 MUST keep the old studio calls with the same argv, order and count: the catalog check, per item `plan
  lint --mgl FILE`, and per invalid item whose lint call completed (exit 0..10) `plan apply --mgl FILE --input SONG
  --replace --dry-run`.
- **FR-004**: The E05 analysis MUST compute every record as the old script: the lint classification (passed, rejected,
  internal, excluded), the lint error code, the apply visibility, items.json, per-class rows (rate with Wilson
  interval rounded to 6 places, passed, internal, excluded, error type), the patch-path row and invisible list, the
  internal rejects, per-class.json, the secondary block, and the primary (false-pass rate on observed invalid items,
  Wilson interval, one-sided exact binomial p against 0.05, MDE, false passes) with the outcome order not_estimable,
  support (p < 0.05 and rate < 0.05), contrary (Wilson upper bound above 0.05) and null, and the old reason texts.
- **FR-005**: E08's history scripts MUST move to the E08 command and equal the old `script()` draws for every history
  (seed SEED + h) and calibration history (seed CAL_SEED + k, plus its `other` song draw): song, four steps with the
  merge-to-commit rule, stopped step and stop fraction.
- **FR-006**: E08 MUST keep its loop in the step list with the old argv, order, count and timeouts: the catalog check,
  per history the runner's workspace import and `info`, `branch create --name d1` before the first draft commit, each
  step's `plan apply` or `branch merge` call (default timeout 120 s), a `revision show --revision R` after each
  acceptance, the stopped step's call with the timeout frac x d[op], then up to 3 reopen `info` calls (1 s apart), a
  `revision show --revision R` per accepted revision and `revision show --branch B`.
- **FR-007**: The E08 step list MUST get the calibration medians from the E08 command (median of completed durations
  per operation over the recorded calibration calls) before the first history, so the kill moments are computed by
  the C++ from recorded durations.
- **FR-008**: The E08 analysis MUST compute every record as the old script: acceptance and head tracking from recorded
  replies, the recovery record (reopen time, tries, lost revisions with the old reasons, state consistent, detected or
  undetected; null on a missed kill), histories.json, recovery-time median and p95, the partial-write census with its
  Wilson interval, missed kills, stops by operation, calibration, the not-scripted list, and the primary (histories
  with a lost or corrupted revision, Wilson interval, one-sided exact binomial p against 0.01, MDE, rule-of-three
  upper bound when none, loss count, lost list) with the outcome support (p < 0.05 and no loss), contrary (any loss)
  or null, and the old reason texts.
- **FR-009**: E08's recovery MUST never resend a stopped call; a test reads the call log after every kill and fails on a
  `plan apply`, `branch merge` or `branch create` call for that history after the stop.
- **FR-010**: Every studio call and the workspace import MUST go through the runner's recording step (MG-909), listed
  with run id, path, sha256, argv, exit code (or timeout) and, for E08, the call's measured duration; the call-log
  check reports an extra, missing, reordered or changed call against the entry's expected call plan.
- **FR-011**: Each analysis MUST read only recorded files listed in the same run's listing whose sha256 matches,
  refusing otherwise with `recorded.no_manifest`, `recorded.unlisted`, `recorded.other_run`, `recorded.missing` or
  `recorded.hash_mismatch` and a technical-failure record.
- **FR-012**: Each entry's registered constants MUST have one source reported by `describe` (E05: SONGS, BRIEFS,
  PER_CLASS, P0, SEED_BASE, SEED_STRIDE, SEED_SHIFT (0, test-only), CLASSES with labels, RAW_TABLE_NOT_REPRESENTABLE; E08: SONGS, ALL_SONGS, OPS,
  N_HISTORIES, N_CALIBRATION, STEPS, P0, SEED, CAL_SEED, RETRIES, RETRY_WAIT, CALL_TIMEOUT, NEEDED, NOT_SCRIPTED,
  RAW_TABLE_NOT_REPRESENTABLE); step lists and new tests read constants only from it, and a test pins the step list's
  runner attribute `RAW_TABLE_NOT_REPRESENTABLE` equal to `describe`.
- **FR-013**: Overrides MUST exist only in a test mode that writes an `overrides` block into the result and the run
  manifest; the runner refuses the mode in registered mode and the registered result check rejects a result carrying
  `overrides`, with one planted case each per entry.
- **FR-014**: tests/r6/e05 and e08 test files MUST be pointed at the pre-migration analysis exported by `mg_evidence
  equiv export --old-rev` with a diff that changes only the load path; new tests MUST cover each pinned behaviour (E05:
  class list and item generator; E08: kill points and no-resend on recovery) and each assertion of the old test that
  concerns moved logic.
- **FR-015**: The equivalence comparison MUST be mechanical (`mg_evidence equiv`), with the same overrides on both
  sides (new `--test-overrides`, old a test-only shim, old scripts unedited), the merge-base oracle and the runner's
  missing-predecessor not_run case, only on the classes the rows allow: E05 S (development songs under the R6-004
  names, draw seeds shifted off every registered list, reduced items per class), E08 S (development songs under the
  R6-004 names, history and calibration seed bases on no registered list, reduced counts) plus P planted cases on those
  inputs (planted studio replies, the simulated store); never registered mode, the holdout, its backup or the sealed
  briefs, and estimates on S inputs are never written into a summary, message or report. The E05 generator
  identity test with the registered seed formula on development songs is input construction only: it makes no studio
  call and computes no estimate.
- **FR-016**: The feature MUST deliver docs/lab/engineering/rounds/round7/equivalence/e05.md and e08.md: oracle sha,
  inputs and classes, per-field verdicts, failure-path records (technical failure, not_estimable, not_run), constants
  census, required-versus-optional key census, code-identity fields that may differ, timing fields compared only by
  replay (E08) and proposed path-map rows.
- **FR-017**: Every field the analyses read from studio output MUST appear in at least one fixture captured from the
  real studio on a D or S input; a key-presence test fails if an analysis reads a key no real capture contains.
- **FR-018**: Every key the analyses and step lists read from studio output MUST be classed from the product's emitter
  (equivalence condition 10), never by judgement. Required (the emitter writes it on every path): a missing one is a
  technical-failure record with exit 5 naming the key and the recorded file, no default and no dropped row; in a run of
  record it stops the run for a fix and rerun and is never an exclusion. Optional (the emitter can omit it): the
  contract lists it with the src file:line of the omitting path and the condition, and the new code keeps the old
  script's default value for it exactly. Each equivalence report lists every old silent default as required (a
  declared, rule-driven difference seen only on planted missing-key inputs) or optional (default kept, with the emitter
  citation); the per-field comparison runs on real-shaped inputs that carry every required key. Each entry gets one
  planted missing-key case on a required key.
- **FR-019**: Where an old entry raised, the new technical-failure record MUST match the unit class the old raise
  produced (condition 5); one planted case per entry shows it (E05 a class that applies to no song; E08 the runner's
  workspace import raising when the configuration has no binaries).
- **FR-020**: Any CTest that runs an `mg_evidence` verdict MUST print its OK line only on an ok outcome and set a
  `FAIL_REGULAR_EXPRESSION` on a failing verdict, so a failed verdict cannot pass silently; each equivalence CTest has a
  planted failing-verdict case that makes it fail.
- **FR-021**: Entry text, claim-table rules, the multiplicity registry, decision-rules.md and the pre-run rows MUST stay
  byte-unchanged and `freeze --check` MUST pass.
- **FR-022**: CTest MUST register `research.r7_equiv_e05` and `research.r7_equiv_e08` and keep `research.r6_e05` and
  `research.r6_e08` passing, plus the guard tests `research.r7_equiv_e05_failing_verdict` and
  `research.r7_equiv_e08_failing_verdict`, each passing only because its planted failing verdict fails the wrapped
  check (FR-020).
- **FR-023**: The feature MUST make no provider or paid call and MUST keep the Qt-free core rule.
- **FR-024**: E08's exact binomial MUST give the same p as stats.py `binomial_exact` at every n up to 1,000 used by the
  entry (registered n = len(seen) <= 1000); a pinned test checks n = 1000 at k = 0, 1 and 10 and n = 6.

### Key Entities

- **Item** (E05): id, class, label, song, seed, sha256, lint status, lint error code, visibility.
- **Class row** (E05): class, label, items, passed, internal, excluded, k, n, rate, Wilson interval, error type.
- **History script** (E08): seed, song, steps [(op, song)], stopped step, stop fraction.
- **History row** (E08): id, seed, song, steps with result and duration, stop {step, op, moment, killed}, recovery
  {reopen time, tries, lost, state}, accepted revisions with hashes, or the exclusion reason.
- **Recorded input**, **steps file**, **constants description**, **equivalence report** as in the shared design.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: The two scripts are 50-120 lines each with zero generator, scoring, statistics, census or classification
  functions.
- **SC-002**: 100% of compared fields on the allowed inputs are identical; 0 fields different (E08 timing fields
  compared by replay of the same recorded durations).
- **SC-003**: Per entry 3 of 3 failure-path cases match old and new; 5 of 5 recorded-input refusals and the extra and
  reordered call cases give their record; 1 of 1 planted missing-key case fails with a diagnostic naming the key and the
  file; 1 of 1 planted raise case keeps its unit class.
- **SC-004**: 100% of registered constants of each entry appear in `describe` with the old value; 2 of 2 planted
  override cases per entry are refused.
- **SC-005**: Each pinned behaviour has its own passing test (E05 generator identity for 18 of 18 classes; E08 script
  identity for every drawn history and 0 resent calls after a kill); the named tests pass, each equivalence test fails
  on its planted failing verdict, and `freeze --check` passes.

## Assumptions

- MG-907 (equivalence tool), MG-909 (recording step) and MG-900 (proportion statistics: Wilson, exact binomial, rule of
  three, binomial MDE) are on main. Implementation waits for M1's shared entry files (tools/evidence/entries/).
- The shared M1 design D1-D9 applies (specs/930-mg-930-migrate-e02-to-cli/research.md).
- Python's seeded random draws are reproduced with the core's Python-compatible generator (PyRandom).
- The runner's workspace import, song keeping and exclusion calls stay runner-owned and unchanged.
- docs/lab/round6/experiments-path-map.md is research-owned; rows are proposed in the equivalence reports.
