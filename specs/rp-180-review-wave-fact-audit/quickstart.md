# Quickstart: validate RP-180

From `docs/lab/paper` in the research worktree:

1. `python -I tools/oa.py --pass review2 selftest` prints PASS for all cases, including the review2 caps.
2. `python -I tools/oa.py --pass review2 budget`: pass total <= 0.80, referees <= 0.10, shared bucket <= 0.30.
3. `grep -c Authorization review2/oa-calls.jsonl` prints 0.
4. `review2/citation-health.json` has one row per register work; summary lists retracted, vor_found, seeds, gaps.
5. Five `review2/fact-audit-{A..E}.json` exist; every manuscript section appears; every wrong entry has a row in
   `review2/fact-fixes.md`.
6. Five `review2/{cc,pl,rse,law,daw}.{md,json}` exist; every claim appears in two reports' claims_covered.
7. Every RP-180 link has a review-round16 entry; `python -I tools/integrate.py` exits 0; `python -I
   tools/build_sources.py --offline` exits 0; from the worktree root `python -I scripts/r6/paper/citation_integrity.py`
   exits 0.
8. `peer-review/claim-strength.md` has a "Round 2 (RP-180)" section with 20 rows; manuscript 7.1 covers both waves and
   the fact audit.
