# Implementation Plan: MG-506 Variant ranking

**Branch**: `506-mg-506-variant-ranking` (worktree branch `worktree-agent-a3ec55a21e8212cf4`) | **Date**: 2026-12-01 | **Spec**: [spec.md](spec.md)

## Summary

Qt-free ranking in `mg_core` (`include/midigenesis/orchestration/variant_ranking.h`,
`src/orchestration/variant_ranking.cpp`). `rankVariants(song, candidates, criteria)` validates inputs (1..64 distinct
records of one task; at least one metric criterion or a positive preference weight; registered symbolic metrics;
weights > 0; preference weight >= 0; variety 0..1; target band 0 <= low <= high <= 1), loads every candidate
(hash-verified), computes `analysis::computeSymbolicMetrics` on each version and `analysis::objectiveValue` per metric
criterion (unknown stays unknown), and - with a preference weight - the MG-504 summary's Bradley-Terry strength s per
compared candidate as 1 / (1 + e^-s) (uncompared = unknown; sufficiency and label kept). Relevance = weighted mean of
known values; known share of weight recorded. Order: greedy maximal marginal relevance over tiers (tier 0 = has a
relevance (and, with "unknown last", no unknown criterion); tier 1 = has unknowns under "unknown last"; tier 2 = no known
criterion), selection value = (1 - variety) x relevance - variety x max fingerprint similarity (`invariantFingerprint`,
`compareFingerprints`) to the already placed candidates; ties: known share, then input order. Each row gets an
explanation; the ranking gets `inputsHash` = SHA-256 over canonical {candidates, criteria, choices used, metric schema,
schema}. Nothing is written. `rankTaskVariants(task)` ranks every stored candidate of a task. The undocked
`VariantRankingPanel` chooses criteria (metric, sense, weight; your choices weight; variety; unknown placement), ranks,
and shows positions with explanations; it has no approve or promote control.

## Technical Context

**Language/Version**: C++20, MSVC /W4 /WX; Qt 6 Widgets.

**Primary Dependencies**: MG-363, MG-274 (`objectiveValue`, `senseName`), MG-270 (`invariantFingerprint`,
`compareFingerprints`), MG-504 (`preferenceSummary`, `activePreferences`), `sha256Hex`.

**Storage**: none (read-only).

**Testing**: `core.variant_ranking` (Qt-free): candidates whose bar-1 additions give different measured values; oracle
recomputes objective values and the weighted mean independently and sorts; an unknown-value fixture (a metric that is
unknown on the fixture) proves unknown never counts and "unknown last" moves the row; preferences: values equal
1/(1+e^-s) of an independent `fitBradleyTerry`, uncompared candidates unknown, label shown; variety: a near-duplicate (two
candidates with identical melodic-rhythmic content, differing only in velocity) gets penalty = variety x similarity with the explanation naming the earlier position; refusals; repeat / reopen /
read-only identical; zero events written; 64-candidate timing printed. `test_variant_ranking_panel` (offscreen).

**Constraints**: Qt-free, no network, deterministic.

## Constitution Check

| Principle | Status |
|---|---|
| II Deterministic core | Pass. |
| V Test-first | Pass. |
| VI No quality claims | Pass: note says order follows chosen criteria, metrics are measurements, choices are the person's. |
| Studio 2.0 (no auto-promotion; person approvals) | Pass: no approve path; nothing written. |

Post-design re-check: pass.

## Project Structure

```text
include/midigenesis/orchestration/variant_ranking.h, src/orchestration/variant_ranking.cpp
src/gui/variant_ranking_panel.{h,cpp}
tests/core_standalone/variant_ranking_check.cpp, tests/candidate_feedback.cmake, tests/gui/test_variant_ranking_panel.cpp
docs/round3/research/mg-506-variant-ranking.md, docs/research/*, docs/round3/ux/capability-map.md
```

## Thread and transaction boundaries

Read snapshots only. UI thread (64 small candidates; measured in the core test).

## Complexity Tracking

None.
