# Quickstart: MG-2789

Build (slot root, through the token):
`cmake -P cmake/msvc_env.cmake -- cmake -DSLOTS=5 -P cmake/build_token.cmake -- cmake --build --preset agent-ninja-release -j 5 --target mg_core_tests mg_studio_tests`

Test:
`cmake -P cmake/msvc_env.cmake -- cmake -DPOOL=test -DSLOTS=3 -P cmake/build_token.cmake -- ctest --preset agent-ninja-release -j 8 --timeout 900 -R "^(backlog\.r8_516\.|core\.shell_palette|test_command_palette|test_palette_catalogue)"`

Expected: all pass. Planted fault: make `searchPalette(entries, query, history)` ignore the history; backlog.r8_516.ac01 and ac01_core fail.
