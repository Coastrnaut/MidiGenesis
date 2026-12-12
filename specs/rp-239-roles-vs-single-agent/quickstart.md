# Quickstart: validate RP-239

From the worktree root, in Git Bash:

1. Same keys: `diff <(tail -n +2 docs/lab/paper/findings/RP-239.tsv | cut -f1 | sort) <(tail -n +2 docs/lab/paper/findings/RP-239-outcomes.tsv | cut -f1 | sort)` prints nothing.
2. Valid outcomes: `tail -n +2 docs/lab/paper/findings/RP-239-outcomes.tsv | cut -f2 | sort | uniq -c` shows only closed, proposed, reopened, owner, summing to 42.
3. Evidence present: `tail -n +2 docs/lab/paper/findings/RP-239-outcomes.tsv | awk -F'\t' '$3==""' | wc -l` prints 0.
4. Rules file: `wc -c docs/lab/paper/rules/RP-239-roles-vs-single-agent.md` is under 8192; `grep -c '^[0-9]*\. ' ...` is 5-25; Why: and From: counts equal the rule count.
5. Scope: `git diff --name-only <first RP-239 commit>^ HEAD` lists only the spec folder, the outcomes file and the rules file.
