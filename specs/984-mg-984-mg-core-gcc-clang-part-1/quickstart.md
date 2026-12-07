# Quickstart: MG-984

1. Build agent-ninja-release (token wrapper).
2. `ctest --preset agent-ninja-release -R "^core\.r7_linux_build_part1$"` -> passes.
3. `git diff main -- src include` -> only added `#include` lines.
Linux: the same test on the linux-gcc preset is first run by MG-993 (unverified here).
