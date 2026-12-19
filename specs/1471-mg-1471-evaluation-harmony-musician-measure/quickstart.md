# Quickstart: MG-1471

1. Reconfigure (new globbed files) and build `agent-ninja-release` through the build token.
2. `ctest --preset agent-ninja-release -R "^backlog\.cap_0148\."` → `line_clashes_check: OK`.
