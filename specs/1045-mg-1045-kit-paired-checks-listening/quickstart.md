# Quickstart: MG-1045

1. `kit check` on `tests/evidence/kit/verify/g/G02/` → P 7/8, D_lock 2.
2. `kit compare` with `verify/compare/product-off-by-one.json` → one mismatch, G02 `D_lock`.
3. `kit paired` on `verify/paired/` → b 6, c 1, p 0.125, 20 units.
4. `kit packet` on `verify/packet/pairs.json --seed 7` → 12 neutral files, key outside, leak scan clean.
5. Tests: `ctest --preset agent-ninja-release -R "^evidence\.r8_kit_ver_"` through the test token.
