# Quickstart: MG-2136

Build `mg_core_tests`; `ctest --preset agent-ninja-release -R "^backlog\.cap_0511c\."` passes and prints the two
campaign lines and "plan_lock_fuzz_check: OK".

Result (2026-12-20, slot 6, Release Ninja build): `backlog.cap_0511c.ac01_fuzz_plans_against_validator_locks` passed in
1.34 s (SC-004 bound 120 s): "campaign product: 300 plans (60 generated), 177 accepted, 0 findings, refused
section/track/chord 65/74/53, refused clean 0", "campaign planted: 300 plans, 56 findings (all generated: yes)",
"plan_lock_fuzz_check: OK (1.3 s)".

Governance (2026-12-20, slot 6): governance.r6_test_honesty (test honesty: OK tests=2024), governance.cmake_script_policy (506 scripts), governance.gate_core_step_dropped_list(_selftest) and governance.interface_index (921 rows, 0 defects) passed.

Convergence T007 (FR-005), after `git merge main`: the product campaign also prints per-kind counts, for example
"kind drop_track: accepted 9, refused 18" and "kind generated: accepted 0, refused 60"; refused section/track/chord
77/70/47, 0 findings; planted 52 findings, all generated; 1.3 s.
