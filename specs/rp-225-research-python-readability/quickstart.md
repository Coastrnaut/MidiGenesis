# Quickstart: checking RP-225 outputs

Folder `O` = `docs/lab/research-review-audit/rp-225/`.

1. Count tracked `.py` files under `docs/lab` (holdout excluded) at the census commit; `O/census.tsv` has that many
   data rows and its lines column adds up to the tracked line total.
2. Every row has an eligibility value; every not-eligible row has a reason.
3. Every eligible row has a findings entry and a planned change (or "none") in `O/README.md`.
4. `O/checklist.md` has the FR-004 checks.
5. `git status --short` shows only new files in this feature's spec folder and `O/`.
