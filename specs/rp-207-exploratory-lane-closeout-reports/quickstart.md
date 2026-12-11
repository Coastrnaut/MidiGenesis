# Quickstart: re-check RP-207

1. Placeholder counts per section (template and shell must match while open; 0 when filled):
   `awk '/^## /{h=$0} {n=gsub(/\{[^}]*\}/,"&"); c[h]+=n} END{for(k in c) print c[k]"\t"k}' <file>`
2. `grep -c "exploratory, not evidence" docs/lab/research-review-audit/lanes/exploratory-closeouts.md` → at least one
   per lane section.
3. `git show HEAD:docs/lab/research-review-audit/agents-1210b/b134-closeout-templates.md | sha256sum` → the b134 sha in
   the shells' header.
4. `git log -1 --format=%h -- docs/lab/research-review-audit/lanes/p1-scale-reference-fields.md` → the field-list sha
   cited by any P1 use.
5. `grep -c "\- \[ \]" specs/rp-207-exploratory-lane-closeout-reports/checklists/*.md` → 0 each.
