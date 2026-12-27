# Quickstart: MG-2701

1. Build `mg_core_tests` through the build token.
2. `ctest -R "^backlog\.r8_428\.ac0[1-7](_[a-z]+)?$"` -> 9 pass.
3. `ctest -R "^core\.r6_simrepr_"` -> green (MG-743 unchanged).
4. Each `MG2701_PLANT=acNN` build fails its case (ac07: only the contour case).
