# Quickstart: check RP-233 by hand (Git Bash, repository root; nothing lists the holdout)

1. Text recount (fixed words only): run the README's command A; compare with the README's text count and with
   `grep -c '	text	' out/rp-233/inventory.tsv` (kept outside git; sha256 in the README).
2. Path recount: README command B; compare with the number of `path` rows.
3. Live rows not allow-listed: README section "Coverage" states 0, with how it was counted (each live row's path
   compared with every file and folder entry).
4. Kept rows covered: the same section states 0 kept rows without an entry.
5. `git status --short` shows only new files in `docs/lab/research-review-audit/rp-233/` and this spec folder (plus other
   agents' folders).
