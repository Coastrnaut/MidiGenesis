# Feature Specification: E39 specification curve over the final confirmatory primaries

**Feature Branch**: `feat/mg-752-877-client-runbooks` (group branch: MG-752, MG-810, MG-814, MG-807, MG-822, MG-877)

**Created**: 2026-12-06

**Status**: Draft (specify..analyze only in this group: see "Run hold")

**Input**: User description: "MG-822 (R6-128): E39 specification curve over the final confirmatory primaries. Question:
How much do the final confirmatory primaries of Round 6 depend on defensible analysis choices that were not the
preregistered ones? Descriptive. The feature runs the preregistered entry E39 (docs/lab/round6/experiments-r6.md#e39,
entry sha256 `f0dd08789f28f9350955dab5a405007ccb6503eadbed53e0bbffad6fbb1b38be`) unchanged and records its outcome."
Theme T23 (statistical honesty tooling); informs paper reasons C20-R3, C14-R4, C13-R4 and C13-R2; weight census, no
claim family, moves no claim reason. Scope and acceptance: ledger entry MG-822 and docs/lab/round6/prompts.md#r6-128.

## Run hold

E39 runs only after the R6-230 evidence build (MG-769) and after every primary it covers has recorded its registered
run (the ledger dependency list). This group runs specify..analyze only: no analysis script, no run, no result. The
later implement run may pre-build the analysis on planted tables (schedule rule 1); the run of record waits for MG-769
and every listed primary.

## Clarifications

### Session 2026-12-06

Answers from docs/lab/round6/prompts.md#r6-128 (Q1-Q5), recorded without prompting.

- Q: Does E39 make new runs? -> A: None: only re-analysis of stored raw data; a missing raw file makes that primary `not_run` in E39 (FR-003).
- Q: Which primaries? -> A: Exactly the primaries listed in the frozen R6-123 registry's claim-reason families (the final family table), read from the registry, never chosen after results are seen (FR-002).
- Q: Why only the confirmatory primaries? -> A: A multiverse over censuses is meaningless and over every entry multiplies analyses; the curve is kept for the inferential primaries the paper leads with (D4).
- Q: Does a fragile label change the entry's outcome? -> A: No: the frozen outcome and R6-090's Holm adjustment stand; the label is reported beside them and never adds a p-value to any family (FR-006).
- Q: Does this feature contact a provider or change offline behaviour? -> A: No. Offline only, zero outbound connections, 0 USD; LLM evidence only from recorded data (R6-220 corpus loader or stored responses) labelled with model and date; the mock arm is a pipeline check (FR-009).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A robustness label beside each confirmatory result (Priority: P1)

The research lead reads, for every confirmatory primary of the round, the share of defensible analysis specifications
that agree in sign with the frozen result and a label (robust, mixed, fragile), next to the frozen outcome, which is
never replaced.

**Why this priority**: the paper may state a result's robustness only from this entry (D4).

**Independent Test**: `research.r6_e39` runs the runner self-check, then a dry run on a planted robust and a planted
fragile table (the labels must come out robust and fragile), then the registered run.

**Acceptance Scenarios**:

1. **Given** every listed primary has a stored raw table that matches its manifest, **When** E39 runs, **Then** each
   primary gets its same-sign share over every applicable specification and a label: robust (share >= 0.9), fragile
   (share < 0.5), mixed otherwise; the frozen outcome and Holm-adjusted p of the source entry are shown unchanged
   beside it.
