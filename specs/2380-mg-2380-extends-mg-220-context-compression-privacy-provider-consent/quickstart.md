# Quickstart: MG-2380 part 1

Build `mg_core_tests`, then `ctest --preset agent-ninja-release -R "^(backlog\.r8_107\.ac0[12]|unit\.orch_context|test_orch_context)$"`.
Expected: `mg2380_output_headroom_check: OK` twice.
