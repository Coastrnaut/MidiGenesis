# Were all consequences applied that were registered before the runs?

Group R89, 2026-12-23. Plan first (section 8), committed before any result was written here.

## 8. Plan, written before the results

1. Entries: every offline entry with a run of record in `rc1/offline`. The two sealed entries are left out. E26 has no run.
2. For each entry the lines Stopping rule, Exclusion rules, Support predicate, Falsifier and the three "Back to the paper" lines of `docs/lab/round6/experiments-r6.md` are split into single conditions (every "or" and "and").
3. Each condition gets one of: met, not met, cannot be told. The value comes from `result.json` (and, where that is not enough, from the entry's own case files). Request logs, prompts and reply texts stay closed.
4. For each condition that is met: what must follow, and the line of `manuscript.md`, `technical-report.md` or `experiments.md` that does it. If none does: a pair, or both readings where the registration gives no number.
5. First E02, E04, E05, E06, E08, E47, E50 (criterion met). In the others, first the conditions that weaken a met result and the claims named beside the main one.
6. Expected in advance: E47 "applied since today", E50 "both met". If either comes out otherwise, the method is wrong.
7. Three conditions called "applied" are attacked: what would show that they are not?
