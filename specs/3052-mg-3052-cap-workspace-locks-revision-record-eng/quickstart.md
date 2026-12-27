# Quickstart: MG-3052

1. Re-configure (new sources), build `mg_core_tests` and `midigenesis_ws` through the build token.
2. `ctest --preset agent-ninja-release -R "^backlog\.mg_3052\.|^cli\.r6_studio_branch$"`: all pass.
