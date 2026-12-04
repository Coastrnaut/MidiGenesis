# Quickstart: validate RP-179

From `docs/lab/paper` in the research worktree:

1. `python -I tools/oa.py selftest` prints PASS for pass-cap, reviewer-cap and floor refusals.
2. `python -I tools/oa.py budget` shows pass total <= 0.60 and every reviewer <= 0.10.
3. `grep -c Authorization peer-review/oa-calls.jsonl` prints 0; the key value appears in no tracked file.
4. Six reports exist: `ls peer-review/{mir,agents,hci,stats,systems,ethics}.{md,json}`; every claim C01..C20 appears
   in at least two reports' claims_covered.
5. Every new link in lit/CXX.json added by RP-179 has a review-round15 entry (integrate.py validation-report shows it
   counted only with that entry).
6. `python -I tools/integrate.py` exits 0; `peer-review/claim-strength.md` has 20 rows with grades before and after.
7. `manuscript.md` has "7.1 Objections from a simulated review panel".
8. `ctest --preset windows-msvc-release -R "^(governance|docs)\." -j 8` from the worktree root passes for the paper
   checks.
