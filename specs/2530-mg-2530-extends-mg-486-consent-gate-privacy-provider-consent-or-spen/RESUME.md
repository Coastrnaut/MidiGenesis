# RESUME MG-2530 (part 1)
Done: specify..analyze. Next: implement T002..T008 (see tasks.md).
Build: cmake -P cmake/msvc_env.cmake -- cmake -DSLOTS=5 -P cmake/build_token.cmake -- cmake --build --preset agent-ninja-release -j 5 --target mg_core_tests mg_qt_tests
Test: ... -DPOOL=test -DSLOTS=3 ... ctest --preset agent-ninja-release -j 8 --timeout 900 -R "^(backlog\.r8_257\.ac01|test_consent_gate)$"
Known failures: none yet.
