# Implementation Plan: Validity results into metric cards and paper tables

**Branch**: `feat/mg-752-877-client-runbooks` | **Date**: 2026-12-06 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/807-mg-807-validity-results-into-metric-cards-and-paper-tab/spec.md`

## Summary

A `validity` command of scripts/experiments/evidence.py folds the E41, E43 and E44 results, read only through the
results registry (MG-679, the R6-058 bridge), into card-results files (`midigenesis.r6.metric_card_results.v1`), runs
the shipped card renderer (`midigenesis_ws studio metrics card --all --results ... --markdown ... --overwrite`) to
regenerate docs/lab/engineering/rounds/round6/metric-cards/, and writes
docs/lab/engineering/rounds/round6/validity-summary.md. Two checks guard it: the citation chain from every card to the
registry, and the summary counts against the cards. E43 waits on MG-800's result contract (implementation hold).

## Technical Context

**Language/Version**: Python 3.10+ (`python -I`, standard library only), in the existing scripts/experiments/evidence.py
**Primary Dependencies**: the results registry functions in evidence.py (`results_build`), the shipped `midigenesis_ws`
studio CLI (card renderer, MG-733); no C++ or src/ change
**Storage**: docs/lab/engineering/rounds/round6/results/validity/ (card-results files and index.json),
docs/lab/engineering/rounds/round6/metric-cards/ (regenerated), docs/lab/engineering/rounds/round6/validity-summary.md
**Testing**: governance.r6_validity_cards_cite_results (`evidence.py validity test --studio <exe>`, planted results in a
temporary root), docs.r6_validity_summary (`evidence.py validity summary-check`, committed files); core.r6_metric_cards
(MG-733) keeps checking the committed pages, now rendered with the card-results files the index lists
**Target Platform**: Windows x64, offline
**Project Type**: experiment and paper-evidence tooling (scripts, tests, docs)
**Performance Goals**: a full fold of 124 metrics in under 60 s (one renderer call)
**Constraints**: offline, 0 USD; no hand-edited card; docs/lab/paper/ unchanged; exit codes 0/2/3/5 only (R6-061
classes), a verdict goes in the JSON `outcome`, never in the exit code
**Scale/Scope**: 3 entries, 124 registered metrics, 9 relations per metric

## Constitution Check

- Qt-free core and no core change: PASS (Python and tests only; the renderer is the shipped CLI).
- Offline default, no provider: PASS (stored result files only; FR-009).
- Python tooling only in scripts/experiments/, few files: PASS (added to evidence.py, no new .py file; Clarification Q5).
- Preserve historical evidence: PASS (results are read, never rewritten; null/contrary shown like support, FR-006).
- No fabricated evidence: PASS (a field without a result row stays `untested`; no result of record before MG-769).

## Project Structure

```text
scripts/experiments/evidence.py                          # `validity write|check|summary-check|test` (new command)
scripts/experiments/README.md                            # one row for the validity command
docs/lab/engineering/rounds/round6/results/validity/     # E-41.json, E-43.json, E-44.json card-results + index.json
docs/lab/engineering/rounds/round6/metric-cards/         # regenerated pages and index.md
docs/lab/engineering/rounds/round6/validity-summary.md   # the summary page (new)
tests/governance/CMakeLists.txt                          # the two CTests
tests/r6/metric_cards/metric_cards_check.cpp             # freshness check renders with the index's card-results files
```

## Design decisions

1. Bridge first: `validity` calls `results_build(root)`; an entry is folded only when `result_sha256` matches the file on
   disk and the registry lists no problem for it; otherwise its fields stay `untested` and the refusal is reported.
2. Mapping (FR-003): E41 `pairs.json` rows with state `held` -> `holds`, `violated` -> `fails`, any other state ->
   omitted (`untested`). E43 -> `known_groups` and `monotonicity` per MG-800's result contract (research R5). E44 -> per-metric
   `redundancy` {cluster, partners with rho} from matrix.json (the primary block, without the duplicated-metric control
   column, which is not a registered metric); the cluster label is the cluster's alphabetically first metric id, and a
   metric in the matrix but in no multi-metric cluster gets `{cluster: "none", partners: []}` (tested, not redundant); the effective number and interval go to
   the summary only (the card format has no field for it).
3. Card-results files: one per entry, `entry` = E-NN id, `entry_hash` = the frozen entry sha256; index.json lists for
   each file its sha256, the source result.json sha256 and the registry row id.
4. Cards: one renderer call with every card-results file (relative paths from the repository root, as the renderer
   requires), `--overwrite`; the renderer refuses a second source for one field, so overlapping results fail loudly.
5. Check chain (FR-007): for every card citation, the cited file exists with that sha256, index.json names its source
   result sha256, the registry row has the same `result_sha256`, and result.json on disk hashes to it; then the cards
   are re-rendered to a temporary folder and compared byte for byte.
6. Summary (FR-005): counts per category read from the renderer's JSON (`--all` without `--markdown`), the same source
   the cards are written from; `summary-check` re-derives the counts from the committed card pages and compares.
7. Before MG-769 the committed state is the no-result state: index.json lists no files, every card is `untested`, the
   summary says `not run` for E41, E43 and E44.

## Complexity Tracking

| Item | Why needed | Simpler alternative rejected because |
|---|---|---|
| Index file beside the card-results files | the card-results format allows only schema, entry, entry_hash and metrics, so the source hash cannot live in it | changing the card-results schema needs a C++ change to the MG-733 parser |
