# Quickstart: MG-3020

1. Build `mg_core_tests` through the build token (`--target mg_core_tests`).
2. `ctest --preset agent-ninja-release -R "^backlog\.mg_3020\.|^core\.fullsong_records$"`: all pass (the old records test proves the old fields unchanged).
