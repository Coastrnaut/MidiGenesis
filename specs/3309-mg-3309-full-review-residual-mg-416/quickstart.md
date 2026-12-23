# Quickstart: MG-3309

1. Build `mg_studio_tests` (agent-ninja-release, through the build token).
2. `ctest --preset agent-ninja-release -R "^backlog\.mg_3309\." --timeout 900` (offscreen): 2 passed.
