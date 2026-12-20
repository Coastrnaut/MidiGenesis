# Quickstart

Build `mg_core_tests` (agent Ninja Release preset) and run:

    ctest --preset agent-ninja-release -R "backlog.cap_0542c|core.workspace_backup_schedule" --timeout 900

Expected: both pass. The thinning check prints `workspace_backup_thinning_check: OK`. Its planted case (a unique version
in a thinned bucket) must stay in the kept set; removing the uniqueness guard makes the check fail.
