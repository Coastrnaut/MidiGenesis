# Quickstart: checking RP-227 outputs

Folder `O` = `docs/lab/research-review-audit/rp-227/`.

1. Re-run the method of `O/README.md` at the named commit: site count and import-only count equal `O/python-sites.tsv`
   rows; typed-pattern count equals `O/doc-patterns.tsv` rows.
2. Every row has one disposition and one route.
3. Every "replace" row has an entry in the README's replacement plan with purpose, replacement and planted inputs in words.
4. The hand-off section's per-route counts add up to the engineering-owned rows.
5. No pattern text in `O/` or the spec folder (read by eye; patterns are described in words).
6. `git status --short`: only new files in this feature's folders.
