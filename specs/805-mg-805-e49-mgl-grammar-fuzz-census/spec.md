# Feature Specification: E49 MGL grammar-fuzz census (MG-805, pre-build)

**Feature Branch**: `feat/mg-797-806-exp-prebuild3`

**Created**: 2026-12-06

**Status**: Draft (pre-build; run of record pending MG-769)

**Input**: MG-805 (R6-174), preregistered entry E49 (docs/lab/round6/experiments-r6.md#e49, entry sha256
`04b59980f10feeab4d35992469942364c5c1879104d74e6b49e56436ec54348d`), weight check, no claim family, moves no claim
reason. Pre-build under CLAUDE.md schedule rule 1: the only open predecessor is MG-769 (evidence build R6-230); the
studio MGL commands (MG-751) are merged into this branch. Question (E49): is the MGL pipeline crash-free and bounded
on inputs derived from its published grammar, do grammar-derived sentences parse, and do formatting and
representation changes round-trip?

## Clarifications

### Session 2026-12-06

Answers recorded from the R6-174 Spec Kit prompt (Q1-Q4); nothing asked.

- Q: How are product bugs found by the census handled? -> A: Reported as the result with their inputs (arm, mode,
  seed, case index, stage, kind; the seed and index reproduce the case); fixes are separate bugs and never re-run into
  this entry. The studio CLI campaign does not shrink, so findings are listed unshrunk and shrinking is
  `not_estimable` (FR-006).
- Q: Can the time budget change? -> A: No; it is frozen in the entry. A case over the budget is a `timeout` finding
  (a failure in the primary), never an exclusion; only a whole call that crashes or times out is a technical
  exclusion (Edge Cases).
- Q: What are the baseline settings? -> A: MG-166 defaults through `studio mgl fuzz --mode bytes`, with the case count
  matched to the grammar arm (20,000) (FR-002).
- Q: Does this feature contact a provider or change offline behaviour? -> A: No. Offline only, zero outbound
  connections, 0 USD; E49 uses no recorded LLM data (the seed documents are committed MGL files); no mock provider
  arm exists in this entry (SC-003).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Bounded-failure census over the three fuzz arms (Priority: P1)

The research lead reads, for the grammar-coverage arm (valid derivations and invalid-by-construction mutants), the
byte-mutation baseline and the uniform-grammar ablation, how many cases ran, how many ended in a crash, a timeout or
unbounded or unsanitized diagnostics, and the bounded-failure rate of arms 1-3 with the rule-of-three bound when no
failure occurred. The product is reached only through `midigenesis_ws studio mgl fuzz` and `studio mgl roundtrip`.

**Why this priority**: it is E49's primary metric and its falsifier.

**Independent Test**: `research.r6_e49` runs the analysis on a simulated studio CLI whose fuzz reports carry planted
findings and checks counts, rate, bound and outcome.

**Acceptance Scenarios**:

1. **Given** clean fuzz reports for every call, **When** the analysis runs, **Then** the outcome is `support`, the
   primary estimate is 1.0 over all arm 1-3 cases and the rule-of-three bound is 3 / n.
2. **Given** one planted `exception` finding in a grammar call, **When** the analysis runs, **Then** the outcome is
   `contrary`, the finding is listed with arm, seed, stage and case index, and the rate is below 1.
3. **Given** a planted `disagreement` (a valid derivation the parser rejects) or a planted roundtrip finding,
   **When** the analysis runs, **Then** the outcome is `contrary` and the finding is counted under rejected grammar
   sentences or non-idempotent formats.
4. **Given** a fuzz call that times out or exits 1, **When** the analysis runs, **Then** the call is excluded,
   counted and listed, and the census is `not_estimable` as incomplete (never a pass).

---

### User Story 2 - Round-trip properties of the seed documents (Priority: P1)

The lead reads the five formatter round-trip properties P1..P5 on every seed document (the 24 R6-004 songs and the
stored Round 5 MGL), held, failed or skipped per property.

**Independent Test**: a planted `fails` roundtrip on one seed document makes the outcome `contrary` and names the
document and property.

**Acceptance Scenarios**:

1. **Given** every seed document holds P1..P5, **When** the analysis runs, **Then** property rates are 1 and the
   round-trip part of the predicate holds.
2. **Given** a seed document whose P2 fails, **When** the analysis runs, **Then** it is counted as a non-idempotent
   format on a valid document and the outcome is `contrary`.

---

### User Story 3 - Secondaries described per arm (Priority: P2)

The lead reads, per arm, production and alternative coverage, finding counts by kind and stage, invalid-mutant
expectation misses, distinct findings per arm, and the list of preregistered secondaries this build cannot measure
through the studio CLI, each `not_estimable` with its reason.

**Independent Test**: the simulated reports' coverage numbers and planted `expectation` findings appear in the
secondary block without changing the outcome.

---

### User Story 4 - Registered run of record (Priority: P1, open)

After MG-769 (evidence build) passes, the lead runs `python -I scripts/experiments/run_experiment.py E49` on the
evidence build from a clean tree; the result (support, contrary, or not_estimable with its reason) is recorded with
its manifest under docs/lab/engineering/rounds/round6/results/E-49/ with counterexamples/. This task stays open here.

### Edge Cases

