# Feature Specification: Multiverse and specification-curve engine

**Feature Branch**: `feat/mg-714-733-multiverse-cards`

**Created**: 2026-12-06

**Status**: Draft

**Input**: User description: "MG-714 (R6-125) Multiverse and specification-curve engine. Why: theme T23 (Statistical
honesty tooling); informs paper reasons C20-R3, C14-R4, C13-R2 (moves no claim reason). Who: experiment runners and
agents scripting the studio CLI, and the lead verifying evidence. Behaviour: every final confirmatory Round 6 primary
can be shown with how much it depends on analysis choices, including the unknown-value policy (C14-R4) and the
reference used (C13-R2). Basis: Steegen et al. 2016, doi:10.1177/1745691616658637; Simonsohn et al. 2020,
doi:10.1038/s41562-020-0912-z; Silberzahn et al. 2018, doi:10.1177/2515245917747646. Acceptance: a planted robust
table is labelled robust, a planted fragile one (effect present under one unknown-value policy only) fragile; the
engine never changes the primary result or writes outside the entry's results folder. Failure that must be
detectable: a planted fragile result is labelled robust, or the engine alters the frozen primary. Named test:
governance.r6_multiverse."

## Clarifications

### Session 2026-12-06

- Q: Which analysis-choice dimensions may an entry declare? → A: Unit aggregation (seed mean, seed median), zero handling (drop, Pratt), exclusions (as registered, technical failures counted as failures), unknown-value policy (exclude, pessimistic, incomparable), test (Wilcoxon, sign test, permutation of the mean), interval (BCa, percentile); an entry may declare fewer.
- Q: Is a multiverse a second primary? → A: No: it is a sensitivity analysis; the paper reports the frozen primary and its robustness label.
- Q: How is the curve drawn? → A: SVG written by the script (no plotting library); the JSON table is the source of truth.
- Q: Does this feature contact a provider or change offline behaviour? → A: No. Offline only, zero outbound connections, 0 USD.
- Q: How is "the reference used" (C13-R2) varied, given it is not among the Q1 dimensions? → A: As an optional reference dimension whose options are the references for which the stored raw data hold a value (one value per reference per unit and seed); the engine never recomputes a reference, and an entry without stored per-reference values declares no reference dimension. (Reversible lead default.)

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A primary carries its robustness label (Priority: P1)

An experiment runner (or the sensitivity entry E39) has finished the registered run of an entry and wants to know how
much the frozen primary result depends on the analysis choices that were not preregistered. The entry declares its
analysis-choice dimensions and their options, with the preregistered option of each marked. The engine re-analyses
the stored raw data of the run under every combination of options (a specification), and labels the primary
`robust`, `mixed` or `fragile` by the share of specifications whose effect agrees in sign with the frozen primary.

**Why this priority**: the paper's reasons C20-R3, C14-R4 and C13-R2 need each confirmatory result shown beside how
much it would move under other defensible choices; without the label a reader cannot tell a robust result from one
that holds only under one choice.

**Independent Test**: planted raw tables with known robustness, run through the engine with `python -I`, receive the
expected labels.

**Acceptance Scenarios**:

1. **Given** a planted raw table whose effect is positive under every option of every dimension, and a frozen
   primary with a positive effect, **When** the engine runs, **Then** at least 90% of specifications agree in sign and
   the primary is labelled `robust`.
2. **Given** a planted raw table whose effect is positive only under one unknown-value policy (and zero or negative
   under the others), and a frozen primary computed under that policy, **When** the engine runs, **Then** fewer than
   50% of specifications agree in sign and the primary is labelled `fragile`, never `robust`.
3. **Given** a planted table whose same-sign share falls between 50% and 90%, **When** the engine runs, **Then** the
   primary is labelled `mixed`.
4. **Given** an entry that declares a reference dimension (two or more references the effect can be measured
   against), **When** the engine runs, **Then** each specification records which reference it used and the curve
   shows the effect per reference.

---

### User Story 2 - The frozen primary is never changed (Priority: P1)

The lead verifying evidence must be sure that the sensitivity analysis is descriptive only: it adds no p-value to any
claim family, never replaces the frozen primary result and writes nothing outside the entry's results folder.

**Why this priority**: a multiverse that could overwrite or re-select the primary would be a garden of forking paths
in reverse; the preregistered result must stay the reported one.

**Independent Test**: the test hashes every file of a planted results folder and its surroundings before and after a
run and compares them.

**Acceptance Scenarios**:

1. **Given** a planted results folder with a frozen result file, **When** the engine runs, **Then** the frozen result
   file is byte-identical afterwards and the only new or changed files are the specification-curve table and its
   drawing inside that folder.
2. **Given** an output path outside the entry's results folder, **When** the engine is asked to write there,
   **Then** it refuses with a usage error (exit 2) and writes nothing.
3. **Given** any run, **When** the curve is written, **Then** it carries no joint test and no p-value field for the
   multiverse as a whole, and it states that the frozen primary stays the reported result.

---

### User Story 3 - Large multiverses are sampled reproducibly (Priority: P2)

