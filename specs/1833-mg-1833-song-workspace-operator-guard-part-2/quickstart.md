# Quickstart: MG-1833

1. Re-run `cmake --preset windows-msvc-ninja`; build `mg_evidence`.
2. `ctest --preset agent-ninja-release -R "^evidence\.provenance_check$" --timeout 900`.
3. Rerun `-R "^evidence\.cli_backend_check$|^evidence\.kit"` (neighbouring commands unchanged).
