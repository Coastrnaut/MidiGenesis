# Quickstart: MG-734

1. Build `agent-ninja-release` (slot) or `windows-msvc-release`.
2. `ctest --preset windows-msvc-release -R "^(core\.r6_mgl_roundtrip_properties|core\.r6_mgl_roundtrip_shrink)"` (2 tests).
3. Regenerate the sample counterexample after an intended change: `mg_core_tests r6_mgl_roundtrip_shrink <repo> --write`.
