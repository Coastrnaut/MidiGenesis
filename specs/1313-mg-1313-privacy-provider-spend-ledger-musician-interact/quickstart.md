# How to check it

    ctest --preset agent-ninja-release -R "^(orchestration\.role_run_limits|test_role_tool_option|test_role_config_panel)$"

By hand, offline: save "offline" for the lead composer in View > Roles > Role settings, then start a run in the Session tab with the test provider. The plan line names the lead composer as offline by your setting.
