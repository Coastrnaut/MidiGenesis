# Quickstart: MG-3028

1. Re-configure (new test source), build `mg_core_tests` through the build token.
2. `ctest --preset agent-ninja-release -R "^backlog\.mg_3028\.|^backlog\.cap_0228\.ac02|^core\.full_song_standalone$"`: all pass.
