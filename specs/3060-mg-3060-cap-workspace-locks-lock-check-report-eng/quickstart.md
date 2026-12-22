# Quickstart: MG-3060

1. Re-configure (new test source), build `mg_core_tests` through the build token.
2. `ctest --preset agent-ninja-release -R "^backlog\.mg_3060\.|^cli\.locks_before_saving_function$|^core\.locked_bars"`: all pass.
