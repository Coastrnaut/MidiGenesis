# Feature Specification: E05 validator error-rate study

**Feature Branch**: `feat/mg-765-781-album-seq-exp`

**Created**: 2026-12-06

**Status**: Draft (pre-built before MG-769)

**Input**: MG-771 (R6-021), theme T5; kind experiment; cost offline. Runs the preregistered entry E05
(docs/lab/round6/experiments-r6.md#e05, entry sha256
`3f5b21d23a2753400a729cef5b13a080b3b16cfa0539f7111d9c97166df6a635`) unchanged. Evidence weight contrast, claim family
C05-R2 (Holm), may move C05-R2; informs C05-R3 and C01-R2.

## Divergence note

Pre-built before MG-769 (schedule rule 1); pass needs the frozen-build run after MG-769, in bulk through MG-786.
Specify..implement..converge run with tests on development fixtures only (a simulated studio CLI and a bounded run of
the analysis with the slot's Release binaries; dry runs are never of record). MG-721 (statistics library validation) is
not on main when this is written: E05 is a contrast entry, so the runner refuses it (`not_run: method_not_validated`)
until scripts/experiments/validated_methods.json lists `exact_binomial` and `wilson_ci` as validated. The analysis
calls the MG-721 function `stats.binomial_exact` (feat/mg-721-741-stats-critique) and the existing `stats.wilson`; the
test supplies a labelled stand-in for `binomial_exact` while MG-721 is not on main. The registered run on the R6-230
evidence build, with result.md, per-class.json and manifest under docs/lab/engineering/rounds/round6/results/E-05/,
stays the one open task.

## Why

The paper (C05) says MGL plans are checked before they change a song. E05 measures how often the checks pass invalid
MGL (false pass) or reject valid MGL (false reject), and whether an invalid plan is visibly refused on the path that
applies a plan to a song.

**Who**: the engineering agent running the experiment and the research lead reading its result.

## Clarifications

### Session 2026-12-06

- Q: Which edits make the items? → A: (lead decision, reversible) seeded text edits of the 24 frozen R6-004 songs
  (tests/fixtures/r6/main/songs), labels from construction. 12 invalid classes: unknown keyword, invalid note name,
  rhythm and motif length mismatch, reference to an undefined theme, duplicated track, invalid metre, tempo out of
  range, unbalanced brace, unknown engine, inverted register range, invalid key, invalid chord symbol. 6 valid but
  unusual classes: added comment and blank lines, extra spaces after separators, reordered track lines, a theme renamed
  consistently, tempo at an edge of the valid range (40 or 220), an unusual title (non-ASCII letter, one letter, long).
  The class list and each edit rule are frozen in contracts/e05-classes.md before any run.
- Q: How are the 50 items of a class drawn? → A: item i (0..49) uses song main-NN with NN = (i mod 24) + 1 and the
  seed 20261203 + 1000 x (class index + 1) + i; when the edit does not apply to that song (for example only one track
  to reorder) or leaves the text unchanged, the next song in order is used. 900 items, 600 invalid.
- Q: What counts as a pass, a reject and a technical failure? → A: the check is `studio plan lint` (parse, semantic
  validation and lint in one call). An item passes when the call exits 0; any R6-061 non-zero exit (2..10) is a reject.
  An exit 1 (`studio.internal`, an internal error) is a reject without a located diagnostic: counted as a reject for the
  rates and listed separately as a secondary, because it is a bug and never a verdict. A crash (an exit code outside
  0..10) or a timeout is a pre-declared technical failure: excluded, counted and listed.
- Q: What is patch-path visibility? → A: for each invalid item, `studio plan apply --mgl <item> --input <its song>
  --replace --dry-run` (the path that applies a plan to a song, writing nothing); visible when the call exits non-zero
  with an error code in the envelope. The rate is over the invalid items with an observed apply call.
- Q: The frozen songs main-02 and main-03 share one interval sequence and main-13 and main-15 one motif (research
  deviation log 2f4ad7b85). Does that matter here? → A: no: E05 items are edits of single songs and labels come from
  the edit, not from song similarity; the pairs are named so a reader knows they were considered.
- Q: Does this feature contact a provider or change offline behaviour? → A: No. Offline only, zero outbound
  connections, 0 USD, no product change.
- Q: In which order are the outcome rules applied, given that the entry's falsifier is the Wilson upper bound above
  0.05? → A: (lead decision, reversible) first `support` when the support predicate holds on the raw p (p < 0.05 and
  rate < 0.05); otherwise `contrary` when the Wilson 95% upper bound of the false-pass rate is above 0.05 (the
  falsifier); otherwise `null`. R6-090 re-evaluates the predicate on the Holm-adjusted p.
- Q: How is the MDE stated? → A: as the smallest true false-pass rate below 0.05 that the one-sided exact test detects
  with power 0.8 at the achieved n, given as the distance 0.05 - p1 (about 0.02 at n = 600).
- Q: What happens when the runner falls back to the pre-named fallback (wilson_ci)? → A: the analysis does not change
  its primary; a refused `exact_binomial` is the runner's `not_run: method_not_validated` blocker until MG-721
  validates it, and a fallback run is a logged deviation decided by the lead, never automatic.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - False-pass rate of the validator (Priority: P1)

The agent runs E05 through the preregistered runner. The analysis generates the 900 labelled items, runs the check on
each through the studio CLI and reports the overall false-pass rate on the 600 invalid items with its Wilson 95%
interval and the raw one-sided exact binomial p against 0.05 (H1: below 0.05).

**Why this priority**: this is the entry's primary.

**Independent Test**: `research.r6_e05`.

**Acceptance Scenarios**:

1. **Given** a validator that rejects every invalid item, **When** the analysis runs, **Then** the false-pass rate is
   0, the raw p is 0.95^600, the support predicate on the raw p holds and the outcome is `support`.
2. **Given** a validator that passes a planted share of invalid items above 0.05, **When** the analysis runs, **Then**
   the rate, interval and p are reported and the outcome is `contrary` (Wilson upper bound above 0.05).
3. **Given** a build whose catalog lacks `plan lint`, **When** E05 runs, **Then** the outcome is `not_estimable` with
   the reason and a coverage table.

### User Story 2 - False rejects, per-class rates, patch path (Priority: P2)

The analysis reports the false-reject rate over the 300 valid items (Wilson interval), the rate of every class (listed
without tests), the internal-error rejects, and the patch-path visibility rate, written as per-class.json.

**Why this priority**: the entry's secondaries.

**Independent Test**: `research.r6_e05`.

**Acceptance Scenarios**:

1. **Given** a planted false reject in one valid class, **When** the analysis runs, **Then** that class's rate and the
   overall false-reject rate show it.
2. **Given** an invalid item that `plan apply --dry-run` accepts, **When** the analysis runs, **Then** it counts as not
   visible on the patch path and is listed.
3. **Given** an invalid item that ends with an internal error, **When** the analysis runs, **Then** it is a reject for
   the rates and is listed under internal-error rejects.

### Edge Cases

- A crash or timeout excludes that item only; when more than 0 primary items are excluded the primary is computed over
  the observed items and the exclusions are listed (the entry's exclusion rule); when all are excluded the outcome is
  `not_estimable`.
- A generated "valid" item that the validator rejects is a false reject, never relabelled after the run.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: E05 MUST run through the R6-002 runner with the frozen entry hash, reaching the product only through
  studio CLI commands with JSON output.
- **FR-002**: Items: 12 invalid and 6 valid classes x 50 items (900), generated deterministically from the 24 R6-004
  songs by the frozen rules in contracts/e05-classes.md; each item's class, song, seed, label and sha256 recorded in
  items.json.
- **FR-003**: Primary: overall false-pass rate on the 600 invalid items, Wilson 95% interval, raw one-sided exact
  binomial p against 0.05 (H1: below), MDE at the achieved n. Support predicate (applied on the Holm-adjusted p in
  R6-090): `holm_p < 0.05 and false_pass_rate < 0.05`; the result records the raw p and the predicate on the raw p.
- **FR-004**: Secondaries: false-reject rate on the 300 valid items (Wilson); per-class rates without tests;
  internal-error rejects (count, items); patch-path visibility rate (Wilson) with the invisible items listed;
  per-class.json beside the result.
- **FR-005**: Outcome, in this order: `not_estimable` when the check command is missing or no invalid item is observed;
  `support` when the predicate holds on the raw p; `contrary` when the Wilson 95% upper bound of the false-pass rate is
  above 0.05 (the falsifier); `null` otherwise. The MDE is 0.05 - p1, p1 the largest true rate detected with power 0.8.
- **FR-006**: Only pre-declared technical failures are excluded; each is counted and listed in attempts.jsonl.
- **FR-007**: No provider, no network, 0 USD; no product change.

### Key Entities

- **Item**: class, label (invalid or valid), song, seed, sha256, lint exit, error code, apply exit (invalid only).
- **E05 result**: outcome, primary (false-pass rate, interval, p_raw, mde, n), secondaries, per-class table.

## Success Criteria *(mandatory)*

- **SC-001**: All 900 items are generated identically on rerun (same sha256 list).
- **SC-002**: On planted validators the analysis returns the expected outcome in 100% of the planted cases (all
  rejected -> support, a planted false-pass share -> contrary, missing command -> not_estimable).
- **SC-003**: 0 provider or network contacts in every run.
- **SC-004**: `ctest --preset windows-msvc-release -R "^(research\.r6_e05)$"` passes.

## Assumptions

- `studio plan lint --mgl FILE` exits 0 with no errors and 4 or 5 with located diagnostics; `studio plan apply --mgl
  FILE --input SONG --replace --dry-run` writes nothing and exits non-zero on a plan with errors. The analysis discovers
  both from the catalog and checks the adapter on the frozen build.
- A development pre-run of the generator on the slot build found that `METER 4/0` ends in `studio.internal` (exit 1,
  "Rational: zero denominator") instead of a located validation error; it is reported to the lead as a product finding
  and counted under internal-error rejects, not fixed here.
