# Research: RP-031 rescope

## D1. Preparation file apart from the report
- Decision: `docs/lab/research-review-audit/rp-031/fill-record.md`; the report is touched only after T6.
- Rationale: an outcome-blind pre-T6 file cannot be confused with results; the skeleton sha stays the reference.
- Alternatives: annotate the skeleton now (rejected: changes its sha before the fill and mixes plan with result).

## D2. Method-8 pin
- Decision: sha256 of `git show 3190b5597:scripts/experiments/stats.py`, `git show 3190b5597:src/analysis/experiment_stats_proportion.cpp`
  and the manifest sha256 of `midigenesis_ws.exe` (5d935f57...). Recompute at fill time.
- Rationale: steer §8 "method-8 bytes and results stay frozen"; the RC1 binary computes the paired interval in the
  proportion code (Newcombe paired score with plain phi, labelled method 10 in comments; b106 F-01).
- Alternatives: hash HEAD files (rejected: post-freeze edits are not the RC1 bytes).

## D3. Slot counting rule
- Decision: an empty slot is an empty cell in a data row of a result table (header and definition tables excluded),
  plus the §4 totals row items and the T7 per-brief rows expanded to 30 briefs. Cells pre-filled by design (arm R cost
  "0 (design ...)", T8 "not part of this release") count as filled.
- Rationale: makes "no empty slot" countable.

## D4. Non-writer review
- Decision: reviewer re-traces every number in T3, T4, §7 and 10 other cells chosen by a stated rule (every third filled
  T7 cell from P001), PASS only with citations.
