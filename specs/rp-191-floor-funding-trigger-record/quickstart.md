# Quickstart: verify RP-191

Run in Git Bash from the research-paper worktree root. Read-only. Never search under out/ without pruning the holdout.

1. Literals: for each quoted line in the record's "H1 literals" table, `git show 6ea69dd64:docs/lab/research-review-audit/agents-1210b/b136-h1-literals.md | grep -F -x -- '<line>'` prints the line (exit 0).
2. Floor: `git show 844e3741f:docs/lab/engineering/steer.md | sed -n 114,118p` equals the record's floor quote.
3. Blobs: for each (file, seal) in the record, `git rev-parse <seal>:<path>`, `git rev-parse HEAD:<path>` and
   `git hash-object <path>` print the same id; `git log --oneline -- <path> | wc -l` prints 1.
4. Receipt: `git log --all -i --grep="F0b-4" --format='%h %ci %s'` lists no price receipt; expected at writing:
   only f01520f51.
5. Disposition: `grep -c "Disposition of amendment 003" <record>` = 1 and the value is one of the three allowed.
