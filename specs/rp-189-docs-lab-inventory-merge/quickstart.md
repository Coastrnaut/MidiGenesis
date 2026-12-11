# Quickstart: check RP-189 by hand

All commands run from the repository root in Git Bash. None lists the holdout.

1. Listing count (must equal the inventory's row count, header lines excluded):
   `git ls-files -- docs/lab ':(exclude)docs/lab/engineering/**' ':(exclude,icase)*holdout*' | wc -l`
   (run on the walk commit named in the inventory header, or subtract files added since).
2. Row count: `tail -n +3 docs/lab/research-review-audit/rp-189/inventory.tsv | wc -l`.
3. Protected rows never merged: `awk -F'\t' 'NR>2 && ($4=="registered"||$4=="parked") && $10!="keep-protected"' docs/lab/research-review-audit/rp-189/inventory.tsv | wc -l` gives 0.
4. Every row has a target: `awk -F'\t' 'NR>2 && $9==""' docs/lab/research-review-audit/rp-189/inventory.tsv | wc -l` gives 0.
5. Nothing else changed: `git status --short` shows only the two output folders of this feature (plus other agents'
   folders, which this feature does not touch).
6. Read `merge-map.md` §1 for the counts and §3 for the 19 research files.
