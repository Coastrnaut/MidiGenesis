# Quickstart: validate MG-1077

1. Build (token): `cmake --build --preset agent-ninja-release -j 8`.
2. `ctest --preset agent-ninja-release -R "^(core\.shell_recovery|test_recovery_messages|test_export_assistant.*|test_simple_mode|test_quick_start_wizard)$" -j 8 --timeout 900`
   with `MG_RECOVERY_REPORT=build/logs/mg1077-recovery.json`.
3. Expect: pass; every fault case passed or not_run with a reason; attempts = 1; human comprehension "not evaluated".
4. Log: build/logs/r8-ct-1077.log.
