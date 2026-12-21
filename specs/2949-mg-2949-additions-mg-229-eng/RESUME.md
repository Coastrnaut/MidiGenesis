# RESUME MG-2949
Done: specify. Next: clarify, plan, checklist, tasks, analyze, implement (tests/unit/test_canon_coverage.cpp), converge.
Build: cmake -P cmake/msvc_env.cmake -- cmake -DSLOTS=5 -P cmake/build_token.cmake -- cmake --build --preset agent-ninja-release -j 5 --target test_canon_coverage
Test: ctest -R "^test_canon_coverage$" (token pool test)
