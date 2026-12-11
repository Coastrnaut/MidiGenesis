# Quickstart: re-check RP-194

1. Open `docs/lab/research-review-audit/after-t6/rp194-document-cut.md`. The "Deletion conditions" section lists five
   conditions (a) to (e); the "Protected files" section names registered, frozen, parked and the owner rule list.
2. Before X06: the "Deletion list" table has its header row and no data rows; the "Waves" part says "No wave yet".
3. `git log --diff-filter=D --format=%h --grep="RP-194" -- docs/lab` prints nothing before X06 (no deletion commit made under RP-194).
4. After a wave: for each deleted path, `git grep -F "<file name>"` on the wave commit finds no reader except frozen
   records listed in the locator table.
5. After a wave: the protected count written in the wave record is the same before and after.
6. `grep -c -F -- "- [ ]" specs/rp-194-document-cut-after-x06/checklists/*.md` → 0 for each file.
