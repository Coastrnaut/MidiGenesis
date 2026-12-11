# Quickstart: validate RP-193

`R` = `docs/lab/research-review-audit/agents-1210b/rp193-supplement-report.md`. From the research/paper worktree:

Now:
1. Check rows per block in R: 15, 17, 18, 21, 16, 18 (105); each has a definition line.
2. `sha256sum docs/lab/research-review-audit/rc1-supplement-spend-plan.md` prints 0802454d5c0908be43799b7a33c52a4121a757398ef99d519c87bdc109174205; the same for
   `git show 943095e2f:docs/lab/research-review-audit/rc1-supplement-spend-plan.md | sha256sum`;
   `git log --oneline 943095e2f..HEAD -- docs/lab/research-review-audit/rc1-supplement-spend-plan.md` prints nothing.
3. Spend table has 6 rows with planned, billed, booked columns.
4. Wording screen section of R shows 0 pooled or inferential statements.
5. `grep -c "\- \[ \]" specs/rp-193-rc1-supplement-r-1/checklists/*.md` prints 0 for each file.

After T6 and RP-031 (blocked):
6. 105 verdicts filled, each citing evidence; fit log and spend filled; screen re-run on the filled text.