2. **Given** the planted robust and fragile control tables, **When** the dry run labels them, **Then** they are robust
   and fragile; **if** either is mislabelled **then** the run is void (the entry's falsifier).
3. **Given** a primary whose raw data are missing or fail their manifest hash, **Then** that primary is `not_run` in
   E39 with its reason and the others are still analysed.

---

### User Story 2 - What moves the effect (Priority: P2)

For each primary the result names the single choice dimension that moves the effect most, the share of specifications
with raw p < 0.05, the median effect and its range, and how often the outcome label (support, null, contrary) changes
across specifications.

**Independent Test**: the dry run on the planted fragile table names the dimension built to move it.

**Acceptance Scenarios**:

1. **Given** the planted fragile table built so that only the zero-handling dimension flips the sign, **Then** the
   result names zero handling as the dimension that moves the effect most.
2. **Given** a dimension that does not apply to a primary (for example zero handling on an unpaired test), **Then** it
   is skipped for that primary and listed as skipped.

### Edge Cases

- More than 512 specifications for a primary: a seeded stratified sample of 512 (seed 20261203), stated in the result.
- A primary whose frozen result is `not_estimable` or `not_run`: E39 lists it as `not_run` for E39 with that reason
  (no sign to agree with).
- A frozen estimate of exactly zero: no sign; the primary is listed with share `not_estimable`.
- Recorded LLM data: technical failures counted as failures (intention-to-treat) is one level of the exclusions
  dimension, per protocol the other; the data stay as recorded with model and date.
- A specification whose estimate cannot be computed on the table (too few units): counted as `not_estimable` in the
  result; it stays in the share's denominator and does not agree in sign (the validated specification curve's rule,
  MG-714), so an incomputable specification can never make a primary look robust.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: E39 MUST run the preregistered entry unchanged: the runner refuses a changed entry (hash check against
  `f0dd0878...`).
- **FR-002**: The primaries MUST be exactly the members of the claim-reason families of the frozen multiplicity
  registry (R6-123), read from it, never chosen after results are seen; reanalysis, census, check and by_construction
  entries are excluded.
- **FR-003**: Only stored raw data are re-analysed: no CLI run, no new song, no provider; each source's raw data are
  hash-checked against its manifest; a missing or mismatching source makes that primary `not_run` with a named reason.
- **FR-004**: The choice dimensions are exactly the six frozen in E39 (unit aggregation, zero handling, exclusions,
  unknown-value policy, test, interval) with their frozen levels; a dimension that does not apply is skipped and listed.
- **FR-005**: The primary metric is the same-sign share per primary with the labels robust (>= 0.9), fragile (< 0.5),
  mixed otherwise; the secondaries are the share with raw p < 0.05, the median effect and range, the dimension that
  moves the effect most, and the outcome-label changes.
- **FR-006**: E39 reports no p-value as its own result, enters no claim family, moves no claim reason, and never
  replaces a frozen outcome or the R6-090 Holm adjustment.
- **FR-007**: The run is void (outcome `not_estimable` with the reason) when a planted control is mislabelled.
- **FR-008**: The result is recorded under docs/lab/engineering/rounds/round6/results/E-39/ with manifest (evidence
  source commit, preset, compiler full version, seeds, fixture-set hash, multiplicity registry hash, script sha256),
  attempts, deviations, result.md and the curves; `not_run` of the whole entry is a blocker.
- **FR-010**: Outcome classes: `support` when both controls are labelled correctly and every registry primary has a
  label or a named per-primary `not_run` reason (a complete descriptive census); `not_estimable` with the reason when a
  control is mislabelled (void) or no primary could be analysed; `null` and `contrary` do not apply (descriptive entry,
  no falsifier as a claim test). Fragile labels never change the outcome class.
- **FR-009**: Offline only: zero outbound connections, 0 USD; LLM evidence only from recorded data labelled with model
  and date.

### Key Entities

- **Primary**: a member of a claim-reason family in the frozen registry (17 at the registry's current state), with its
  source entry, frozen outcome and stored raw table.
- **Specification**: one combination of levels of the applicable dimensions; at most 216 per primary.
- **Curve**: the ordered effects of all specifications of one primary, with the frozen specification marked.
- **Robustness label**: robust, mixed or fragile from the same-sign share.

## Success Criteria *(mandatory)*

- **SC-001**: Both planted controls labelled correctly (2 of 2) before any registered analysis.
- **SC-002**: 100% of the registry's confirmatory primaries appear in the result, each with a label or a named
  `not_run` reason.
- **SC-003**: 0 frozen outcomes or Holm-adjusted p-values changed by the entry.
- **SC-004**: `ctest --preset windows-msvc-release -R "^(research\.r6_e39)"` passes (Total Tests: 1).

## Assumptions

- Every source entry stores its per-unit raw table beside its result (in the run folder, hash-listed in its
  manifest); a source that stores none is `not_run` in E39 (FR-003) and is reported, so the gap is visible.
- The statistics come from the validated stats module only (methods listed in the entry).
