# Tasks: Rank-biserial effect size in `studio stats paired` (MG-1919)

**Input**: plan.md, research.md, data-model.md, contracts/stats-paired-rank-biserial.md

## Phase 1: Setup

- [ ] T001 Confirm the current output of `studio stats paired` and its captures in tests/r6/stats/r7/captures/paired-*.json (baseline for the diff of T008)

## Phase 3: User Story 1 + 2 - the key, wilcox and Pratt (P1)

**Independent test**: the four hand values of the contract (13/15, 0.6, null, 0.8).

- [ ] T002 [US1] In src/cli/studio/studio_stats.cpp cmdPaired add `rank_biserial` (zero method not pratt) or `rank_biserial_pratt` (pratt) from `xstats::signedRanks`, "null when W+ + W- = 0", exactly one key always present (FR-001..FR-004)
- [ ] T003 [US1] In src/cli/studio/studio_stats.cpp pairedCatalog describe both keys (number or null) in the output schema (FR-008)
- [ ] T004 [US1] Add hand-value cases to tests/r6/stats/r7/cases/paired.txt (captures `paired-rb-ties` [1,1,-1,2] and `paired-rb-pratt` [0.4,-0.1,0.7,0.2,0.0,0.5] pratt)

## Phase 4: User Story 3 - independent oracle (P2)

- [ ] T005 [P] [US3] Add oracle method `rank_biserial` (args diffs, zero_method) in tests/oracles/stats_methods/paired.{h,cpp} and its table entry in tests/oracles/stats_methods/main.cpp, standard library only; update tests/oracles/stats_methods/PROTOCOL.md rows for rankBiserial
- [ ] T006 [US3] Add parity entries and rows (wilcox with ties, Pratt with a zero) and one planted `rank_biserial` value in tests/oracles/stats_methods/parity/cases.json (FR-007)
- [ ] T007 [P] [US3] In tests/r6/runner/test_stats_parity.py paired_expected add the same key from stats.py `_signed_ranks`, None when W+ + W- = 0 (FR-006)

## Phase 5: Polish

- [ ] T008 Re-record the paired captures with `-DWRITE=ON` and check the diff adds only the new key (SC-003)
- [ ] T009 Build `midigenesis_studio_core midigenesis_ws mg_oracle_stats_methods mg_core_tests`; run `cli.r7_stats_paired`, `governance.r6_stats_parity_native`, `governance.r6_stats_parity`, `core.r7_stats_paired`, `governance.interface_index`, `governance.r6_test_honesty`

## Dependencies

T001 -> T002 -> T003/T004 -> T008; T005 -> T006; T007 independent; T009 last.
