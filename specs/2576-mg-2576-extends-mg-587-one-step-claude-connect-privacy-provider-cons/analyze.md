# Analysis report: MG-2576 (read-only pass over spec.md, plan.md, tasks.md)

| ID | Category | Severity | Location | Summary | Recommendation |
|----|----------|----------|----------|---------|----------------|
| A1 | Underspecification | LOW | spec.md Edge Cases, tasks.md T003 | An unknown lifecycle counts as active by MG-587's parser; T003 does not restate it | Cover it in the reopen mode's cases |
| A2 | Coverage | LOW | spec.md SC-002, tasks.md T004/T005 | "0 AI steps on the retired model after declining" is shown by nextStepModel's hold, not by a running step | Acceptable: the hold is the decision the window split calls |
| A3 | Scope | LOW | plan.md Split | Writing the kept list into the saved settings is the window split; until then every reopen takes the old route | Report the split to the lead |

Coverage: FR-001 T003/T005; FR-002 T003/T005; FR-003 T004/T005; FR-004 T006/T007; FR-005 T006/T007; FR-006 T005/T007/T008;
SC-001..004 T005/T007. Constitution: no conflict (Qt-free, offline, consent first, no silent switch).
Metrics: 6 FR, 4 SC, 9 tasks, coverage 100%, ambiguity 0, duplication 0, critical 0.
Next: proceed to implement.
