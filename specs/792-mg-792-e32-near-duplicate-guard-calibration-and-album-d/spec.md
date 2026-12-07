# Feature Specification: E32 near-duplicate guard calibration and album duplicate rate (MG-792, R6-105), pre-built to the pre-MG-769 boundary

**Feature Branch**: `feat/mg-792-c5-regex-token` (spec directory `specs/792-mg-792-e32-near-duplicate-guard-calibration-and-album-d`)

**Created**: 2026-12-06

**Status**: Draft (pre-build; the run of record stays open)

**Input**: User description: "MG-792 (R6-105) E32 near-duplicate guard calibration and album duplicate rate. Does the
album near-duplicate guard find planted near-copies (transposed, re-rhythmed, re-voiced, section transplanted) while
sparing intended bible motif reuse, and does it lower the near-duplicate rate of autonomous albums? Run the preregistered
entry E32 (experiments-r6.md#e32, entry sha256 f6124d8e94f0c3a6060eba1d1850085d1fdfbb2033e629604cbca6957b239119)
unchanged and record its outcome. Pre-build: the run of record waits for MG-768 (`studio auto album`) and MG-769
(evidence build freeze)."

## Context

- E32 is a registered contrast entry (docs/lab/round6/experiments-r6.md#e32, frozen in scripts/experiments/frozen.json;
  claim family C18-R4, moves C18-R4; methods cluster_mean_t, wilson_ci, exact_mcnemar, wilcoxon_signed_rank_exact,
  hodges_lehmann, mann_whitney_auc, holm; fallback sign_test; support predicate `holm_p < 0.05 and mean_song_recall >
  0.8 and false_flag_upper <= 0.1`). The repository runner (`python -I scripts/experiments/run_experiment.py E32`) runs
  its analysis, which calls the product only through the studio CLI (`midigenesis_ws studio ...`, JSON in and out).
- Part 1 measures the album near-duplicate guard (`studio album duplicates`, MG-746) on planted copies (R6-018 planted
  transforms of the R6-004 songs, made with `studio lab plant`) and on intended-reuse pairs, calibrating its threshold on
  one fold and testing it on the other (2-fold cross-fit, the E04 folds). Part 2 counts near-duplicate pairs in
  autonomous albums (`studio auto album`, MG-768) with the guard off and on, same seeds.
- Blocking predecessors of the run of record: MG-768 (`studio auto album`, being implemented in another slot) and MG-769
  (evidence build freeze). Further studio steps the analysis needs are checked against the live command catalog at run
  time; any step the catalog does not offer refuses the run with the step named (see FR-002).

## Clarifications

### Session 2026-12-06

Autonomous run (preamble S2): Q1 and Q2 are the prompt's answers; Q3-Q5 are the recommended defaults, recorded as
reversible lead decisions.

- Q: How are the songs split for calibration and test? → A: By song, two folds of 12 songs fixed by the seed list before
  the run (the same folds as E04); 2-fold cross-fit, so every song is a test song once, under the threshold frozen on
  the other fold.
- Q: Does this feature contact a provider or change offline behaviour? → A: No. Offline only, zero outbound
  connections, 0 USD; LLM evidence only from recorded data labelled with model and date; the mock arm is a pipeline
  check.
- Q: What single quantity does the calibration move, given that the guard has one provisional threshold per
  representation and per whole-song or span comparison? → A: One scale factor k applied to all of the guard's
  provisional thresholds at once: a pair's score is the largest ratio of a measured value (whole-song resemblance or
  largest track-span value) to its provisional threshold, and a pair is flagged when its score is at least k (k = 1 is
  the shipped guard). The calibration picks the smallest k whose intended-reuse false-flag rate on the calibration fold
  is at most 0.05, which maximises recall because recall falls as k rises.
