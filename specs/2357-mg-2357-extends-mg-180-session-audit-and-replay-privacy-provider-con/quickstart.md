# Quickstart: MG-2357
Build `mg_core_tests midigenesis_studio_core`; run `ctest --preset agent-ninja-release -j 8 --timeout 900 -R "^(backlog\.r8_084\.ac01|core\.provider_ops|docs\.audit_fields|backlog\.r8_084\.ac01_host|cli\.r6_audit_export|governance\.interface_index)$"`.
Expected: `run_setup_compare_check: OK`; see [contracts/audit-compare.md](contracts/audit-compare.md).
