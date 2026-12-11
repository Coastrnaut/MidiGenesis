# Status: RP-209 coverage index research rows (CR-11)

Date: 2026-12-10 ~21:15 EST. Base: research/paper 68ad87f43 working tree. Uncommitted (the research lead commits).
0 edits and 0 commits to `coverage-index.tsv` or its check.

## Files written

- `docs/lab/research-review-audit/rp-209/research-rows-delta.tsv` (104 rows: 3 replaced, 51 RP added, 50 RT added)
- `docs/lab/research-review-audit/rp-209/record.md` (base, counts, steer §7 reconciliation, 19 dispositions, open items)
- `specs/rp-209-coverage-index-research-rows/` spec.md, plan.md, research.md, data-model.md, quickstart.md, tasks.md,
  handoff.md, status.md, checklists/requirements.md, checklists/review.md

## Tasks

- Done (12/14): T001-T008, T010, T012, T013, T014 (converge: merged-count command; RP-031 third replaced row noted).
- Blocked (2): T009 (lead copies dispositions before the allocation window), T011 (lead merges and runs the check).

## Findings

- The lead's index (chore/cr19-living-backlog) is byte-identical to b104 (c1a75fea): 323 rows, R19/REG/RP only.
- The check is registered for 323/40/102/181 and cannot match steer §7's 281 + 50: 139 lead-family entries and the 50
  red-team lines have no family (answers b148 A2-4). Merged with the delta: 424 rows, R19 40, REG 102, RP 232, RT 50,
  0 duplicates, all 11 fields; needs the lead to add the RT family.
- RP-031's row changes under the RP rule (rescope acceptance line), so it is in the delta too.
- Residuals: 16 agree, 3 amend (provider fingerprints per paid cell; reproduction-label vocabulary under MG-1162; cache
  and batch accounting split out with a pre-paid-study trigger).

## Checklists

`grep -c "\- \[ \]"`: requirements.md 0, review.md 0.

## Analyze

0 critical, 0 high, 0 medium; 1 low (FR order).

## Lead merge (T011)

The coverage index is 424 rows (R19 40, REG 102, RP 232, RT 50), sha 6571e5f8, on chore/cr19-living-backlog 5a1170902. The delta e25dac8e was merged by source id (3 replaced, 101 appended). governance.coverage_index_counts checks the RT family, with a planted RT miscount case. It reaches main through G-R8-1. T011 is done on the branch; it is confirmed on main at G-R8-1.
