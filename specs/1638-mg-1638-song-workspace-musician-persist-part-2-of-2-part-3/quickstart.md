# Quickstart: MG-1638

1. Re-run `cmake --preset windows-msvc-ninja` (new source and test), build `mg_core_tests`.
2. `ctest --preset agent-ninja-release -R "^backlog\.cap_0229\.ac03_"` → `broken_draft_reopen_check: OK`.
3. Rerun the checkpoint/recovery areas: `-R "^core\.workspace_service_standalone$"`.
