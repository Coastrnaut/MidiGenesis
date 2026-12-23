# Quickstart: MG-3034

1. Re-configure (new sources), build `mg_core_tests` and `midigenesis_ws` through the build token.
2. `ctest --preset agent-ninja-release -R "^backlog\.mg_3034\.|^cli\.compose_"`: all pass.
