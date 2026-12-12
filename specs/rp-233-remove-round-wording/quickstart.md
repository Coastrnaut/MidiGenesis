# Quickstart: verify wave 4

From the worktree root (no build needed):

1. `python -I docs/lab/idea-inventory/rp-split/full/wording.py <each file in wave-4.md>`; each count equals the
   "after" column of `wave-4.md` and is below "before".
2. `git diff --stat origin/main -- docs/lab` on `research/clean-research-c1` lists only the wave 4 files.
3. `git diff origin/main -- CLAUDE.md docs/lab/history-words src tests tools scripts cmake` is empty.
4. For each changed line, ids such as `R6-230`, paths and backtick spans are unchanged (`wave-4.md`, token check row).
