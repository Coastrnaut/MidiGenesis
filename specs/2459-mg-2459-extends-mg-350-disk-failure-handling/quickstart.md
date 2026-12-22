# Quickstart: MG-2459

Build (slot root, through the token):
`cmake -P cmake/msvc_env.cmake -- cmake -DSLOTS=5 -P cmake/build_token.cmake -- cmake --build --preset agent-ninja-release -j 5 --target mg_qt_tests mg_core_tests`

Test:
`cmake -P cmake/msvc_env.cmake -- cmake -DPOOL=test -DSLOTS=3 -P cmake/build_token.cmake -- ctest --preset agent-ninja-release -j 8 --timeout 900 -R "^backlog\.r8_186\.|shell_header|workspace_autosave|disk_fault"`

Expected: every test passes; the output lists tests run (not "No tests were found").
See [contracts/fault-text.md](contracts/fault-text.md).
