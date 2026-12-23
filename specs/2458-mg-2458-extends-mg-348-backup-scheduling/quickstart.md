# Quickstart: MG-2458

1. Configure once: `cmake -P cmake/msvc_env.cmake -- cmake --preset windows-msvc-ninja`.
2. Build `mg_qt_tests` through the build token (slot rules in CLAUDE.md).
3. Run `ctest --preset agent-ninja-release -R "^backlog\.r8_185\.ac0[12]$"` with QT_QPA_PLATFORM=offscreen.
   Expected: 2/2 pass, each printing `mg2458_branch_backup acNN: OK` (see contracts/branch-backup-check.md).
4. Regression: `-R "^(test_workspace_backup|test_workspace_restore|backlog\.r8_184\..*)$"`.
