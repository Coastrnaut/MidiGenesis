# Feature Specification: Validity results into metric cards and paper tables

**Feature Branch**: `feat/mg-752-877-client-runbooks` (group branch: MG-752, MG-810, MG-814, MG-807, MG-822, MG-877)

**Created**: 2026-12-06

**Status**: Draft (specify..analyze only in this group: see "Implementation hold")

**Input**: User description: "MG-807 (R6-150): Validity results into metric cards and paper tables. Fold E41, E43 and
E44 results into the metric cards and the paper's metric tables through the R6-058 evidence bridge: per-metric
relation, known-groups and monotonicity verdicts, redundancy clusters and the effective number; a summary page lists
failing, redundant and undetermined metrics with their result files." Theme T25 (metric construct validity); informs
paper reasons C13-R1, C13-R2 and C14-R1 and moves no claim reason. Scope and acceptance: ledger entry MG-807
(autocreator.md) and docs/lab/round6/prompts.md#r6-150.

Predecessors: MG-798 (E41, R6-143), MG-800 (E43, R6-148), MG-801 (E44, R6-149), MG-733 (metric cards, R6-147),
MG-679 (results registry, the R6-058 evidence bridge).

## Implementation hold

The E43 result contract (MG-800) is not on main yet, so the mapping of E43 results to the known-groups and
monotonicity card fields cannot be built or tested. This group runs specify..analyze only; implement and converge wait
for MG-800's contract on main. The E41 and E44 parts may be implemented first in a later run; no result of record
exists for any of the three entries before MG-769 (evidence freeze), so every development run uses planted result
files only.

Hold lifted 2026-12-06: MG-800's E43 result contract reached main (merge aec49b619), so implement and converge
run now; the E43 mapping is research R5. The fold of record still waits on MG-769.

## Clarifications

### Session 2026-12-06

Answers from docs/lab/round6/prompts.md#r6-150 (Q1-Q4) and one reversible lead decision (Q5).

- Q: May a card be edited by hand? -> A: Never; cards are regenerated from results (FR-004, FR-007).
- Q: Who changes the paper's wording? -> A: The bridge supplies numbers; wording changes go through the research session (FR-008).
- Q: How are contrary results shown? -> A: On the card and in the summary with the same prominence as passes (FR-006).
- Q: Does this feature contact a provider or change offline behaviour? -> A: No. Offline only, zero outbound connections, 0 USD; it reads stored result files only, and recorded LLM data enters only as already stored in those results (FR-009).
- Q: Where does the fold live? -> A: As a `validity` command of the existing scripts/experiments/evidence.py, which already holds the R6-058 results registry, instead of a new validity.py (CLAUDE.md: add to an existing experiments file unless a new one is clearly needed). Lead decision, reversible.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Cards show validity verdicts that trace to result files (Priority: P1)

The engineering lead regenerates the metric cards after E41, E43 and E44 have results. Every card field that is not
`untested` names the result file it came from, and that file's hash is the one the results registry (the R6-058
bridge) recorded for the entry.

**Why this priority**: a verdict on a card that no result file backs is the failure the feature exists to prevent.

**Independent Test**: `governance.r6_validity_cards_cite_results` regenerates the cards from planted E41, E43 and E44
results and checks every cited hash against the registry; planted mismatches are reported.

**Acceptance Scenarios**:

1. **Given** planted E41, E43 and E44 results recorded in the results registry, **When** the cards are regenerated,
   **Then** every relation, known-groups, monotonicity and redundancy field that is not `untested` cites a card-results
   file whose source result hash equals the registry's `result_sha256` for that entry.
2. **Given** a metric with no row in any result, **When** the cards are regenerated, **Then** every validity field of
   its card reads `untested`.
3. **Given** a result file edited after the registry recorded it, **When** the check runs, **Then** it fails and names
   the entry, the file and both hashes.
4. **Given** a card edited by hand to show a verdict, **When** the check runs, **Then** it fails because the card
   differs from the regenerated one.

---

### User Story 2 - A summary page lists failing, redundant and undetermined metrics (Priority: P1)

The research lead opens one page that lists every metric with a failing relation, a not-supported or undetermined
known-groups or monotonicity verdict, or a redundancy cluster, each with its result file, plus the effective number of
metrics from E44.

**Why this priority**: the paper's metric tables and limitation text read their numbers from this page.

**Independent Test**: `docs.r6_validity_summary` checks the summary's counts against the cards' counts.

**Acceptance Scenarios**:

1. **Given** regenerated cards, **When** the summary is regenerated, **Then** its counts of failing, redundant and
   undetermined metrics and of `untested` fields equal the counts read from the cards.
2. **Given** a contrary E41 result (a relation fails), **When** the summary is regenerated, **Then** the failing
   metric is listed in the same table and type size as the passing ones, with its result file.
