# Quickstart: re-check RP-213

1. `sed -n '/^## 3/,/^## 4/p' docs/lab/research-review-audit/after-t6/rp213-metamorphic-residue.md | grep -c "^| R[0-9][0-9] "`
   → 12 relation rows; the same with `"^| NC1 "` → 1.
2. Every relation row has a non-empty planted input and planted control column (read the table; no "-" cells).
3. `git log -1 --format=%h -- docs/lab/research-review-audit/after-t6/rp213-metamorphic-residue.md` → the list sha; the run log's first line must be later.
4. After the fixing commit: `git diff <sha> -- docs/lab/research-review-audit/after-t6/rp213-metamorphic-residue.md` changes lines only below "## Report".
5. `grep -c "\- \[ \]" specs/rp-213-metamorphic-residue/checklists/*.md` → 0 each.
