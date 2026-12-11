# Quickstart: checking RP-224 outputs

Folder `O` = `docs/lab/research-review-audit/rp-224/`.

1. `O/baseline.tsv` has a header line naming the commit and 11 data rows, one per target T1..T11.
2. `O/checklist.md` has at least 7 numbered checks, each phrased as a yes/no question.
3. `O/review-form.md` has a reader-review part and a diff-review part, each ending in a PASS/FAIL line.
4. `O/glossary-proposal.md` has a term table; every term has a definition.
5. `O/README.md` lists the 11 targets with their blockers.
6. `git status --short` shows only new files in this feature's spec folder and `O/` (no existing file changed).
7. Reading the new files finds no regex pattern (the regex-like markers are described in words only).
