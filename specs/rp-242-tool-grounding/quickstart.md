# Quickstart: checking RP-242's deliverables

Run from the worktree root (Git Bash). No build, no ctest.

1. Same row keys, same order:
   `diff <(cut -f1 docs/lab/paper/findings/RP-242.tsv) <(cut -f1 docs/lab/paper/findings/RP-242-outcomes.tsv)` prints nothing.
2. Outcome vocabulary: `tail -n +2 docs/lab/paper/findings/RP-242-outcomes.tsv | cut -f2 | sort | uniq -c` shows only
   closed, proposed, reopened, owner.
3. No empty evidence: `awk -F'\t' 'NR>1 && $3==""' docs/lab/paper/findings/RP-242-outcomes.tsv` prints nothing.
4. Rules file: `grep -c '^[0-9]\+\. ' docs/lab/paper/rules/RP-242-tool-grounding.md` gives 5-25; `grep -c '^ *Why:'`
   and `grep -c '^ *From:'` give the same number; `wc -c` is under 8192.
5. status.md counts equal the counts from step 2.
