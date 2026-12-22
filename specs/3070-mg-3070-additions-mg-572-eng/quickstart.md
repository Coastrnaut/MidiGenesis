# Quickstart: MG-3070

1. Configure once: `cmake -P cmake/msvc_env.cmake -- cmake --preset windows-msvc-ninja`.
2. Build `mg_qt_tests` through the build token (slot rules in CLAUDE.md).
3. Run `ctest --preset agent-ninja-release -R "^workspace\.rescue_procedure$"` with QT_QPA_PLATFORM=offscreen.
   Expected: pass, printing `mg3070_rescue_procedure: OK` (see contracts/rescue-procedure-check.md).
4. Regression: `-R "^(test_ws_cli|test_ws_cli_library|test_workspace_restore)$"`.
