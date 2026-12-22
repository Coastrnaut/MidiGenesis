# Quickstart: MG-2949

From the slot root, through the build and test tokens:

    cmake -P cmake/msvc_env.cmake -- cmake -DSLOTS=5 -P cmake/build_token.cmake -- cmake --build --preset agent-ninja-release -j 5 --target test_canon_coverage
    cmake -P cmake/msvc_env.cmake -- cmake -DPOOL=test -DSLOTS=3 -P cmake/build_token.cmake -- ctest --preset agent-ninja-release -j 8 --timeout 900 -R "^(test_canon_coverage|test_canonic_forms)$"

Expected: both tests pass. The new test prints one qInfo line per form with its run count.
