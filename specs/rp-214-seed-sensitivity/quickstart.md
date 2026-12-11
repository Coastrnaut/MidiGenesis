# Quickstart: re-check RP-214

1. `grep -n "7101, 7102" docs/lab/research-review-audit/after-t6/rp214-seed-sensitivity.md` → the explicit seed list (10 integers).
2. The file names the statistic formula, 12 metrics and 3 strata, with one empty table per stratum (12 rows each).
3. `git log -1 --format=%h -- docs/lab/research-review-audit/after-t6/rp214-seed-sensitivity.md` → protocol sha, earlier than the run log's first line.
4. Report wording check: no sentence combines strata or RC1 (`grep -n -i "pooled\|combined" ` → only rule text).
5. `grep -c "\- \[ \]" specs/rp-214-seed-sensitivity/checklists/*.md` → 0 each.
