# Quickstart: checking the outputs

From the cl-b worktree:

1. Row count: `tail -n +2 docs/lab/idea-inventory/lab-dispositions.tsv | wc -l` equals the union of
   `git ls-tree -r --name-only 6ffe60140 docs/lab` and `git ls-tree -r --name-only 130dbf97c docs/lab` (the commits the table was read at), filtered by `grep -vi holdout` and
   `grep -v '^docs/lab/engineering/'`, then `sort -u`.
2. Holdout: `grep -ci holdout docs/lab/idea-inventory/lab-dispositions.tsv` prints 0.
3. Protected rows: every row whose reason starts with "frozen", "read by code", "evidence" or "research ledger" has
   main_action `keep`.
4. Summary counts in `lab-dispositions.md` equal `cut -f8` and `cut -f10` counts of the table.
5. Batch: on `research/clean-research-b1`, `git diff --name-status origin/main` shows only `D` lines under
   `docs/lab/research-review-audit/` (top level) and `M` lines for re-pointed readers; for each deleted path,
   `git grep -n -F "<path>"` finds only mentions preceded by `research/paper:` or inside `docs/lab/paper/ledger.json`
   `split.src` or the MG-1099 disposition list.