- Q: When is the outcome `contrary` rather than `null`? → A: `contrary` when the frozen guard finds none of the test
  copies of some planted type (recall 0 on that type over the 24 test songs) or its intended-reuse false-flag point
  estimate exceeds 0.1 (the entry's "misses planted types or flags intended reuse"); otherwise a failed support
  predicate is `null`.
- Q: What happens when part 2 (album loop) cannot run but part 1 can? → A: The catalog check covers both parts, so a
  missing album-loop step refuses the whole run (`not_run`, blocker); a technical failure of individual album runs is
  an exclusion and part 2 reports what remains, never the primary.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Registered E32 analysis is ready to run (Priority: P1)

An experiment runner invokes the E32 entry on the evidence build. The analysis builds the planted positives and the
intended-reuse and unrelated negatives for the 24 songs, asks the guard about every pair, calibrates the threshold on
one fold under the registered rule, tests it on the other fold (both ways), and returns the primary (mean per-song
recall), its raw p and the secondaries, with an outcome word decided by the entry's support predicate and falsifier.

**Why this priority**: This is the registered analysis; without it E32 cannot produce a result.

**Independent Test**: `research.r6_e32` drives the analysis on a simulated studio CLI with planted guard reports and
compares every number with hand-computed values.

**Acceptance Scenarios**:

1. **Given** a simulated studio CLI whose guard scores make every planted copy exceed the calibrated threshold and
   leave at most the allowed share of intended-reuse pairs above it, **When** the E32 analysis runs, **Then** it
   returns outcome `support` with the mean per-song recall, its one-sided raw p against 0.8, the false-flag Wilson upper
   bound and the per-fold thresholds, and every number equals the hand-computed value.
2. **Given** guard scores under which the mean per-song recall is not above 0.8, **When** the analysis runs, **Then**
   the outcome is `null` (falsifier: recall not above 0.8) and the raw p is still recorded.
3. **Given** guard scores under which the intended-reuse false-flag Wilson upper bound exceeds 0.1, **When** the
   analysis runs, **Then** the outcome is not `support`, and the result names the false-flag conjunct as failing.
4. **Given** fold A's calibration data, **When** the threshold for fold B's test is chosen, **Then** no score of fold B
   is read before fold A's threshold is fixed (the threshold is a function of the calibration fold only), and the
   same holds the other way round.

---

### User Story 2 - Missing studio steps refuse the run instead of producing a partial result (Priority: P1)

The analysis needs several studio steps (planting each copy type, building an album from planted songs, the guard, the
album loop with the guard switched off and on). On a build that lacks any of them the analysis refuses before any song
is planted and names every missing step, so the run ends `not_run` (a blocker), never a partial or silent result.

**Why this priority**: Today's main lacks `studio auto album` (MG-768) and possibly further steps; a run there must not
produce a misleading number.

**Independent Test**: `research.r6_e32` gives the analysis catalogs with one step removed at a time and checks the
refusal names exactly that step and that no plant or guard call was made.

**Acceptance Scenarios**:

1. **Given** a catalog without `auto album`, **When** the analysis starts, **Then** it refuses with the missing step
   named and makes no other studio call than the catalog read.
2. **Given** a catalog without a planting transform the design needs, **When** the analysis starts, **Then** the refusal
   names the transform.
3. **Given** a complete catalog, **When** the analysis starts, **Then** it does not refuse.

---

### User Story 3 - Album duplicate rate with the guard off and on (Priority: P2)

For the E31 arm-A album briefs and seeds, the analysis runs the album loop with the guard off and on (same seeds) and
counts near-duplicate pairs per album under the frozen guard, then compares the paired counts.

**Why this priority**: A secondary of the entry; it needs MG-768 for the run of record.

**Independent Test**: `research.r6_e32` plants per-album pair counts in the simulator and checks the paired Wilcoxon
statistic, the Hodges-Lehmann shift and the per-brief table.

**Acceptance Scenarios**:

1. **Given** simulated albums with more flagged pairs guard-off than guard-on for most briefs, **When** part 2 runs,
   **Then** the secondary reports the paired Wilcoxon raw p and the Hodges-Lehmann shift (on minus off) with its
   interval, and no claim is moved by it.
2. **Given** an album run that crashes or times out, **When** part 2 runs, **Then** the brief and seed are excluded as a
   technical failure, listed with the exit code, and counted.

---

### Edge Cases

- A pair the guard cannot measure (`not_measured` song, `too_few_songs`): the pair is a technical exclusion, listed;
  never scored as a miss or a hit.
- A planted copy that the planting step refuses for a song (for example no inner part to re-voice): excluded as
  technical, counted per type; recall per song uses the copies that exist.
- A song whose positives were all excluded: the song leaves the primary (listed); n is reported. If fewer than 2 songs
  remain the outcome is `not_estimable` with the reason.
- Calibration fold without intended-reuse negatives or without positives: the threshold cannot be chosen; outcome
  `not_estimable` with the reason.
- Ties at the threshold: a score equal to the threshold is flagged (the guard's own rule: flag when the value is at least
  the threshold).
- The related-by-construction song pairs of the deviation log (main-02 with main-03, main-13 with main-15) are never
  used as unrelated or intended-reuse negatives.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The E32 analysis MUST run only through the repository runner and MUST call the product only through
  `midigenesis_ws studio` commands with JSON output; it makes no provider call and no outbound connection.
- **FR-002**: Before any planting or guard call, the analysis MUST read the studio command catalog once and refuse the
  run (runner outcome `not_run`) naming every required studio step the catalog lacks.
- **FR-003**: Part 1 MUST use the 24 R6-004 songs in the two E04 folds of 12 songs, 10 planted positives per song (2 per
  type: exact, transposed, re-rhythmed, re-voiced into an inner part, one section transplanted into another song) and
  100 intended-reuse negatives per fold, plus unrelated pairs, as the entry states.
- **FR-004**: The threshold for each test fold MUST be chosen from the other fold only, by the registered rule (maximise
  recall subject to an intended-reuse false-flag rate of at most 0.05 on the calibration fold, applied as the
  smallest feasible scale factor k over the guard's provisional thresholds, Clarifications Q3), and frozen before the
  test fold's scores are read.
- **FR-005**: The primary MUST be the mean over the 24 test songs of each song's recall under the threshold frozen on
  the other fold, with a one-sided cluster-level t test against 0.8; the raw p is recorded and never adjusted in this
  feature (Holm runs once in R6-090). The pre-named sign test is reported beside it and replaces it only if the t test
  cannot be computed, with the reason.
- **FR-006**: The secondaries MUST include the intended-reuse false-flag rate with its Wilson interval, recall per
  transform type, the recall of the two comparison detectors on the same positives with exact McNemar against the guard,
  part 2 (paired Wilcoxon with Hodges-Lehmann interval, guard off versus on, and arm C counts), and the red-team AUC of
  RT-C18-1; secondaries carry raw p only.
- **FR-007**: The outcome MUST be `support` when the support predicate holds (raw p < 0.05, mean per-song recall > 0.8
  and false-flag Wilson upper bound <= 0.1; the Holm step is the evidence pack's), `contrary` when the frozen guard finds
  none of the test copies of some planted type (recall 0 on that type) or its intended-reuse false-flag point estimate
  exceeds 0.1, `not_estimable` with the reason
  when the primary cannot be computed, and `null` otherwise.
- **FR-008**: Technical failures (crash with exit code, timeout, refusal of a single plant or guard call) MUST be
  excluded, counted and listed in the attempt log; nothing is excluded on a metric value.
- **FR-009**: Related-by-construction song pairs MUST never be used as negatives.
- **FR-010**: Until MG-768 and MG-769 have passed, the feature MUST NOT record a run of record; development runs use
  the simulated studio CLI or the dry-run path only, and the divergence is stated in the feature's notes.

- **FR-011**: Any intended difference from the frozen entry MUST be recorded in the run's deviations.md (and the
  results folder's deviations file), never as an edit of the plan's `Registered analysis`.
- **FR-012**: Verdicts MUST go only into the result's `outcome` field; the runner's existing exit classes (0 ok, 2 usage,
  3 io, 5 validation, 7 refused) are used unchanged and the feature adds no exit code.
- **FR-013**: Run outputs (result, attempt log, manifest, kept songs index) MUST hold no credentials and no absolute
  home-directory paths (paths relative to the repository root, file names only outside it).

### Key Entities

- **Pair**: two songs given to the guard (positive: a song and its planted copy, with copy type; intended-reuse negative:
  two independent songs sharing only declared bible motifs; unrelated negative), with its fold and song.
- **Guard score**: per pair, the guard's measured values per representation (whole-song resemblance, largest track-span
  value), from which the calibrated threshold decides flagged or not.
- **Fold threshold**: the threshold chosen on one fold and applied to the other.
- **Album count**: near-duplicate pairs flagged in one autonomous album (brief, seed, arm guard off, guard on or arm C).

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: On the simulated studio CLI every reported number (per-fold thresholds, per-song recall, mean recall, raw
  p, false-flag rate and Wilson bounds, per-type recall, McNemar counts, part 2 statistics) equals the hand-computed
  value to 1e-9.
- **SC-002**: For each required studio step, removing it from the catalog yields a refusal naming that step, with 0
  plant or guard calls made (one case per step).
- **SC-003**: Planted data covering each outcome class (support, null, contrary, not_estimable) yields that class.
- **SC-004**: The named test `research.r6_e32` passes in the Release test preset.
- **SC-005**: After MG-768 and MG-769 pass, the run of record produces a result file with outcome, estimate, interval,
  raw p, MDE (d 0.52 family level), weight contrast, family C18-R4 and the evidence build source commit.

## Assumptions

- The guard's report carries per pair the whole-song values and the largest track-span value per representation (the
  MG-746 report `mg.album.duplicates/1`), enough to place every pair on one score scale for calibration.
- The comparison detectors come from the same shared detector library: the R6-008 reference screen appears in the
  guard report; the whole-track R6-019 fingerprint Jaccard is read through a studio step listed in the catalog check.
- E31 arm-A album briefs and seeds are the frozen fixtures of the album loop; arm C is the entry's named comparison arm.
- Holm adjustment, the claim table and the paper are outside this feature (R6-090, research lead).
