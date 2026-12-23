# Quickstart: MG-2400

1. Build `mg_core_tests` through the build token.
2. `ctest -R "^backlog\.r8_127\.ac0[12]$"` -> 2 pass; `ctest -R "^catalog\.semantic_diversity"` -> green, report unchanged.
3. Each `MG2400_PLANT=acNN` build fails its case.
