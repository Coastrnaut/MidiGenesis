# Quickstart: MG-1743

1. Build `mg_evidence` and `mg_evidence_standin_cli` (agent-ninja-release, through the build token).
2. `ctest --preset agent-ninja-release -R "^(backlog\.cap_0272\.ac03_run_from_freeze_record|evidence\.run_preflight_selftest)$"`
3. Expect `run_preflight_selftest: OK (<n> cases)` for both; the freeze_record run lists the cases
   `freeze_record_pass`, `freeze_record_bin_root_same`, `freeze_record_inside_root`, `freeze_record_missing`,
   `freeze_record_no_bin_root`, `freeze_record_bin_root_differs`, `freeze_record_not_head`, `freeze_record_both`,
   `freeze_record_run_inside_root` and `freeze_record_root_clean`.
