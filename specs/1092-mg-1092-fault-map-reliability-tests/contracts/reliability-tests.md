# Contract: reliability tests (MG-1092)

Program: `mg_core_tests reliability_check <mode> [args]` (Qt-free, links mg_core and mg_test_harness).

| CTest | Mode | Covers |
|---|---|---|
| core.r8_reliability_crash_loop | crash_loop | FR-004, SC-002, R8F40-AC01 |
| core.r8_reliability_crash_paused | crash_paused | FR-004, R8F40-AC01 |
| core.r8_reliability_race_service | race_service | FR-005, SC-003, R8F40-AC02 |
| core.r8_reliability_race_queue | race_queue | FR-005, SC-003, R8F40-AC02 |
| core.r8_reliability_write_faults | write_faults | FR-006, SC-004, R8F40-AC03 |
| core.r8_reliability_write_real | write_real | FR-006, SC-004, R8F40-AC03 |
| core.r8_reliability_malformed_smf | malformed_smf | FR-007, SC-005, R8F40-MAL |
| core.r8_reliability_malformed_mgl | malformed_mgl | FR-007, SC-005, R8F40-MAL |
| core.r8_reliability_malformed_json | malformed_json | FR-007, SC-005, R8F40-MAL |
| core.r8_reliability_process_tree | process_tree | FR-008, SC-006, R8F40-PROC |
| core.r8_reliability_process_temp | process_temp | FR-008, SC-006, R8F40-PROC |
| core.r8_reliability_fault_map | fault_map | FR-001..003, SC-001 |
| core.r8_reliability_fault_map_planted | fault_map_planted | FR-003, SC-001 |

Child modes (never registered): `crash_child <dir> loop|paused`, `spawn_tree <lock name> <dir>`,
`hold_lock <lock name> <dir>`, `exit_with <code>`.

Pass pattern: `reliability_check <case>: OK`. Every case works only under its TEMP folder (set by `mg_param_tests`)
and removes its work folder on success. Timeout 600 s each.
