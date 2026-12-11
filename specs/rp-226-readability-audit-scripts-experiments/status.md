# Status: rp-226-readability-audit-scripts-experiments

Date: 2026-12-10 ~20:30 EST. Base: research/paper f0f2188cb working tree. Uncommitted (the research lead commits).

## Files written

- `docs/lab/research-review-audit/rp-226-scripts-readability.md` (method, legend, 53-row table, details, MG-1170 work
  packets WP1-WP10)
- `specs/rp-226-readability-audit-scripts-experiments/` spec.md, plan.md, research.md, data-model.md, quickstart.md,
  tasks.md, status.md, checklists/requirements.md, checklists/review.md

## Tasks

- Done: T001-T007, T009, T010.
- Blocked: T008 (the research lead sends section 5 to engineering as input to MG-1170 after committing).

## Key findings

53 files, 18,142 lines; 121 regex calls in 12 files, 34 long functions in 8 files, 92 branchy functions in 15 files.
`smf.py` has no importer (removal now). 23 of 42 step scripts have no finding. Most remaining weight sits in files held
by retention rules (validity.py 3,847, stats.py 2,349, evidence.py 1,868 lines).

## Analyze

0 critical, 0 high, 0 medium. Low: none open.

## Quickstart

Step 1: 53 rows. Step 2: total 18,142. Step 3: spot-checked smf.py, freeze.py l.30-38, e31 l.26-27. Step 4: 0 hits.
Step 5: no change under scripts, tools, src, tests. Step 6: checklists 0 unchecked.

## Checklists

`grep -c -F -- "- [ ]"`: requirements.md 0, review.md 0.

## Converge

Converged: FR-001..FR-010, SC-001..SC-004 and US1/US2 scenarios met in the findings file; the only open task is T008
(blocked on the research lead). tasks.md unchanged by converge.
