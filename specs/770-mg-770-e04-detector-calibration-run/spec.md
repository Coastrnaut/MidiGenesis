# Feature Specification: E04 detector calibration run

**Feature Branch**: `feat/mg-765-781-album-seq-exp`

**Created**: 2026-12-06

**Status**: Draft (pre-built before MG-769)

**Input**: MG-770 (R6-020), theme T5; kind experiment; cost offline. Runs the preregistered entry E04
(docs/lab/round6/experiments-r6.md#e04, entry sha256
`3fb19d7d05c2368910b839c700b7c6219e3db636d5f58e5d13735352bae992bf`) unchanged. Evidence weight contrast, claim family
C15-R2 (Holm), may move C15-R2; informs C18-R2, C19-R2 and C14-R3.

## Divergence note

Pre-built before MG-769 (schedule rule 1); pass needs the frozen-build run after MG-769, in bulk through MG-786.
Specify..implement..converge run with tests on development fixtures only (a simulated studio CLI and a bounded run of
the analysis with the slot's Release binaries; never of record). E04 is a contrast entry, so the runner refuses it
(`not_run: method_not_validated`) until MG-721 writes scripts/experiments/validated_methods.json with
`cluster_mean_t`, `wilson_ci`, `cluster_bootstrap_ci`, `mann_whitney_auc` and `holm` validated. The analysis calls the
MG-721 function `stats.cluster_mean_t` (feat/mg-721-741-stats-critique) and the existing `stats.wilson`,
`stats.cluster_bootstrap_ci` and `stats.auc_mann_whitney`; the test supplies a labelled stand-in for `cluster_mean_t`
while MG-721 is not on main. The registered run on the R6-230 evidence build, with result.md, cases.json and manifest
under docs/lab/engineering/rounds/round6/results/E-04/, stays the one open task.

## Why

The paper (C15, C18, C19, C14) says the motif finder, the development detector and the originality screen find motif
recurrence and transformed reuse. E04 measures how often they find planted transforms (recall) and how often they flag
unrelated music (false positives), so the paper can state measured rates with intervals instead of a claim.

**Who**: the engineering agent running the experiment and the research lead reading its result.

## Clarifications

### Session 2026-12-06

- Q: Which pairs of frozen songs are related by construction, and how are they treated? → A: main-02/main-03 (same
  interval sequence +3 +2 -2 -3 -2 -2 and onset pattern; MG-746 flags their LEAD verse spans at 1.0) and
  main-13/main-15 (BELL_LINE and PETAL, both G4 Bb4 Ab4 in Eb major, different rhythm). Source: research deviation log
  docs/lab/paper/v2/deviation-log.md, research/paper commit 2f4ad7b85 (2026-12-06), decided before any run on
  construction, not on a detector value. The list is copied into the analysis with that source commit (the run does not
  read research files). A negative whose motif song and negative song form such a pair is never an unrelated negative:
  false-positive rates are reported without these pairs (primary view) and with them (sensitivity view), and every flag
  on such a pair is named. The fixture set and entry hash are unchanged.
- Q: What is a planted case and when is it detected? → A: one `studio lab plant` call per song x transform x level
  (24 x 7 x 4 = 672; seed from tests/fixtures/r6/main/planted-transform-seeds.json for the song and transform, the
  same seed for every level). Each case has its planted occurrences (labels). The detector runs on the planted song with
  the case's labels; the case is detected when every planted occurrence is overlapped (same track, overlapping tick
  span) by a reported non-source match. The detectors report only matches at their shipped thresholds, so the primary
  uses the shipped threshold with no tuning.
