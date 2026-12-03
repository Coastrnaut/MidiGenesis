# Quickstart: validate RP-158

From the worktree root:

1. Row/column/recount check (prints claims, rows, per-pillar counts; fails on missing rows or bad type):
   `python -I specs/rp-158-round6-inventory/contracts/check_inventory.py docs/lab/round6/inventory.md`
   Expected: `claims=20 rows=80 empty_cells=0 rollup_match=True`.
2. Citation spot-check: section "Citation spot-check" in the inventory lists >=20 entries, all `ok`.
3. `python -I scripts/quality_gate.py scan` reports no finding for the new files.
4. `git diff --stat 089194fa -- src CMakeLists.txt CMakePresets.json tests .autonomy` is empty (no product change).
