# Quickstart: MG-3126

1. `git grep -i "measured a benefit" -- src include`: no output.
2. From a built tree: `ctest --preset agent-ninja-release -R "^backlog\.cap_0579\.ac01(_planted)?$"`: 2 tests, both passed.