- Q: What are the negatives? → A: (lead decision, reversible) one negative per song x transform per source: the case's
  level-1 labels (its source motif) run against a song that does not contain that motif. (a) R6-004 songs: for song number s (1..24)
  and transform index t (0..6) the negative song is song ((s + t) mod 24) + 1 (never s itself); (b) engine-generated songs:
  the 5 genre-preset plans tests/fixtures/mgl/genres/*.mgl in name order, file index (7 s + t) mod 5; (c) the MG-286
  stored MGL files read through the R6-220 corpus loader (accepted plans with a matching hash), in loader order, index
  (7 s + t) mod count. 168 per source, 504 in total (the entry asks for at least 112 per source). A negative flags when
  the detector reports any match. A source whose files are absent from the checkout (the MG-286 evidence is local only)
  is reported `not_estimable` for its rate, with the reason; the primary does not depend on negatives.
- Q: How are the originality screen's cases defined? → A: the screen (R6-008) compares a song against labelled
  reference songs. Positive: references = the case's original song, scored song = the planted song; negative:
  references = the motif's song, scored song = the negative song. Hit = outcome `hit` at the shipped threshold, score =
  `max_overlap`. The planted song shares all other material with its reference, so screen recall is near-trivial and
  reported as such; the screen's informative figure is its false-positive rate.
- Q: Which folds does the calibrated-threshold secondary use? → A: (lead decision, reversible) the 24 songs shuffled by
  `random.Random(20261203)`; the first 12 are the calibration fold, the other 12 the test fold. E32 must use the same
  two folds (named in the result for E32 to import). The case score of a detector is, for a positive, the smallest
  over the planted occurrences of the largest score of a non-source match overlapping it (0 when an occurrence is
  missed) and, for a negative, the largest score of any reported match (0 with none); for the screen it is
  `max_overlap` in both. On the calibration fold the threshold on the case score is the one that maximises recall minus
  false-positive rate (ties: the higher threshold); its recall and false-positive rate on the test fold are reported.
- Q: How are support, contrary and null decided? → A: support when the raw one-sided p of the cluster-level t test of
  per-song recall against 0.8 is below 0.05 and the mean per-song recall is above 0.8 (the support predicate on the
  raw p; R6-090 re-evaluates it on the Holm-adjusted p); otherwise contrary when the falsifier holds (motif-finder
  recall below 0.5 for any transform type, all 7 being types the paper says are detected); otherwise null. A support
  result whose falsifier also holds names the failing types in its notes.
- Q: The entry asks for "secondaries Holm within the entry", but the runner accepts a p-value only at the primary's
  raw p. How are the secondaries tested? → A: (lead decision, reversible) the secondaries are reported as estimates
  with intervals (song-cluster bootstrap for recalls and AUC, Wilson for false-positive rates) and carry no p-value in
  the result; no within-entry Holm is computed by the analysis (Holm runs once, in R6-090). The mismatch with the entry
  text is reported to the lead; the entry is not edited.
- Q: Which negatives enter the ROC AUC and the calibrated threshold? → A: the primary view: all observed negatives of
  all sources except those on a related-by-construction pair, against all observed positives of the detector; the AUC
  with the related pairs included is reported as the sensitivity view beside it.
- Q: When is the pre-named fallback (sign test on per-song recall above 0.8) used? → A: never automatically: a refused
  `cluster_mean_t` is the runner's `not_run: method_not_validated` blocker until MG-721 validates it; a fallback run is a
  logged deviation decided by the lead.
- Q: What is the primary p when every song has the same recall (the t test has no variance)? → A: (lead decision,
  reversible) when all per-song recalls are equal and above 0.8, the limit p = 0 is used (the t statistic tends to
  infinity); when equal and at or below 0.8, p = 1; the result names the case. The interval is then a single point.
- Q: Does this feature contact a provider or change offline behaviour? → A: No. Offline only, zero outbound
  connections, 0 USD, no product change; recorded MGL is read only through the corpus loader, no model is called.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Motif-finder recall at the shipped threshold (Priority: P1)

The agent runs E04 through the preregistered runner. The analysis plants every case through the studio CLI, runs the
all-voices motif finder (R6-019) on each and reports the mean per-song recall over the 24 songs with a song-cluster
bootstrap 95% interval and the raw one-sided p of the cluster-level t test against 0.8.

**Why this priority**: this is the entry's primary.

**Independent Test**: `research.r6_e04`.

**Acceptance Scenarios**:

1. **Given** a detector that finds every planted occurrence, **When** the analysis runs, **Then** the mean per-song
   recall is 1, the interval and p are reported and the outcome is `support`.
2. **Given** a detector that misses one transform type entirely, **When** the analysis runs, **Then** that type's
   recall is 0, it is named under the falsifier and the outcome is `contrary` unless the support predicate holds.
3. **Given** a build whose catalog lacks `lab plant` or `lab detect`, **When** E04 runs, **Then** the outcome is
   `not_estimable` with the reason and a coverage table.

### User Story 2 - Secondaries: development detector, screen, false positives, AUC, calibrated threshold (Priority: P2)

The analysis reports the development detector's and the screen's recall the same way, the false-positive rate of each
detector per negative source (Wilson interval, primary view without the related pairs and sensitivity view with them,
flags on related pairs named), recall by transform type, ROC AUC per detector with a song-cluster bootstrap interval,
and the calibrated threshold with its test-fold recall and false-positive rate, written as cases.json.

**Why this priority**: the entry's secondaries.

**Independent Test**: `research.r6_e04`.

**Acceptance Scenarios**:

1. **Given** a planted flag on the pair main-02/main-03, **When** the analysis runs, **Then** it is absent from the
   primary-view false-positive rate, present in the sensitivity view and named.
2. **Given** missing MG-286 files, **When** the analysis runs, **Then** source (c) is `not_estimable` with its reason
   and the other sources are reported.
3. **Given** scores that separate positives from negatives, **When** the analysis runs, **Then** the AUC is 1 and the
   calibrated threshold separates the folds' cases.

### Edge Cases

- A crash or timeout of a plant or detect call excludes that case (counted and listed); a song with no observed case
  has no recall and is listed; when fewer than 2 songs have a recall the primary is `not_estimable`.
- A plant that yields no occurrence label is excluded as a technical failure with that reason.
- Every song with the same recall: the primary p follows the limit rule in Clarifications.
- Related pairs appear in source (a) only (main-02 motifs against main-03 and the reverse; main-13 against main-15
  and the reverse when the rotation pairs them).

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: E04 MUST run through the R6-002 runner with the frozen entry hash, reaching the product only through
  studio CLI commands with JSON output.
- **FR-002**: Positives: 24 songs x 7 transforms x 4 levels = 672 planted cases with the frozen planted-transform
  seeds; negatives as defined in Clarifications (168 per source).
- **FR-003**: Primary: mean per-song recall of the motif finder at the shipped threshold (n = 24 songs), song-cluster
  bootstrap 95% interval (10,000 resamples, seed 20261203), raw one-sided p of the cluster-level t test against 0.8,
  MDE (d 0.52 times the observed per-song SD). Support predicate `holm_p < 0.05 and mean_song_recall > 0.8`.
- **FR-004**: Secondaries (estimates with intervals, no p-values): development detector and screen recall; false-positive rate per detector and source with
  Wilson intervals in two views (without and with the related pairs, flags on them named); recall by transform type;
  ROC AUC per detector with a song-cluster bootstrap interval (primary and sensitivity views); calibrated threshold and its test-fold recall and
  false-positive rate.
- **FR-005**: Outcome order: not_estimable, support (predicate on the raw p), contrary (falsifier), null.
- **FR-006**: Only pre-declared technical failures are excluded; each is counted and listed in attempts.jsonl.
- **FR-007**: cases.json (every case and negative with its detector results) is written beside the result.
- **FR-008**: No provider, no network, 0 USD; no product change.

### Key Entities

- **Case**: song, transform, level, seed, occurrences, per detector: detected, score.
- **Negative**: source, motif song, transform, negative song or file, related pair flag, per detector: flagged, score.
- **E04 result**: outcome, primary, secondaries, coverage.

## Success Criteria *(mandatory)*

- **SC-001**: Every planted case and negative is observed or listed with its exclusion reason.
- **SC-002**: On planted detectors the analysis returns the expected outcome in 100% of the planted cases (all found ->
  support; a type missed -> falsifier named; missing command -> not_estimable).
- **SC-003**: Flags on related pairs never enter the primary-view false-positive rate (planted check).
- **SC-004**: 0 provider or network contacts in every run.
- **SC-005**: `ctest --preset windows-msvc-release -R "^(research\.r6_e04)$"` passes.

## Assumptions

- `studio lab plant --song F --transform T --level L --seed N --out F.mgproj --labels-out L.json` (R6-018) writes the
  planted song and its labels; `studio lab detect --song F --detector motif|development --labels L.json` reports
  `matches` and `report.occurrences` (start and end ticks, track, source flag) at the shipped threshold;
  `studio screen --references R.json --score F` reports `outcome` hit|clear and `max_overlap`. The analysis discovers
  the commands from the catalog and checks the adapter on the frozen build.
- The cross-track near-duplicate guard is calibrated in E32 only, never here.
