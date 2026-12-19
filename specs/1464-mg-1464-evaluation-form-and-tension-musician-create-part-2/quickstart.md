# Quickstart: MG-1464

1. Build `agent-ninja-release` through the build token wrapper (CLAUDE.md).
2. `ctest --preset agent-ninja-release -R "^core\.engine\.sonata_sections$"` → `sonata_sections_check: OK`.
3. Regression: `ctest --preset agent-ninja-release -R "algorithmic_form"` (the existing engine test, unchanged).
