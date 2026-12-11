# Quickstart: re-check RP-217

1. `grep -n "^## [0-9]\. N[135]" docs/lab/research-review-audit/after-t6/rp217-n1-n3-n5.md` → three sections; the section 0
   source table gives doc and line numbers for each.
2. Each source line number resolves: `sed -n 21p;135p;221p docs/lab/research-review-audit/steer12-new-idea-proposals.md`
   shows the N1, N3, N5 headings.
3. Each section has a denominator table where every unit falls in exactly one row, and a run-log path slot.
4. `git log -1 --format=%h -- docs/lab/research-review-audit/after-t6/rp217-n1-n3-n5.md` → protocol sha earlier than each run log.
5. `grep -c "\- \[ \]" specs/rp-217-n1-n3-n5/checklists/*.md` → 0 each.
