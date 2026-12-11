# Quickstart: re-check RP-215

1. `tail -n +2 docs/lab/research-review-audit/after-t6/rp215-scope.tsv | wc -l` → scope rows (4 dev rows now); each blob hash matches
   `git ls-tree HEAD tests/fixtures/album/`.
2. The rule file names M1-M4 with formula and tolerance, and the planted T-pass and T-fail tables with expected values.
3. `git log -1 --format=%h -- docs/lab/research-review-audit/after-t6/rp215-scope.tsv docs/lab/research-review-audit/after-t6/rp215-declared-realised-structure.md` → shas earlier than the run log.
4. After the run: report rows = scope rows (difference 0).
5. `grep -c "\- \[ \]" specs/rp-215-declared-realised-structure/checklists/*.md` → 0 each.
