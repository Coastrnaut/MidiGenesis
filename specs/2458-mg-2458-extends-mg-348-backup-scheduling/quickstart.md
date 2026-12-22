# Quickstart: MG-2458

1. `cmake -P cmake/msvc_env.cmake -- cmake --preset windows-msvc-ninja`
2. Build `mg_qt_tests` through the build token (see CLAUDE.md slot rules).
3. `ctest --preset agent-ninja-release -R "^backlog\.r8_185\.ac0[12]$"`. Expected: 2/2 pass, each printing
   `mg2458_branch_backup acNN: OK`.
4. Regression: `-R "^(test_workspace_backup|test_workspace_restore|core\.workspace_backup.*|core\.workspace_restore.*|backlog\.r8_184\..*)$"`.
