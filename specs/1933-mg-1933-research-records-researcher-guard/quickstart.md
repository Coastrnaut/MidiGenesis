# Quickstart: MG-1933

1. Build `mg_evidence` through the build token (`--target mg_evidence`).
2. `ctest --preset agent-ninja-release -R "^evidence\.r8_(drift_markers|sources_(keys|report|equivalence))$"` → all pass.
