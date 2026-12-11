# Status: RP-210 T1 and T2 reports from released files

Date: 2026-12-10 EST. Base: research/paper working tree. Uncommitted (the research lead commits).

## Files written

- `docs/lab/research-review-audit/lanes/t1-t2-analysis-plan.md` (pre-registered plan + code; working-tree sha256
  75715233d34f50b01175c146778bb9ca49fec62400c40a8fb755ca43e96eed37 before the lead's commit)
- `docs/lab/research-review-audit/lanes/t1-t2-reports.md` (report shells)
- `specs/rp-210-t1-t2-reports/` spec.md, plan.md, research.md, data-model.md, quickstart.md, tasks.md, handoff.md,
  status.md, checklists/requirements.md, checklists/review.md

## Tasks

- Done: T001-T012, T017, T018, T019 (converge: source notes on T1.5 and T2.6 slots).
- Blocked: T013 (research lead's commit of the plan), T014-T015 (T6 release; T2 field map), T016 (T014, T015).

## Findings

- 15 T1 rules, 16 T2 rules and 7 event classes, each with a source. 13 rows carry "ruling ____" for the research lead (11 rule rows in §3-§4, 2 rows in §5)
  (this agent did not read the rulings file).
- Code checked on synthetic inputs only. The planted T2 effects were recovered inside the 90% intervals, and the RP-208
  golden row was reproduced.

## Checklists

`grep -c "\- \[ \]"`: requirements.md 0, review.md 0.

## Analyze

0 critical, 0 high; 3 low.
