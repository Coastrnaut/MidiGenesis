# Feature Specification: Critique fact matcher and support labeller

**Feature Branch**: `feat/mg-721-741-stats-critique`

**Created**: 2026-12-06

**Status**: Draft

**Input**: User description: "MG-741 (R6-210) Critique fact matcher and support labeller. Theme T27; informs paper
reasons C04-R3, C06-R4, C05-R1 (moves no claim reason). Every critique statement is tied to a measured fact and
locator or flagged as unsupported or contradicted. Construct stated narrowly: support of critique statements by
measured facts, not faithfulness to model internals (Jacovi and Goldberg 2020, doi:10.18653/v1/2020.acl-main.386) and
not musical judgement (atomic support as in FActScore, Min et al. 2023, doi:10.18653/v1/2023.emnlp-main.741).
Failure that must be detectable: a constructed contradicted or unsupported statement is labelled supported.
Test: core.r6_critique_match."

## Clarifications

### Session 2026-12-06

- Q: Where do metric aliases come from? → A: From the registry display names and the prompt-kit fact labels; an unknown alias means unsupported, never guessed.
- Q: How are advice statements handled? → A: Not checkable unless they state an expected measured value, which is then checked as a prediction against the post-change facts when available.
- Q: May the matcher be tuned on the validation set? → A: Forbidden after the first scored run; the first run's report is kept.
- Q: Does this feature contact a provider or change offline behaviour? → A: No. Offline only, zero outbound connections, 0 USD; LLM evidence only from recorded data labelled with model and date; a mock arm would be a pipeline check only.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Each statement gets a support label and the fact it used (Priority: P1)

An experiment runner (E48) or an agent reviewing a critique passes the statements the MG-723 splitter produced and
the measured facts of the song (critic findings, guard facts, `studio analyze --all` values, section spans) to the
matcher. Each statement comes back labelled `supported`, `contradicted` (number outside its stated precision, wrong
direction, wrong locator), `unsupported` (no matching fact, or a metric name that is neither a registry id nor a
known alias) or `not_checkable`, with the locator it named and the fact it was compared with.

**Why this priority**: this is the measurement E48 and the paper's critique-faithfulness reasons rest on; a
contradicted or unsupported statement labelled supported would overstate faithfulness.

**Independent Test**: `core.r6_critique_match` on planted statements of each label against planted facts.

**Acceptance Scenarios**:

1. **Given** a fact "metric M = 0.62" and a statement "M is 0.62" (precision 0.005), **When** matched, **Then** the
   label is `supported` and the map names the fact.
2. **Given** the same fact and "M is 0.71", **When** matched, **Then** `contradicted` with reason `number`.
3. **Given** a located fact "M peaks in VERSE_1" and a statement locating M in CHORUS_2 (or in a bar span outside
   VERSE_1), **When** matched, **Then** `contradicted` with reason `locator`.
4. **Given** a direction fact "M above the set median" and a statement "M is below the median", **When** matched,
   **Then** `contradicted` with reason `direction`.
5. **Given** a statement naming an unknown metric, or a known metric with no fact for this song, **When** matched,
   **Then** `unsupported`.
6. **Given** a taste or advice statement without an expected measured value, **When** matched, **Then**
   `not_checkable`.

---

### User Story 2 - The frozen validation set is scored once and kept (Priority: P1)

The matcher is scored on the 600 statements of the frozen MG-701 set (labels from its separate generator), read only
through its manifest. Each label must equal the construction label or the disagreement is listed. The first scored
run's report is kept; the matcher is not tuned against the set afterwards.

**Why this priority**: the set exists to validate the checker independently of its author.

**Independent Test**: `core.r6_critique_match` scores the set and compares with the committed first-run report.

**Acceptance Scenarios**:

1. **Given** the frozen set, **When** scored, **Then** the report lists per label the agreement counts and every
   disagreeing statement id with both labels, and no constructed `contradicted` or `unsupported` statement is labelled
   `supported` (that is a failure regardless of the report).
2. **Given** a committed first-run report, **When** the test runs again, **Then** the new report equals it byte for
   byte; a change fails the test (a later matcher change needs a new MG id and keeps the first report).
3. **Given** a manifest hash mismatch, **When** the test loads the set, **Then** it refuses and names the file.

### Edge Cases

- A statement naming the metric twice or two metrics: matched to the first registry metric; the second is recorded.
- A number with no stated precision (written as an integer): precision 0.5.
- A located statement without a located fact for that metric: `unsupported` (no matching fact).
- A bar span locator is inside the fact's section when the span lies within the section's start and end bars.
- Advice that states an expected value ("should reach 0.70"): checked as a prediction against post-change facts when
  the caller supplies them, else `not_checkable` with reason `prediction_without_post_facts`.
