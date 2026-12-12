# Quickstart: checking RP-240 outputs

Run from the worktree root (read-only checks; no build).

1. Row match: the outcomes file has 38 data lines and the same row_keys as the findings table:
   `diff <(cut -f1 docs/lab/paper/findings/RP-240.tsv | tail -n +2 | sort) <(cut -f1 docs/lab/paper/findings/RP-240-outcomes.tsv | tail -n +2 | sort)` prints nothing.
2. Outcomes allowed: `cut -f2 docs/lab/paper/findings/RP-240-outcomes.tsv | tail -n +2 | sort | uniq -c` shows only
   closed, proposed, reopened, owner; counts match research.md §5.
3. Evidence present: no line has an empty third column.
4. Rules file: `wc -c docs/lab/paper/rules/RP-240-plan-vs-direct-notes.md` under 8192; 5-25 numbered rules, each with
   `Why:` and `From:`.
5. Scope: `git diff --name-only <first RP-240 commit>^ HEAD` lists only this folder, the outcomes file and the rules file.
