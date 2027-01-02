# Quickstart: MG-2952

From a built tree: `ctest --preset agent-ninja-release -R "^core\.r6_mgl_(roundtrip_(properties|shrink)|grammar_fuzz)"`

Expected: 5 tests, all passed. The output of `core.r6_mgl_roundtrip_shrink` names the planted fault that it found.
