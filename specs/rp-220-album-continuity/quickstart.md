# Quickstart checks: Album continuity (RP-220)

P = `docs/lab/research-review-audit/after-t6/rp-220-album-continuity.md`.

1. `grep -c "^| A[1-6] \|^| H1 " P` gives 7; each row names an origin, a declared field, a rule and two fixture cases.
2. `grep -c "^| FX-" P` gives 14 (one pass and one fail per measure).
3. The Report has the protocol-sha slot, a fixture-check table with 0 rows and an album table note "none until the
   lead's list".
4. No number from a run appears in P.
