# Quickstart: MG-1293

    ctest --preset agent-ninja-release -R "backlog\.cap_0007\.|test_resilience|test_local_compatible|test_streaming_claude" -j 8 --timeout 900

Expected: `length_stop_reason_check: OK` and the existing provider tests pass.
