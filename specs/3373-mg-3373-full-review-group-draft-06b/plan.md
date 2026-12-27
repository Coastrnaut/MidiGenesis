# Implementation Plan: MG-3373 Comparison verdict undefined with reason and effective n, never a tie

**Branch**: `feat/spec-ahead-9` | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

## Summary

A new Qt-free verdict layer in the analysis module, `comparisonVerdict(pairs, options)` and `rankAgreement(x, y)`, sits on
top of the unchanged statistics. It sorts pairs into comparable, tied, changed, unavailable and missing, and it calls the
existing signed-rank test only on the changed pairs. It then turns that result into a status, a reason, a direction and the
effective count. Rank agreement wraps the existing Kendall helper that already gives `too_few` and `constant`. A new
read-only command, `studio stats verdict`, prints both. No existing statistics output changes.

## Technical Context

**Language/Version**: C++20 (MSVC primary; GCC/Clang dev)
**Primary Dependencies**: mg_core (analysis: the statistics port and the ranking helpers)
**Storage**: none
**Testing**: CTest: a core_standalone check program, plus a CLI cmake script
**Target Platform**: Windows x64 (record), Linux and macOS (dev)
**Project Type**: library functions plus one studio command
**Performance Goals**: up to 10,000 pairs in under 1 s (the exact test runs up to 300 changed pairs; above that the
existing normal approximation is used)
**Constraints**: parity outputs byte-identical; no registry row; offline
**Scale/Scope**: one header, one source file, one command, two checks

## Code read for this plan

- `include/midigenesis/analysis/experiment_stats.h:154-157` and `src/analysis/stats/experiment_stats_paired.cpp:250-315`:
  `mg::xstats::wilcoxonSignedRank(diffs, "wilcox")` returns pairs, zeros, n (non-zero pairs), w_plus, w_minus, p_two_sided,
  p_greater, p_less, exact, ties and min_attainable_p. With n 0 it returns p 1 and min_attainable_p 1 (line 259-265). For
  n up to kExactLimit (300) the smallest p is `2 * 2^-n` (line 293). Above that, min_attainable_p is 0 (line 314).
- `include/midigenesis/analysis/ranking.h:79-86` and `src/analysis/ranking.cpp:44-61`: `mg::analysis::kendallTauB` over
  optional values gives {n, tau (optional), reason "" / "too_few" / "constant"}.
- `src/cli/studio/studio_stats.cpp:68-80` (`cmdPaired`: `mergeData(inv.params)`, a known-key set, `usage(...)` for unknown
  keys) and `:913-950` (`addStatsCommands`). It calls the per-file adders declared in `src/cli/studio/studio_core.h:303`
  (for example `addStatsPowerCommand`).
- Sources are found by glob (src/CMakeLists.txt:19), so a new .cpp in src/analysis/stats needs no CMake change.

## Design

1. `include/midigenesis/analysis/comparison_verdict.h` (namespace mg::xstats):
   - `struct VerdictPair { std::string id; std::optional<double> a, b; };`
   - `struct VerdictOptions { std::optional<std::vector<std::string>> expected; bool beforeAfter = false; double alpha = 0.05; };`
   - `struct ComparisonVerdict { std::string status, reason; std::optional<std::string> direction; std::int64_t pairs,
     comparable, tied, effective, missing; std::vector<std::pair<std::string,std::string>> excluded; Json test; Json interval; };`
   - `Result<ComparisonVerdict> comparisonVerdict(const std::vector<VerdictPair>&, const VerdictOptions&)`. Errors:
     `stats.verdict.duplicate_id`, `stats.verdict.non_finite`, `stats.verdict.alpha`.
   - `Json rankAgreement(const std::vector<std::optional<double>>& x, const std::vector<std::optional<double>>& y)`
     gives {status defined/undefined, tau_b or null, n, reason}.
2. `src/analysis/stats/comparison_verdict.cpp`. Its rules apply in this order:
   - no rows and no expected ids gives `undefined` / `no_pairs`;
   - each row with both sides is comparable; equal values are tied. Each other row is excluded with `a_unavailable`,
     `b_unavailable` or `both_unavailable`. In before/after mode the first two are relabelled `applicability_gained` and
     `applicability_lost`;
   - each expected id with no row is excluded as `missing`;
   - comparable 0 gives `undefined` / `no_comparable_pairs`; changed 0 gives `no_observed_change` /
     `all_differences_zero` with interval `{status: undefined, reason: all_differences_zero}`;
   - otherwise `test = wilcoxonSignedRank(b - a over the changed pairs, "wilcox")`:
     - p_two_sided < alpha gives `supported`, with the direction from the sign of the median changed difference;
     - min_attainable_p >= alpha gives `not_supported` / `threshold_unreachable`;
     - anything else gives `not_supported` / `above_threshold`.
   - `estimate` is the Hodges-Lehmann point estimate (`walshMedian`, experiment_stats.h:158) of the changed differences.
     It is null when there are no changed pairs. `interval` is `{status: undefined, reason: all_differences_zero}` for
     `no_observed_change` and `{status: not_computed}` otherwise. An interval is left to split MG-3373c, which can reuse the
     `hl` option of `studio stats paired`.
   - `effective = comparable - tied`. `applicability {lost, gained}` is included in before/after mode.
3. `src/cli/studio/studio_stats_verdict.cpp`: `addStatsVerdictCommand(Registry&)`, declared in studio_core.h beside line
   303 and called from `addStatsCommands`. Params: exactly one of `pairs` (array of {id, a, b} with null as unavailable) or
   `ranks` ({x, y} arrays, null allowed), plus optional `expected`, `mode` (`arms` or `before_after`) and `alpha`. Any other
   key, a non-number value or a library error gives exit 2. Exit codes {0, 1, 2}; side effect read; song optional. The
   catalog and interface index are regenerated.

## Constitution Check

- Qt-free core: analysis module only. PASS.
- Parity: no change to `experiment_stats_*.cpp`, so the stats parity captures stay byte-identical. PASS.
- Decision 325: no registry row. PASS.
- Offline, no provider, no song changed, so stored projects replay unchanged. PASS.

Post-design re-check: PASS.

## Project Structure

```text
include/midigenesis/analysis/comparison_verdict.h          (new)
src/analysis/stats/comparison_verdict.cpp                  (new)
src/cli/studio/studio_stats_verdict.cpp                    (new)
src/cli/studio/studio_core.h                               (one declaration)
src/cli/studio/studio_stats.cpp                            (one call)
tests/core_standalone/comparison_verdict_check.cpp         (new)
tests/core/CMakeLists.txt                                  (registration)
tests/cli/studio/stats/stats_verdict_cli.cmake             (new)
tests/cli/CMakeLists.txt                                   (registration)
tests/resources/generated/reference/cli/command-catalog.md, interface-index.json (regenerated)
```

## Complexity Tracking

About 3 h, so there is no split of this item. The splits are MG-3373b (transition usage and the abrupt/smooth check of
CX015-0133, which needs a research ruling), MG-3373c (adopting the verdict in experiment reports, arm comparisons and the
approval inbox) and MG-3373d (GUI panel, studio window slot).
