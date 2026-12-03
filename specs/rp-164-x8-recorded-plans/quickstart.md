# Quickstart: RP-164 (X8)

From the research worktree root (`C:/GIT/MidiGenesis/.claude/worktrees/research-paper`):

1. Confirm the analysis plan commit exists: `git log --oneline -- docs/lab/paper/exp/x8-plan.md`.
2. Run: `python -I docs/lab/paper/exp/x8_run.py build/windows-msvc/Release out/paper-exp/x8`
   (verifies binary hashes first; stops on mismatch; ~10 min).
3. Analyse: `python -I docs/lab/paper/exp/x8_analyze.py out/paper-exp/x8 docs/lab/paper/exp`
4. Expected: `x8-results.json` with 183 plan rows reflected in m1-m4 totals, `m4_census.py_v2_selfcheck.matched`
   equal to `checked` (or the fallback rule applied), `manifest.usd` 0, and `x8-results.md` matching the JSON.
5. Re-running step 3 on the same raw outputs reproduces `x8-results.json` byte for byte.
