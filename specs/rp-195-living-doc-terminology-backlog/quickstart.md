# Quickstart: check RP-195 (Git Bash, research worktree root)

1. Changed files and counts: `git diff --numstat` lists only files named in the wave record; for each, added = removed.
2. Line counts: for each changed file, `git show HEAD:<path> | wc -l` equals `wc -l < <path>`.
3. Nothing else touched: `git status --short` shows only the changed files, `docs/lab/research-review-audit/rp-235/`, this
   spec folder and other agents' own folders (named in the record).
4. Findings backlog: `grep -c "First raised in" docs/lab/paper/findings-backlog.md` and the list from
   `grep -o "FB-[0-9]*" docs/lab/paper/findings-backlog.md | sort -u` are the same as at HEAD.
5. No planning use left: for each editable file, `grep -n -i -w round <path>` lines are all in the record's kept reasons.
