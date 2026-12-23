# Test contract: MG-2435

| Test | Program mode | Pass |
|---|---|---|
| backlog.r8_162.ac01_checkpoint_restore | workspace_service_residual_check restore | "workspace_service_residual_check: OK restore" |
| backlog.r8_162.ac01_cli_studio_parity | workspace_parity_check parity | "workspace_parity_check: OK parity" |
| backlog.r8_162.ac01_copied_folder_and_path | workspace_copy_path_check (QtTest) | exit code 0 |
| backlog.r8_162.ac02_stale_locks_immutable | workspace_service_residual_check refusals | "workspace_service_residual_check: OK refusals" |
| backlog.r8_162.ac03_dispatcher_refusal_order | shell_refusal_order_check | "shell_refusal_order_check: OK" |
