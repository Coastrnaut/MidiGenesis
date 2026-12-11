# Quickstart: re-check RP-238

1. Before X06: open `docs/lab/research-review-audit/after-t6/rp238-rc1-cost-receipt.md`; the per-entry table has a
   header row only and the text "filled after X06"; search it for the fixed string "USD" next to a number: none.
2. The "Exclusions" section names P1-a, P1-b, P2, P3, P5 and the optimised reserve build as excluded by build id.
3. After the fill: pick any figure, open its cited file, run `sha256sum` on it and compare with the cited hash; read the
   figure again from the file.
4. After the fill: no row's build id differs from the frozen build id RP-192 records.
5. `grep -c -F -- "- [ ]" specs/rp-238-mg-1010-ac06-rc1/checklists/*.md` → 0 for each file.
