# Quickstart: verify MG-3536 offline

Prerequisites: a scratch worktree of research/paper at or after 7593af560 (here 306462d32, 2026-12-18), outside the
repository's own folders; Python 3. No network, no spend.

1. `git worktree add --detach <scratch>/rpw 306462d32`
2. From `<scratch>/rpw/docs/lab/paper`: run `python -I tools/integrate.py` twice, copying
   `redteam-register.md` and `.json` aside after the first run, and compare the bytes (`cmp`).
3. Check the first line of `redteam-register.md` contains "report only, never counted".
4. Run a scratch comparison (`python -I <scratch>/chk3536.py docs/lab/paper <register.json>`) that collects every
   `work_key` title and `review_status` from `evidence/literature/C*.json` and counts register entries whose title or
   verdict differs; then check every folded title and verdict occurs in the Markdown.
5. Before numbers: put `git show 7593af560^:docs/lab/paper/tools/integrate.py` in place, regenerate, and repeat
   step 4.
6. Counted outputs: compare `evidence-register.json` and `claim-evidence-matrix.csv` from the old and new generator.
7. Run research's self-check: `python -I docs/lab/paper/tools/test_integrate_redteam.py`.
8. Restore the scratch tree after each run: `git checkout -- .` (status must be clean).

Expected: identical bytes; header present; 0 titles and 0 verdicts differ (163 titles before); counted outputs
identical; self-check `ok`.