- Several facts for the same metric: a statement with a locator uses the located fact, a statement with an above or
  below direction uses the direction fact, a plain number statement the metric fact.
- A statement whose only claim is "rises" or "falls" (no fact kind records a change over time): `unsupported` with
  reason `no_fact`; it is never mapped to above or below.
- No statements: an empty map. A song with no facts: every checkable statement is `unsupported/no_fact`.
- Validation set file missing or its hash differs from the manifest: the test refuses and names the file.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The matcher MUST be deterministic, Qt-free, offline and live in the core beside the splitter.
- **FR-002**: Input: the splitter's statements and a fact set (metric facts with value; located facts with section;
  direction facts with above or below and the median; section spans with name, start bar and end bar; optional
  post-change metric facts). Output: per statement one of the labels `supported`, `contradicted`, `unsupported`,
  `not_checkable`; a reason, one of `number`, `locator`, `direction` (contradicted), `no_fact`, `unknown_metric`
  (unsupported), `no_claim`, `prediction_without_post_facts` or the splitter's not-checkable reason (not_checkable),
  empty for supported; the fact id it used; the stated and measured values; and the locator.
- **FR-003**: Labelling order: not checkable first; unknown metric -> unsupported; no fact for the metric (or for the
  statement's kind: located, direction) -> unsupported; wrong locator -> contradicted; wrong direction ->
  contradicted; number outside |stated - measured| <= stated precision (plus 1e-9) -> contradicted; otherwise
  supported. A statement with a known metric and no number, locator or direction -> not_checkable (`no_claim`).
  Advice stating an expected value is checked by the same rules against the post-change fact of the metric when
  supplied, else `not_checkable/prediction_without_post_facts`. Stated precision: 0.5 x 10^-(decimals), divided by
  100 for a percent (the percent itself is read as a fraction); 0.5 for an integer. Section names compare in upper
  case after the splitter's normalisation.
- **FR-004**: Aliases come from the registry display names and the prompt-kit fact labels (the frozen alias table
  of MG-723); an unknown alias is unsupported, never guessed.
- **FR-005**: `core.r6_critique_match` MUST run planted cases of every label, score the frozen set through its
  manifest, fail when any constructed contradicted or unsupported statement is labelled supported, and compare the
  report with the committed first-run report `tests/r6/critique/matcher/validation-report.json` (written only by an
  explicit `--write` run, once; `--write` refuses when the committed report already exists). In the validation run
  the statements are produced by the MG-723 splitter from each item's text; the construction fields are read only to
  score. The first scored run counts only after the planted cases pass; if that run labels a constructed
  contradicted or unsupported statement `supported`, the report is still kept, the test fails, the feature is reported
  failed, and the correction goes to a new MG id instead of tuning against the set.
- **FR-006**: Output MUST be byte-identical across runs (canonical JSON).
- **FR-007**: Offline only, zero outbound connections, 0 USD; no provider is contacted, so there is no fallback or
  provider switch to announce. The Qt-free rule is guarded by the configure-time mg_core link check and CTest
  `governance.qt_free_core`.
- **FR-008**: Evidence: the `core.r6_critique_match` log and the committed report
  `tests/r6/critique/matcher/validation-report.json`.

### Key Entities

- **Fact**: id, kind (metric, located, direction), metric, value, section, direction, median.
- **Statement match**: statement index, label, reason, fact id, stated and measured values, locator.
- **Section span**: id, name, start bar, end bar (inclusive).
- **Validation report**: per-label agreement counts, confusion table, disagreement list, set hash, and the count of
  constructed contradicted or unsupported statements labelled supported.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 0 constructed contradicted or unsupported statements labelled supported.
- **SC-002**: Every disagreement with the construction label is listed with both labels (target: 600 of 600 agree).
- **SC-003**: Two runs give byte-identical output; the report equals the committed first-run report.
- **SC-005**: The 600 statements of the set are matched in under 1 second on the Release build.
- **SC-004**: `ctest --preset windows-msvc-release -R "^(core\.r6_critique_match)"` passes.

## Assumptions

- MG-723 (splitter) and MG-701 (validation set) are on main before implement.
- The facts of the MG-701 set (facts.json) are the measured facts in the test; in product use the caller builds the
  fact set from CriticReport findings, guard facts and `studio analyze --all`.
