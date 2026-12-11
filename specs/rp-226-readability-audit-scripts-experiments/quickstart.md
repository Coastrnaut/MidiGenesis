# Quickstart: re-check RP-226

1. `git ls-files scripts/experiments` and count the lines ending in `.py`: 53 at f0f2188cb. The findings table in
   `docs/lab/research-review-audit/rp-226-scripts-readability.md` has one row per file (count rows starting with
   "| `scripts/experiments/" ).
2. `git ls-files scripts/experiments` piped to `xargs wc -l` restricted to `.py` files gives 18,142; the table's total
   row says the same.
3. Pick any flagged row and open the file at the named line: the described site is there.
4. Search the findings file for the fixed strings `re.compile(` and `(?:`: 0 hits (no pattern reproduced).
5. `git status --short scripts tools src tests` shows no change from this feature.
6. `grep -c -F -- "- [ ]" specs/rp-226-readability-audit-scripts-experiments/checklists/*.md` → 0 for each file.
