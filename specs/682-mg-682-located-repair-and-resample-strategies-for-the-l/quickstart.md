# Quickstart: MG-682

1. Build `agent-ninja-release` (slot) or `windows-msvc-release`.
2. `ctest --preset windows-msvc-release -R "^(core\.r6_revision_arms)$"` (1 test).
3. The test prints both arms' records (JSON) for each scripted case.
