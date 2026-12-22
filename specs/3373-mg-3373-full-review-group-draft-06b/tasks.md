# Tasks: MG-3373 Comparison verdict undefined with reason and effective n, never a tie

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/stats-verdict.md
**Feature regex**: `^(backlog\.mg3373\.|cli\.studio_stats_verdict$)`
**Touched-area tests** (the statistics port must stay byte-identical; the command catalog gains one command):
`^(cli\.r7_stats_|core\.r7_stats_|core\.r6_stats_parity_reference$|core\.r6_studio_catalog_schema$|governance\.r6_studio_catalog_docs$)`
(cli.r7_stats_* at tests/cli/CMakeLists.txt:1036-1046; core.r7_stats_* and core.r6_stats_parity_reference at
tests/core/CMakeLists.txt:1504-1526.)

**Planted faults** (each must make its case fail):
- `empty-as-tie`: no pairs reported as `no_observed_change` must fail ac01;
- `missing-as-tie`: a pair with an unavailable side counted as tied must fail ac04 and ac01;
- `full-n`: effective reported as comparable (12, not 2) must fail ac02;
- `p-one-as-evidence`: all-zero differences reported as `not_supported` / `above_threshold` (p 1) must fail ac03 and ac06;
- `tau-zero`: an all-tied ranking reported as defined tau-b 0 must fail ac05;
- `reachable-claim`: 2 changed pairs given `above_threshold` instead of `threshold_unreachable` must fail ac02;
- `parity-drift`: any change in the `studio stats paired` or `association` output must fail cli.r7_stats_paired or
  cli.r7_stats_association (existing captures).

## Phase 1: Setup

- [ ] T001 Bind `mg_ledger bind MG-3373` to this folder. Re-read src/analysis/stats/experiment_stats_paired.cpp:250-315,
  src/analysis/ranking.cpp:44-61 and src/cli/studio/studio_stats.cpp:68-80 and 913-950.

## Phase 2: Foundational

- [ ] T002 Create include/midigenesis/analysis/comparison_verdict.h (namespace mg::xstats) with VerdictPair, VerdictOptions,
  ComparisonVerdict, `comparisonVerdict(...)` and `rankAgreement(...)` as in plan Design 1. Quote the data-model rules in the
  header comment: "effective is never more than comparable", "`no_observed_change` needs comparable of at least 1", "An
  excluded pair is never counted as tied".

## Phase 3: User Story 1 - paired verdict (P1)

**Independent test**: in-memory pair lists in the core check.

- [ ] T003 [US1] Create src/analysis/stats/comparison_verdict.cpp with the plan Design 2 rules in order:
  - errors `stats.verdict.duplicate_id`, `stats.verdict.non_finite` and `stats.verdict.alpha` (alpha outside (0, 1));
  - sort rows into comparable, tied and excluded, and add each `expected` id with no row as `missing`;
  - give `undefined` / `no_pairs`, `undefined` / `no_comparable_pairs` or `no_observed_change` / `all_differences_zero`;
  - otherwise call `wilcoxonSignedRank(b - a, "wilcox")` on the changed pairs. Give `supported` when p_two_sided < alpha,
    with the direction from the median changed difference; give `threshold_unreachable` when min_attainable_p >= alpha;
    give `above_threshold` otherwise;
  - estimate is `walshMedian(changed)` or null, and interval follows plan Design 2.
- [ ] T004 [US1] Create tests/core_standalone/comparison_verdict_check.cpp and register it in tests/core/CMakeLists.txt (the
  mg_test_program pattern, lines 564-568, linking mg_core). PASS_REGULAR_EXPRESSION is "comparison_verdict_check: OK". Tests:
  - `backlog.mg3373.ac01_no_pairs` (CX003-0003): `[]` gives `undefined` / `no_pairs`, effective 0. Three rows that each have
    one null side give `undefined` / `no_comparable_pairs` with three excluded entries;
  - `backlog.mg3373.ac02_effective_n` (CX007-0141): 10 equal and 2 changed pairs give comparable 12, tied 10, effective 2
    and `not_supported` / `threshold_unreachable`;
  - `backlog.mg3373.ac03_three_states` (CX007-0235): all-equal gives `no_observed_change` with an undefined interval; 5
    changed pairs gives `threshold_unreachable` and 6 gives a reachable result; 12 changed pairs all favouring B give
    `supported` / `b_higher` with effective 12;
  - `backlog.mg3373.ac06_identical_modes` (CX015-0133): 8 pairs with identical rendered-mode measures give
    `no_observed_change`, interval `undefined` / `all_differences_zero`, and test null;
  - `errors`: duplicate ids, alpha 0 and a NaN value each give their error code.

## Phase 4: User Story 2 - rank agreement (P1)

- [ ] T005 [US2] In comparison_verdict.cpp, add `rankAgreement` over `mg::analysis::kendallTauB` (ranking.h:84): `defined`
  with tau_b and n, or `undefined` with tau_b null and reason `too_few` or `constant`.
- [ ] T006 [US2] Add `backlog.mg3373.ac05_tau_undefined` (codex-wave-009:101) to comparison_verdict_check.cpp: all tied on one
  side gives `undefined` / `constant` with n; opposite order gives tau_b -1; one item gives `too_few`.

## Phase 5: User Story 3 - applicability change (P2)

- [ ] T007 [US3] Add `backlog.mg3373.ac04_applicability` (CX008-0096) to comparison_verdict_check.cpp. In before/after mode:
  - (0.4, null) gives `applicability_lost`; (null, 0.4) gives `applicability_gained`; (null, null) gives `both_unavailable`;
  - (0, 0) is tied;
  - applicability {lost 1, gained 1};
  - effective excludes the first three rows.
  In arms mode the same rows give `b_unavailable` and `a_unavailable`.

## Phase 6: CLI and polish

- [ ] T008 Create src/cli/studio/studio_stats_verdict.cpp with `addStatsVerdictCommand(Registry&)`. Declare it in
  src/cli/studio/studio_core.h beside line 303, and call it from `addStatsCommands` in src/cli/studio/studio_stats.cpp
  (after line 949). Param parsing follows `cmdPaired` (mergeData, a known-key set, usage). Exit codes {0, 1, 2}, side
  effect read, songOptional, and two catalog examples (exit 0 `no_pairs`, exit 2 for both inputs). Regenerate the command
  catalog and interface index.
- [ ] T009 Create tests/cli/studio/stats/stats_verdict_cli.cmake and register `cli.studio_stats_verdict` in
  tests/cli/CMakeLists.txt beside the cli.r7_stats_ loop (1036). Cases: the five US1 inputs through the command, each usage
  error with exit 2, `expected` with one absent id giving missing 1, and two identical runs byte-equal.

## Dependencies

T001 -> T002 -> T003 -> T004; T005 -> T006 (needs T002); T007 needs T003; T008 needs T003 and T005; T009 needs T008.

## Splits and rulings

- MG-3373b: transition usage and the abrupt/smooth contrast of CX015-0133. It needs a research ruling.
- MG-3373c: adopting the verdict in experiment reports, arm comparisons and the approval inbox, plus a Hodges-Lehmann
  interval.
- MG-3373d: a comparison panel, in the studio window slot.
