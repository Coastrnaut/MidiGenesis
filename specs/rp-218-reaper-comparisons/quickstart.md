# Quickstart checks: REAPER comparisons (RP-218)

P = `docs/lab/research-review-audit/after-t6/rp-218-reaper-comparisons.md`.

1. `grep -c "^| C[1-8] " P` gives 8; every row names N2', IDEA-08, IDEA-09 or IDEA-11, and each of the four appears.
2. `grep -c "^| F[0-9][0-9] " P` gives 12.
3. Every comparison row has a tolerance cell and the outcome-label line lists the four labels.
4. The Report section has the list-sha slot, 0 run rows, and the lines "0 manual steps" and "0 USD" as slots.
5. No number from a run appears in P (outcome blind by construction: no run exists).
