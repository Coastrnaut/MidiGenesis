# Quickstart: verify MG-3537 offline

Prerequisites: the scratch worktree `<scratch>/rpw` of research/paper 306462d32 (contains 10779d87b, 8f50caf6a,
9aa264845); Python 3. No network, no spend, no real key.

1. New tools: from `<scratch>/rpw/docs/lab/paper` run `python -I tools/reread_audit.py selftest`,
   `python -I tools/oa.py selftest` and `python -I tools/test_integrate_redteam.py`; all must pass.
2. Old tools: save `8f50caf6a^:.../reread_audit.py` and `10779d87b^:.../oa.py` to `<scratch>/pre3537/` as
   `rr_pre.py` and `oa_pre.py`; run the scratch runner `python -I <scratch>/pre3537_run.py <scratch>/pre3537
   <rpw>/docs/lab/paper/tools <rpw>/docs/lab/paper`, which runs the new file's planted calls through the old
   `request()` and the planted matcher lines through the old `match_lines`.
3. Planted field: set one `music_domain` to null in a scratch copy of `evidence/literature/C01.json`; run the new and
   the `9aa264845^` generator; compare exit codes; restore with `git checkout -- .`.
4. Counting: generate `evidence-register.json` and `claim-evidence-matrix.csv` with the `9aa264845^` and the new
   generator and `cmp`; run `reread_audit.py counts` and `cites C01..C20` (plain) with the old and the new matcher and
   `cmp`.
5. `git status --short` in `<scratch>/rpw` must be empty.

Expected: see SC-001..SC-004.
