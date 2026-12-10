# Quickstart: MG-1103

1. Research commits `tests/evidence/kit/controls/expect/acceptance.json` first.
2. `kit controls generate --briefs tests/evidence/kit/controls/briefs --seed 11 --out <tmp>`.
3. Run `kit check` on each control (product) and the MG-1102 oracle on the same folder.
4. `kit controls compare ...` → all rows `match`; N1 P 20/20, D_lock 0, E 12; N3 19/20, 18/20, 15/20.
5. Tests: `ctest --preset agent-ninja-release -R "^evidence\.r8_kit_ctl_"` through the test token.
