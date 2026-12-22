# Quickstart: MG-1640

1. Re-run `cmake --preset windows-msvc-ninja`; build `mg_core_tests`.
2. `ctest --preset agent-ninja-release -R "^backlog\.cap_0229\.ac05_"` → `version_revert_check: OK`.
3. Rerun `-R "^backlog\.cap_0204\.ac04_|^core\.workspace_service_standalone$"` (the shared merge and the service).
