# Quickstart: check MG-2440

1. Build: `cmake --build --preset agent-ninja-release --target mg_core_tests` (through the build token).
2. Run: `ctest --preset agent-ninja-release -R "^backlog\.r8_167\.ac0[12]$"` (through the test token): both pass, each
   printing its planted-fault count.
3. `git diff --stat` names no document_bridge, studio or golden file.
