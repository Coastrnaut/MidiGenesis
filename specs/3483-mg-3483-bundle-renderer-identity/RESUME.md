# RESUME MG-3483
Done: specify..analyze. Next: implement T002..T011 (see tasks.md).
Build: cmake -P cmake/msvc_env.cmake -- cmake -DSLOTS=5 -P cmake/build_token.cmake -- cmake --build --preset agent-ninja-release -j 5 --target mg_core_tests
Test: ctest -R "^export\.bundle_safety$" via -DPOOL=test -DSLOTS=3
