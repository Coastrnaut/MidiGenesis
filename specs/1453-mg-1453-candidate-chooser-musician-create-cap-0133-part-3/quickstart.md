# Quickstart: MG-1453
```
ctest --preset agent-ninja-release -R "^core\.candidate\.section_reorder_inverse$|^core\.r6_metamorphic_(transforms|inverse)$" -j 8 --timeout 900
```
Expected: three permutations (one a reversal, one moving the first section) each give a candidate; main unchanged; inverse restores plan and SMF bytes; identity and bad permutations refused. The metamorphic tests still pass after the helper move.
