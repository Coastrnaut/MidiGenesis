# Quickstart: MG-2784

Build: `cmake -P cmake/msvc_env.cmake -- cmake -DSLOTS=5 -P cmake/build_token.cmake -- cmake --build --preset agent-ninja-release -j 5 --target mg_qt_tests`

Test: `cmake -P cmake/msvc_env.cmake -- cmake -DPOOL=test -DSLOTS=3 -P cmake/build_token.cmake -- ctest --preset agent-ninja-release -j 8 --timeout 900 -R "^backlog\.r8_511\.|test_workspace_journal|test_workspace_store|test_fault_disk_access"`

Expected: all pass and the log lists the tests run. See [contracts/close-compaction.md](contracts/close-compaction.md).