- `studio mgl fuzz` accepts at most 5000 requested cases per call and a grammar or uniform call returns fewer cases
  than requested (the campaign stops when coverage saturates; the reply's `cases` is the count run): each 20,000-case
  arm runs as successive calls with seeds 20261203, 20261204, ... until the replies' `cases` add up to 20,000, at
  most 2000 calls (an arm that does not reach its count is incomplete); the bytes arm spreads 20,000 cases over the
  seed documents (one call per document at seed 20261203, at most 5000 cases each).
- A fuzz call that crashes (exit 1, or a non-JSON reply) or times out is a technical exclusion, counted and listed in
  attempts.jsonl and coverage; a census with any excluded call is `not_estimable` (incomplete), never a pass.
- A seed document that does not load in `studio mgl roundtrip` (exit 4) is listed as not loadable, not counted as a
  round-trip failure (the properties are defined on loadable documents).
- Per-case time: the studio CLI reports only the product's hard cap (MG-166 `caseSeconds` 10 s) as `timeout`
  findings; the entry's 2 s budget (the grammar fuzzer's soft budget) is not exposed through the CLI.
- The pre-build never reads out/r6-holdout and contacts no provider.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The analysis MUST call the product only through `midigenesis_ws studio mgl fuzz --mode
  grammar|uniform|bytes` and `studio mgl roundtrip` (runner `ctx.studio`, release configuration), after checking the
  studio catalog lists both commands (`not_estimable` naming the missing command otherwise).
- **FR-002**: Arms: (1+2) grammar mode, 20,000 cases (the product's campaign emits valid derivations and
  invalid-by-construction mutants; their observed split is reported); (3) bytes mode, 20,000 cases over the seed
  documents; (4) uniform mode, 20,000 cases (ablation). Seeds from the 20261203 family listed in the manifest.
- **FR-003**: Finding kinds map to the support predicate: `exception` -> crashes; `timeout` -> timeouts;
  `unbounded`, `unsanitized` -> unbounded diagnostics; `disagreement` -> rejected grammar sentences; `roundtrip`
  findings and failed P1..P5 properties on loadable seed documents -> non-idempotent formats. `expectation` and
  `stability` findings are secondaries only. A finding of any other kind is listed as
  `unclassified` and counts against the predicate (conservative: an unknown failure is never a pass).
- **FR-004**: Primary: bounded-failure rate = share of arm 1-3 cases with no crash, timeout, unbounded or unsanitized
  finding (distinct case per call), as a count and proportion; with zero failures the rule-of-three upper bound 3 / n
  is stated as a bound for the declared generators, not an interval. No p-value (weight check).
- **FR-005**: Outcome: `support` when crashes, timeouts, rejected grammar sentences and non-idempotent formats are all
  zero over a complete census and no unbounded diagnostic occurred (the entry's falsifier names unbounded diagnostics
  beside the predicate's four counts); `contrary` when any is non-zero (findings listed by arm, seed, stage, case index and
  kind, written to counterexamples.json); `not_estimable` with a reason when a command is missing or any call was
  excluded (incomplete). `null` is not used for a census (the entry's null branch is the support case with its bound).
- **FR-006**: Secondaries: per arm cases, valid and invalid split, coverage, findings by kind and stage, distinct
  findings (kind, stage); invalid-mutant expectation misses and the expected-code match rate over all invalid
  mutants ((invalid - expectation misses) / invalid, pooled over classes); round-trip property rates P1..P5; the uniform arm
  compared descriptively. Secondaries not measurable through the studio CLI on this build are reported
  `not_estimable` with a reason: per-class expected-code match (no class in the CLI output), diagnostic stability
  (the CLI runs the campaign without the stability pass), p99 time vs input size (no per-case time in the CLI
  output), the 2 s soft budget count, and shrunk inputs (the CLI campaign does not shrink).
- **FR-007**: The analysis MUST declare its method notes (DEVIATIONS) so the runner writes them to deviations.md:
  the 5000-case cap split, the case-mix of arm 2, the 10 s hard cap vs the 2 s budget and the unmeasured
  secondaries.
- **FR-008**: `research.r6_e49` MUST test the analysis on a simulated studio CLI (stories 1-3 with planted findings,
  excluded calls and missing commands), refuse network and process modules in the analysis, and dry-run the real
  entry with the slot binaries bounded to a few cases per arm when `midigenesis_ws` is present (never of record),
  printing `skip: ...` otherwise.
- **FR-009**: The run-of-record task stays open with a divergence note: pass needs the frozen-build run after MG-769.

### Key Entities

- **Fuzz call**: arm, mode, seed, cases requested and run, valid/invalid split, coverage, findings, exit status.
- **Finding**: arm, seed, mode, stage, kind, case index (and seed document for the bytes arm), predicate class.
- **Round-trip record**: seed document, P1..P5 outcomes, loadable flag.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: On a simulated clean product, the census reports 60,000 arm 1-3 cases, bounded-failure rate 1.0 and the
  bound 5e-5, outcome support.
- **SC-002**: Each planted fault class (crash, timeout, unbounded, rejected derivation, round-trip failure, excluded
  call, missing command) yields the registered outcome.
- **SC-003**: The analysis makes no network or process call and contacts no provider (0 outbound connections, 0 USD).
- **SC-004**: `ctest --preset windows-msvc-release -R "^(research\.r6_e49)$"` passes.

## Assumptions

- Seed documents (lead decision, reversible): the 24 R6-004 songs (tests/fixtures/r6/main/songs/*.mgl) and every
  committed Round 5 MGL file under tests/fixtures/round5/ (the stored Round 5 MGL in the repository).
- Preregistration mismatches (stated here, the frozen entry is not edited): the entry asks 2,000 invalid mutants per
  class over 10 classes; the studio CLI runs the product's own campaign mix and reports only the valid/invalid split,
  so the per-class count is the campaign's; the 2 s per-case budget is reported by the CLI only as the 10 s hard cap;
  stability, p99 slope and shrinking are not reachable through the CLI on this build (FR-006).
- MG-721 statistics helpers (`rule_of_three`) are on main through this branch; the analysis uses stats.py.