3. **Given** an E44 result, **Then** the summary states the effective number of metrics with its interval and result
   file; **given** no E44 result, it states `not run` and no number.

---

### User Story 3 - Null and not-estimable results reach the cards unchanged (Priority: P2)

A result with outcome `null`, `contrary` or `not_estimable` is folded in like a supporting one: nothing is selected.

**Independent Test**: `governance.r6_validity_cards_cite_results` plants a not-estimable E43 result.

**Acceptance Scenarios**:

1. **Given** an E43 result with outcome `not_estimable`, **Then** its metrics' known-groups and monotonicity fields
   read `undetermined` with the citation, never `supported`, and the summary lists them as undetermined.

### Edge Cases

- An entry without a result folder: its fields stay `untested`; the summary names the entry as not run.
- A result folder without a manifest or with an entry hash that differs from the frozen entry: the results registry
  lists a problem; the fold refuses that entry (named reason) and leaves its fields `untested`.
- A metric in a result that is not in the metric registry: the fold refuses the file and names the metric.
- Two results claiming one field of one metric: refused (one source per field, as the card renderer requires).
- An E41 pair that was not checkable or is outside the declarations: the relation stays `untested`.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The fold MUST read E41, E43 and E44 results only through the results registry (R6-058 bridge): an entry
  is folded only when its result file's sha256 equals the registry's `result_sha256` and the registry lists no problem
  for it.
- **FR-002**: For each folded entry the fold MUST write one card-results file (`midigenesis.r6.metric_card_results.v1`,
  citing entry and entry hash) and an index naming each card-results file with the sha256 of the result file it was
  derived from.
- **FR-003**: E41 maps to the per-metric relation verdicts (`holds` for a held pair, `fails` for a violated pair;
  unchecked, outside or inapplicable pairs stay `untested`); E43 maps to known-groups and monotonicity
  (`supported`, `not_supported`, `undetermined`, with estimate and interval where the result has them); E44 maps to
  redundancy (cluster and partners with rho) and the effective number.
- **FR-004**: The cards MUST be regenerated, never edited by hand, by the shipped card renderer from the card-results
  files; a metric with no result row stays `untested`.
- **FR-005**: The fold MUST write a summary page listing failing, redundant and undetermined metrics with their result
  files, the counts of each, the count of `untested` fields, and the E44 effective number with its interval (or
  `not run`).
- **FR-006**: Null, contrary and not-estimable results MUST be shown with the same prominence as supporting ones; a
  not-estimable result gives `undetermined`, never `supported`.
- **FR-007**: The check MUST fail on any card verdict whose citation chain (card -> card-results file -> source result
  hash -> registry) is broken, on a card that differs from its regeneration, and on summary counts that differ from the
  card counts.
- **FR-008**: The fold supplies numbers only; wording in docs/lab/paper/ changes only through the research session, and
  this feature writes nothing there.
- **FR-010**: The existing freshness check of the committed cards (MG-733, `core.r6_metric_cards`) MUST keep
  passing: it renders with the card-results files the fold index lists (none before any result of record).
- **FR-009**: Offline only: zero outbound connections, 0 USD, no provider; it reads stored result files only.

### Key Entities

- **Result file**: results/E-NN/result.json (and the per-pair or matrix files beside it) with its manifest; recorded in
  the results registry with its sha256.
- **Card-results file**: one per folded entry, the card renderer's input format, citing entry and entry hash.
- **Fold index**: card-results file -> source result sha256 and registry row.
- **Validity summary**: docs/lab/engineering/rounds/round6/validity-summary.md.

## Success Criteria *(mandatory)*

- **SC-001**: 100% of non-`untested` card fields cite a card-results file whose source hash equals the registry's
  recorded result hash, on the planted set.
- **SC-002**: Metrics without results: 100% of their validity fields read `untested`.
- **SC-003**: Summary counts equal card counts in 4 of 4 categories (failing, redundant, undetermined, untested).
- **SC-004**: Planted breaks are reported in 4 of 4 cases (edited result, hand-edited card, stale summary, metric not
  in the registry).
- **SC-005**: `ctest --preset windows-msvc-release -R "^(governance\.r6_validity_cards_cite_results|docs\.r6_validity_summary)"` passes (2 tests).

## Assumptions

- The card renderer (`studio metrics card --all --results ... --markdown`, MG-733) accepts card-results files and
  writes every citation as file, file sha256 and entry hash; no C++ change is needed.
- Results of record exist only after MG-769; until then the committed summary states `not run` for all three entries
  and the cards stay `untested`.
- "The paper's metric tables" are the summary page and the cards' index, which the paper cites; docs/lab/paper/ is not
  edited (FR-008).
