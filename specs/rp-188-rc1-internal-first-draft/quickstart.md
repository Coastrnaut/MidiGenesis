# Quickstart: validate RP-188

From the research/paper worktree (Git Bash):

1. Register rows: `grep -c "^| F[0-9]" docs/lab/research-review-audit/agents-1210b/rp188-disposition-register.md`
   gives 17; the b133 table has 15 rows (J1-J7, L1-L8, counted by eye); `grep -c "^| R19-" ...` gives 4.
2. Every commit cited in the register resolves: `git cat-file -t <id>` prints `commit` for each.
3. The Totals table in `rp188-recheck.md` shows Unsupported 0 and Contradicted 0, and every row has a citation.
4. Slot list count equals the number of bold bracketed markers (`**[`) in the two files (29 at 28f76ee28); every row says placeholder
   yes.
5. The Totals table in `rp188-recheck.md` shows Outcome sentences 0 (section D gives the method).
6. If either paper file changed: manuscript CR count equals LF count; technical report CR count is 0.
7. `grep -c "\- \[ \]" specs/rp-188-rc1-internal-first-draft/checklists/*.md` prints 0 for each file.
