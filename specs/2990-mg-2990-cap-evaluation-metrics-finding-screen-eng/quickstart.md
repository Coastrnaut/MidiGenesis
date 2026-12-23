# Quickstart: MG-2990

1. Build `mg_core_tests` through the build token.
2. `ctest -R "^backlog\.mg_2990\.ac01_"` -> 2 pass.
3. `ctest -R "^backlog\.mg_2526\."` -> green (MG-2526 unchanged).
