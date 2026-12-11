# Quickstart: re-check RP-190

From the worktree root (Git Bash), outcome-blind, no holdout path:

1. Design blob: `git show 0f22c0c34:docs/lab/research-review-audit/agents-1210b/b105/part-1-design-v6.6.md > d.md`
   (write to a scratch folder).
2. Disposition coverage: for each id in lock-readiness.md §1, `grep -c "<marker>" d.md` >= 1.
3. Arithmetic: copy the program in lock-readiness.md §2 to a scratch file and run `python -I file.py`; output equals the
   recorded output.
4. Literals: compare the L2/L3/L6 lines of d.md §23 with `git show 6ea69dd64:.../b136-h1-literals.md` "Added 18:19" block.
5. Dry hash: the commands in lock-readiness.md §6 give the same CR count, heading count, byte end and sha256.
6. Placements: findings-backlog.md ends with the RP-190 section; 6 rows.
7. No forbidden edit: `git status --short` lists only this spec folder and findings-backlog.md.
