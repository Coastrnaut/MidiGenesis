# Quickstart: re-check RP-203

From the worktree root (Git Bash), outcome-blind, no holdout path:

1. `git show 0f22c0c34:docs/lab/research-review-audit/agents-1210b/b151-h1-registration-v3.md > r3.md` (scratch folder).
2. Literals: each b136 "Lk = ..." text (6ea69dd64) occurs in r3.md after joining wrapped lines (RP-190 SC-004 rule).
3. Gaps: each row of the closure table cites a v3 or v6.6 section that holds the rule (open each cite).
4. Predecessors: each row's state equals the research ledger status / round8 pending ledger evidence at check time.
5. Front sheet: `grep -c "<AT LOCK>"` >= 1; exactly one line starting "Owner authority (CR-31):" with an empty value.
6. `git status --short` shows no change to v3, v6.6 or frozen files.
