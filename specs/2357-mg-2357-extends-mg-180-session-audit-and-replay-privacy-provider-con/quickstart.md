# Quickstart: MG-2357
Build `mg_core_tests studio`; run `ctest --preset agent-ninja-release -j 8 --timeout 900 -R "^(backlog\.r8_084\.ac01|core\.provider_ops|docs\.audit_fields|cli\.studio\.audit_compare)$"`.
Expected: `run_setup_compare_check: OK`; see [contracts/audit-compare.md](contracts/audit-compare.md).