Some entries declare enough dimensions that the full factorial exceeds 512 specifications; the engine then analyses
a seeded stratified sample of 512 that always contains the preregistered specification.

**Why this priority**: keeps run time bounded without letting the sample depend on the data.

**Independent Test**: a planted declaration with more than 512 combinations is run twice.

**Acceptance Scenarios**:

1. **Given** a declaration of more than 512 specifications, **When** the engine runs twice, **Then** both runs
   analyse the same 512 specifications, the preregistered one among them, and write byte-identical tables.
2. **Given** a declaration of at most 512 specifications, **When** the engine runs, **Then** every specification of
   the full factorial is analysed.

---

### Edge Cases

- A specification leaves no usable unit (every value unknown and excluded): its effect is recorded as not estimable,
  it counts as not agreeing in sign, and it is listed.
- The frozen primary effect is exactly zero: only specifications with a zero effect agree in sign.
- A declared dimension or option outside the allowed vocabulary, a dimension without a marked preregistered option,
  or a missing raw table: refused with a usage error (exit 2) naming the problem; nothing is written.
- Raw data whose sha256 differs from the one the declaration copies from the run's manifest: refused (exit 2),
  nothing written.
- A frozen estimate in the declaration that differs from the run's stored result: refused (exit 2).
- A single declared dimension with one option: one specification, the preregistered one.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: An entry declares analysis-choice dimensions, each with its options and exactly one marked
  preregistered option. The allowed dimensions and options are: unit aggregation (seed mean, seed median), zero
  handling (drop, Pratt), exclusions (as registered, technical failures counted as failures), unknown-value policy
  (exclude, pessimistic, incomparable), test (Wilcoxon signed-rank, sign test, permutation of the mean), interval (BCa,
  percentile) and reference (the references with stored values); an entry may declare fewer dimensions or options.
- **FR-002**: The engine enumerates the full factorial of the declared options; above 512 specifications it analyses
  a seeded stratified sample of 512 that includes the preregistered specification.
- **FR-003**: Each specification re-runs only the analysis over the stored raw data of the run; the engine never
  starts a studio CLI run, contacts a provider or opens a network connection.
- **FR-004**: For every specification the curve table records the options chosen, the effect estimate, its interval,
  the number of units used, the test's raw p and whether it is below 0.05.
- **FR-005**: The curve reports the share of specifications agreeing in sign with the frozen primary effect, the
  share significant, the median effect and its range, and the dimension whose options move the effect most.
- **FR-006**: The primary is labelled `robust` when the same-sign share is at least 0.9, `fragile` when it is below
  0.5, and `mixed` otherwise.
- **FR-007**: No joint test is computed and no p-value of the multiverse enters any claim family; the frozen primary
  stays the reported result and is read, never written: its estimate comes from the run's stored result file in the
  results folder (a planted table without a result file states its frozen estimate in the declaration; both present and
  different is refused).
- **FR-008**: The engine writes only the curve table (JSON, the source of truth) and its drawing (SVG) inside the
  entry's results folder (the run folder given to the command, holding the run's result and raw data; a sub-folder of
  it is inside), and refuses any other output location with exit 2.
- **FR-009**: Runs are deterministic: the same raw data and declaration give byte-identical outputs.
- **FR-010**: The engine is offline: zero outbound connections, no provider, 0 USD; it is a sensitivity analysis and
  never a second primary. Its outputs and evidence hold no credentials and no personal paths (paths are relative to
  the results folder).
- **FR-011**: The test governance.r6_multiverse runs with `python -I`, offline, and checks the planted robust,
  fragile and mixed tables, the no-change and no-write-outside rules, the sampling and the refusals, and writes its
  self-test record as evidence under `.autonomy/evidence/MG-714/`.

### Key Entities

- **Dimension declaration**: a named analysis choice with its options and the marked preregistered option.
- **Specification**: one combination of options, one per declared dimension.
- **Specification curve**: the table of specifications with effect, interval, n, raw p and significance, plus the
  summary shares, the robustness label and the frozen primary it was compared with.
- **Raw table**: the stored per-unit, per-seed data of the run (values per reference, unknown values marked, technical
  failures marked) that every specification re-analyses.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 3 of 3 planted tables (robust, fragile, mixed) receive their expected label; a planted fragile table is
  never labelled robust.
- **SC-002**: After every run in the test, the frozen result file and every file outside the curve's two output
  files are byte-identical to before (0 unexpected changes).
- **SC-003**: Two runs on the same inputs produce byte-identical curve tables (including a declaration above 512
  specifications, sampled to exactly 512 with the preregistered one included).
- **SC-004**: Every refusal case (unknown dimension or option, missing preregistered mark, missing raw table, raw
  hash mismatch, frozen estimate conflict, output outside the folder) exits 2 and writes nothing.

## Assumptions

- The engine is part of the experiment tooling (offline, standard library, run with `python -I`); it reaches no
  product code.
- E39 and other entries consume the engine later; this feature ships the engine and its planted tests, not any
  registered run.
- Significance for the "share significant" figure uses the raw two-sided p below 0.05 of the specification's test.
