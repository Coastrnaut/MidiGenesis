# Quickstart: re-check RP-211

1. `grep -c "^| R[0-9]" docs/lab/research-review-audit/rp211-metric-falsification-residue.md` → 19 residue rows; §3 and §6
   each have 19 case rows (`grep -c "^| C[0-9]"` gives 39: 19 + 19 + the one §5 template row).
2. Cross-check §2 against rev12 §8.2 (21 named) and `tools/evidence/entries/e64.cpp:57-69` (E64 movers): 21 - 2 = 19.
3. After fixtures: `sha256sum docs/lab/research-review-audit/rp211-fixtures/*` → matches the fixture table.
4. After T6: re-run one A/B pair with the released binary and command of §4 → same values as the result table.
5. `grep -c "\- \[ \]" specs/rp-211-metric-falsification-residue/checklists/*.md` → 0 each.
