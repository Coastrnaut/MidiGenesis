# Quickstart: re-check RP-209

1. Base: `git show origin/chore/cr19-living-backlog:docs/lab/engineering/backlog/coverage-index.tsv | sha256sum` →
   c1a75fea... (as record §1).
2. Delta shape: `awk -F'\t' '{print NF}' docs/lab/research-review-audit/rp-209/research-rows-delta.tsv | sort | uniq -c`
   → only 11.
3. Merged counts: the command in record §2 prints 424, the family counts (40/102/232/50) and 0 bad rows;
   (duplicates are impossible after merge by id; the delta has 104 distinct ids).
4. `grep -c "\- \[ \]" specs/rp-209-coverage-index-research-rows/checklists/*.md` → 0 each.
