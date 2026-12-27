# Quickstart: MG-2382

1. Build `mg_studio_tests` (agent-ninja-release, through the build token).
2. `ctest --preset agent-ninja-release -R "^backlog\.r8_109\." --timeout 900` (offscreen): 6 passed; the ac01 log prints the comparison report.
