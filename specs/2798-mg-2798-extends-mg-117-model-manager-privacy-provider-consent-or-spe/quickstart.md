# Quickstart: MG-2798

1. Build `--target mg_studio_tests` through the build token.
2. `ctest --preset agent-ninja-release -R "^backlog\.r8_525\.ac01$"` through the test token. Expected: QtTest passes and prints
   `planted fault (manifest table with blocked Qwen row): caught` and `planted fault (local provider disabled): caught`.
