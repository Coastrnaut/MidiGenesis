# Quickstart: MG-2669

Build `mg_core_tests` through the build token; run
`ctest --preset agent-ninja-release -R "^(backlog\.mg2669\.ac01_pinned_build_replay|core\.r6_studio_script_(atomic|refs)|core\.r6_studio_catalog_schema|core\.r6_studio_exit_codes)$"`.
Expected: all pass. Planted fault: the flag ignored makes the altered-build replay succeed and the new test fail.
See [contracts/replay-pin.md](contracts/replay-pin.md).
