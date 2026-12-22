# Quickstart: MG-1954

Build (from the slot root, through the token):
`cmake -P cmake/msvc_env.cmake -- cmake -DSLOTS=5 -P cmake/build_token.cmake -- cmake --build --preset agent-ninja-release -j 5 --target mg_core_tests test_local_compatible`

Run:
`ctest --preset agent-ninja-release -R "^ai\.toolloop_truncated_code$|local_compatible|tool_loop" -j 8 --timeout 900`

Expected: `toolloop_truncated_code_check: OK` with a line `planted classifier revert: caught`; the existing tool-loop
and local-compatible suites pass unchanged. Offline: scripted providers and the loopback mock server only.
See [contracts/failure-codes.md](contracts/failure-codes.md) and [data-model.md](data-model.md).
