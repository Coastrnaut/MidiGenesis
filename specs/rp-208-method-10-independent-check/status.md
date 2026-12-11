# Status: RP-208 method 10 independent check against Newcombe Table III

Date: 2026-12-10 EST. Base: research/paper working tree. Uncommitted (the research lead commits).

## Files written

- `docs/lab/research-review-audit/rp208-method10-table3-check.md` (deliverable)
- `specs/rp-208-method-10-independent-check/` spec.md, plan.md, research.md, data-model.md, quickstart.md, tasks.md,
  handoff.md, status.md, checklists/requirements.md, checklists/review.md

## Tasks

- Done: T001-T007, T010, T013, T014.
- Blocked: T008, T009 (MG-1129 recorded pass after T6), T011 (after T008), T012 (a cached copy of the paper; no download).

## Findings

- Research reference: method 8 18/18 and method 10 17/18 printed Table III rows within 0.00005. The miss is the known
  print slip (1, 97, 1, 1) m10 L. The record's function and b98's `newcombe()` agree on 36/36 row-method pairs.
- RC1 text receipt: 0 RC1 paired intervals labelled method 10. The paper v1 X2 post hoc "method 10" lines are true
  method 10 (`exp/posthoc_genre.py:34`).
- Limit: the printed values are b11's transcription, because the PDF is not cached.

## Checklists

`grep -c "\- \[ \]"`: requirements.md 0, review.md 0.

## Analyze

0 critical, 0 high; 2 low (reference commit known only once the lead commits; FR-009 is covered by the rules header).
