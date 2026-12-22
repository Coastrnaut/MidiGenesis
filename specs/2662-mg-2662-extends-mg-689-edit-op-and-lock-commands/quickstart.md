# Quickstart: MG-2662
Build: `cmake -P cmake/msvc_env.cmake -- cmake -DSLOTS=5 -P cmake/build_token.cmake -- cmake --build --preset agent-ninja-release -j 5 --target mg_core_tests`
Test: `... -DPOOL=test -DSLOTS=3 -P cmake/build_token.cmake -- ctest --preset agent-ninja-release -j 8 --timeout 900 -R "^core\.(mg2662_|r6_studio_edit_ops|r6_studio_locks)"`
Expected: all pass. Planted fault: accept the studio-path refusal (skip the range rule) or match the remove target by content: the new tests fail.
