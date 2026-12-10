# Quickstart: validate RP-192

From the research/paper worktree (Git Bash). `R` = `docs/lab/research-review-audit/agents-1210b/rp192-rc1-closeout-record.md`.

Now (outcome-blind part):
1. Inventory table has 66 rows: 42 entries, 3 side lines, 2 paid lines, 6 blocks, 13 lanes (count the rows of section 2
   by kind).
2. Every cell that is not "unknown (T6)" has a source in the row's source column.
3. Receipts table has 4 rows; minors table 2 rows; REV-17 row present; placeholder table rows equal 29.
4. Disclosure checklist has 42 entry lines and one line per Table 11 item (32 items: 22, 23 and 25-54, manuscript 1027-1058).
5. `grep -c "\- \[ \]" specs/rp-192-rc1-internal-closeout/checklists/*.md` prints 0 for each file.

After T6 and RP-031 (blocked):
6. No "unknown (T6)" left except where a verified file gives no value (then "unknown" with the reason).
7. Every disclosure line has a file:line or a recorded fix.
8. A non-writer reviewer's PASS with file:line citations is appended.
