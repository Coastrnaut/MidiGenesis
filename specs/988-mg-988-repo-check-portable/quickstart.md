# Quickstart: MG-988

1. Build (token wrapper; re-run `cmake --preset windows-msvc-ninja` first: CMake files changed).
2. `ctest --preset agent-ninja-release -R "^(governance\.r7_repo_check_portable|governance\.r7_cmake_scripts_portable)$" --timeout 900`
3. Unchanged Windows behaviour: `ctest ... -R "^governance\.(build_token|job_run|r6_agent_slot|r6_gate|msvc_flags_guard|r6_tooling_portable|r6_offline|r6_perf|r6_release|r6_screenshot|r6_ux)" --timeout 900` (names per tests/governance and tests/repo_check).
4. Linux (when a toolchain exists): build mg_repo_check, run `mg_repo_check offline-probe --self-test` and the two tests.
