# RESUME MG-2949
Done: specify..tasks, analyze, implement T001-T009 (tests/unit/test_canon_coverage.cpp written, slot reconfigured).
Next: T010 build+test (no token yet: gate MG-1807 holds them), T011, converge, delete this file.
Build: cmake -P cmake/msvc_env.cmake -- cmake -DSLOTS=5 -DMODE=try -P cmake/build_token.cmake -- cmake --build --preset agent-ninja-release -j 5 --target test_canon_coverage
Test: cmake -P cmake/msvc_env.cmake -- cmake -DPOOL=test -DSLOTS=3 -P cmake/build_token.cmake -- ctest --preset agent-ninja-release -j 8 --timeout 900 -R "^(test_canon_coverage|test_canonic_forms)$"
Known failures: none yet (not compiled).
