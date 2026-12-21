# Quickstart: MG-2135

Build `mg_core_tests`; run `ctest --preset agent-ninja-release -R "^backlog\.cap_0511b\."` -> passes, printing
"song_start_check: OK".

Result (2026-12-20, slot 6, Release Ninja build): `backlog.cap_0511b.ac01_empty_song_start_state` passed in 0.02 s:
"empty-start hash c24dca7e2a1ebd3f054484a610824116ee7c6807709e6a7fd347624109d6344b (recorded ...)" and
"song_start_check: OK (0 notes, hash matches the recorded empty-start hash, 3/3 planted states refused)".

Governance (2026-12-20, slot 6): governance.r6_test_honesty (test honesty: OK tests=2024), governance.cmake_script_policy (506 scripts), governance.gate_core_step_dropped_list(_selftest) and governance.interface_index (921 rows, 0 defects) passed.
