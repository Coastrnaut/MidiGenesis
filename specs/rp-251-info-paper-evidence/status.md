# Status: RP-251 (superseded; children RP-495..RP-500)

Outcome counts: closed 6, proposed 0, reopened 0, owner 0 (`docs/lab/paper/findings/RP-251-outcomes.tsv`).

Proposed ledger status (the coordinator records it; research does not edit ledger.json):

| Child | Outcome | Proposed status | Ledger text fix suggested |
|---|---|---|---|
| RP-495 X4 | closed | done | none |
| RP-496 X5/X8 | closed | done | none |
| RP-497 X7 | closed | done | none |
| RP-498 X3 | closed | done | "energy 0 of 6" is velocity; notes per bar is 1 of 6 |
| RP-499 X6 | closed | done | 24/24 and 19/24 are shuffle-drop counts, not invariance |
| RP-500 X1 | closed | done | deviations 8 and 9 belong to X4 and X6/X7, not X1 |

Proposed asks: none. Owner questions: none.

Rules file: `docs/lab/paper/rules/RP-251-info-paper-evidence.md`, 7 rules, 2.3 KB.

Last commit: see `git log -1` on research/rp-251 (recorded in the final report).

## Converge report (2026-12-12)

Result: converged; no tasks appended. Quickstart checks pass: 7 lines (header plus 6 children), 4 columns, outcomes
only `closed`; rules file 2.3 KB with 7 `Why:` and 7 `From:` lines.

| Child | Acceptance line | Outcome against it |
|---|---|---|
| RP-495 | X4 cited with 80/80 per class and its untested cases | Met: experiments.md:345-376, C07.md:6, adversarial-review.md:62 |
| RP-496 | X5 and X8 cited with denominators and overlap-drop counts | Met: experiments.md:377-392, x8-results.md:30-32, C08.md:6, adversarial-review.md:63 |
| RP-497 | X7 cited with median 8 of 10, 0.68 vs 0.70 random, fixed weights | Met: experiments.md:428-445, C14.md:6, adversarial-review.md:66 |
| RP-498 | X3 cited with rho over 3 levels and energy 0 of 6 | Met (0 of 6 is velocity; notes per bar 1 of 6): experiments.md:323-343, adversarial-review.md:60-61 |
| RP-499 | X6 cited per metric with its n of 24 | Met: experiments.md:396-426, adversarial-review.md:64-65 |
| RP-500 | X1 cited with 72/72, 60/60 and the one-machine, fixed-build limit | Met: experiments.md:289-302, manuscript.md:595-598, C20.md:18-19, adversarial-review.md:56-57 |
