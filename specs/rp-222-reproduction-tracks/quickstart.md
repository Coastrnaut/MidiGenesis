# Quickstart checks: Reproduction tracks (RP-222)

P = `docs/lab/research-review-audit/after-t6/rp-222-reproduction-tracks.md`.

1. `grep -c "^### Receipt " P` gives 7 (W, A-L1, A-L2, A-L3, M-L1, M-L2, M-L3).
2. Each receipt has the 11 FR-003 fields, all empty.
3. The consistency rule names all three outcome labels and the four §4 verdicts.
4. "patched" appears with `unavailable` and "never same-commit".
5. No reproduction or run value appears in P; REV-13 and reproduction-rules.md are unchanged (`git status`).
