# Quickstart: verify MG-1197

From the slot root, after `cmake --preset windows-msvc-ninja` and a Release build:

1. `ctest --test-dir build/windows-msvc-ninja -C Release --show-only=json-v1 > after.json`; compare with the before listing
   (evidence/props-diff.txt): only the 98 names differ, only in RUN_SERIAL/RESOURCE_LOCK.
2. Through the test pool: `ctest --preset agent-ninja-release -R "<converted names>" --repeat until-fail:20 -j 24`:
   all pass.
3. Neighbour set with the converted tests, `-j 24`: all pass.
4. `ctest --preset agent-ninja-release -R "^(governance|docs)\.|^build\.tier" -j 8`: all pass.
