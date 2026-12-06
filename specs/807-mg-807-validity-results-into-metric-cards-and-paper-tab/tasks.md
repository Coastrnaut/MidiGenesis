# Tasks: Validity results into metric cards and paper tables (MG-807)

**Input**: specs/807-mg-807-validity-results-into-metric-cards-and-paper-tab/ (spec, plan, research, data-model,
contracts/validity-command.md, quickstart)

**Tests**: requested, test-first (governance.r6_validity_cards_cite_results, docs.r6_validity_summary).

**Hold**: specify..analyze only in this group. E41/E44 tasks may be implemented in a later run; the E43 tasks (T010,
part of T013) wait for MG-800's result contract on main. No result of record is used before MG-769.

## Format: `[ID] [P?] [Story] Description`

## Phase 1: Setup

- [ ] T001 Register CTest governance.r6_validity_cards_cite_results (`python -I scripts/experiments/evidence.py validity test --studio $<TARGET_FILE:midigenesis_ws>`, label governance, PASS_REGULAR_EXPRESSION `r6_validity_cards_cite_results: OK`, TIMEOUT 600) and docs.r6_validity_summary (`... validity summary-check`, label docs, `r6_validity_summary: OK`) in tests/governance/CMakeLists.txt inside an `if(Python3_FOUND AND TARGET midigenesis_ws)` block (summary-check needs no binary and sits beside governance.r6_results_registry); re-run `cmake --preset windows-msvc-ninja`; `ctest -N -R` gives Total Tests: 2
- [X] T002 Add the `validity` dispatch (`write`, `check`, `summary-check`, `test`) to main() in scripts/experiments/evidence.py with exit codes 0/2/3/5 only and a JSON summary `mg.r6.validity/1` on stdout (contract)

## Phase 2: Foundational

- [X] T003 Write the self-test skeleton `validity test` in scripts/experiments/evidence.py: a temporary root with a copied experiments file and registry, planted results/E-41, E-43, E-44 folders (result.json, manifest.json, pairs.json or matrix file) recorded through `results_build`; it fails until the fold exists
- [X] T004 Implement the bridge read in scripts/experiments/evidence.py: call `results_build(root)`; fold an entry only when its registry row has `result_sha256` equal to the on-disk result.json hash and no problem names it; otherwise record `refused` with the reason (FR-001)

## Phase 3: User Story 1 - Cards cite result files (P1)

**Independent test**: governance.r6_validity_cards_cite_results.

- [X] T005 [US1] Add the failing self-test cases to `validity test`: every non-`untested` field cites a card-results file whose index row names the registry `result_sha256` (US1/AC1, SC-001); an unregistered metric leaves all fields `untested` (US1/AC2, SC-002); an edited result.json fails naming entry, file and both hashes (US1/AC3); a hand-edited card fails as differing from its regeneration (US1/AC4); a metric not in the registry is refused (SC-004)
- [X] T006 [US1] Implement the E41 mapping in scripts/experiments/evidence.py: pairs.json `state` held -> "holds", violated -> "fails", every other state omitted (FR-003, Research R3)
- [X] T007 [US1] Implement the E44 mapping from results/E-44/matrix.json: per-metric `redundancy` {cluster, partners [{metric, rho in [-1, 1]}]}; drop the duplicated-metric control column (not a registered metric); cluster label = alphabetically first metric id of the cluster, `none` with no partners for a metric in no multi-metric cluster (FR-003, data-model)
- [X] T008 [US1] Write the card-results files docs/lab/engineering/rounds/round6/results/validity/E-NN.json (`schema` "midigenesis.r6.metric_card_results.v1", `entry`, `entry_hash` 64 lowercase hex) and index.json (`mg.r6.validity_index/1`: file, sha256, entry, source_result, source_result_sha256; refused; not_run) (FR-002, data-model)
- [X] T009 [US1] Re-render the cards with one call `midigenesis_ws studio metrics card --all --results <relative files> --markdown docs/lab/engineering/rounds/round6/metric-cards --overwrite`; implement `validity check` (chain check link by link, then a fresh rendering to a temporary folder compared byte for byte) (FR-004, FR-007)
- [X] T010 [US1] Implement the E43 mapping (known_groups and monotonicity: supported / not_supported / undetermined with estimate and interval) per MG-800's result contract - HELD until that contract is on main
- [ ] T011 [US1] Update tests/r6/metric_cards/metric_cards_check.cpp so the committed-pages freshness check renders with the card-results files the fold index lists (none before any result of record) (FR-010); run core.r6_metric_cards through the build token

## Phase 4: User Story 2 - Summary page (P1)

**Independent test**: docs.r6_validity_summary.

- [X] T012 [US2] Add the failing cases: summary counts equal card counts in 4 categories (failing, redundant, undetermined, untested) (SC-003); a stale summary is reported (SC-004); a contrary E41 result is listed in the same table as passes (US2/AC2); the E44 effective number with interval and file, or `not run` (US2/AC3)
- [X] T013 [US2] Write docs/lab/engineering/rounds/round6/validity-summary.md from the renderer's `--all` JSON: failing relations, known-groups/monotonicity not supported or undetermined, redundancy clusters, untested counts, effective number; each row names its card-results file and source result (FR-005); E43 rows wait on T010
- [X] T014 [US2] Implement `validity summary-check` re-deriving the counts from the committed card pages and printing `r6_validity_summary: OK (failing F, redundant R, undetermined U, untested T)`

## Phase 5: User Story 3 - Null and not-estimable results (P2)

- [X] T015 [US3] Add the planted not-estimable E43 case (fields `undetermined` with citation, never `supported`; listed as undetermined in the summary) and a null E41 case shown like a passing one (FR-006) - E43 part HELD with T010

## Phase 6: Polish

- [X] T016 Commit the no-result state: index.json with no files and E-41, E-43, E-44 under not_run, cards unchanged (all `untested`), summary `not run` (plan decision 7)
- [X] T017 [P] Add the validity command row to scripts/experiments/README.md
- [ ] T018 Run both CTests, `ctest --preset agent-ninja-release -R "^(governance|docs)\."` and core.r6_metric_cards through the build token; confirm docs/lab/paper/ is unchanged (FR-008) and no network or provider is used (FR-009)

## Dependencies

- Phase 1 -> Phase 2 -> US1 (T005..T009, T011) -> US2 (T012..T014) -> US3 (T015) -> Polish.
- T010, the E43 part of T013 and T015 wait for MG-800's contract; the rest does not.

## Parallel opportunities

- T017 beside anything; T006 and T007 touch separate functions of one file and run in sequence.

## Implementation strategy

MVP: E41 relations into the cards with the chain check (T001-T009, T011). Then the summary, then E43 when its contract
lands. Results of record are folded only after MG-769.

## Phase 7: Convergence

- [X] T019 Refuse an entry whose side file (pairs.json, metrics.json, matrix.json) is malformed (missing keys, wrong types) with a reason naming the file, instead of a traceback, and add a planted malformed-side case to `validity test` in scripts/experiments/evidence.py per FR-001 and contract exit codes (partial)
- [X] T020 Add the planted null E41 case of T015 (outcome null, listed in the Entries table like a supporting result) to `validity test` in scripts/experiments/evidence.py per FR-006 / US3 (partial)
