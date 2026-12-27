# Quickstart: MG-3024

1. Build `mg_core_tests` and `midigenesis` through the build token.
2. `ctest -R "^backlog\.mg_3024\."` -> 2 pass.
3. `ctest -R "^(core\.strategy_browser|cli\.strategies_|cli\.preview_fit|cli\.preview_response)$"` -> green.
