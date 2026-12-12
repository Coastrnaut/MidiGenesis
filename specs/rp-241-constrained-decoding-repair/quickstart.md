# Quickstart: checking RP-241's outputs

Run from the worktree root. Read-only checks; nothing is built.

1. Same row keys, same order:
   `diff <(cut -f1 docs/lab/paper/findings/RP-241.tsv) <(cut -f1 docs/lab/paper/findings/RP-241-outcomes.tsv)`
   Expected: no output (both files have the header line `row_key` first).
2. Outcome words: `cut -f2 docs/lab/paper/findings/RP-241-outcomes.tsv | sort | uniq -c`
   Expected: only `closed`, `proposed`, `reopened`, `owner` (plus the header `outcome`); totals 43.
3. Evidence filled: `awk -F'\t' 'NR>1 && $3==""' docs/lab/paper/findings/RP-241-outcomes.tsv` prints nothing.
4. Child tag: `awk -F'\t' 'NR>1 && $4 !~ /^(RP-33[6-9]|-)/' docs/lab/paper/findings/RP-241-outcomes.tsv` prints nothing.
5. Rules file: size under 8192 bytes (`wc -c`), 5-25 lines starting with a number and a full stop, each followed by
   `Why:` and `From:` lines.
6. status.md counts equal the counts from step 2.
