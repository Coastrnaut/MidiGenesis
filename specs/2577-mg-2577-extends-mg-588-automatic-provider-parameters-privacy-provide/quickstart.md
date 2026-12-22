# Quickstart: MG-2577

    cmake -P cmake/msvc_env.cmake -- cmake -DSLOTS=5 -DMAX_WAIT=3000 -P cmake/build_token.cmake -- cmake --build --preset agent-ninja-release -j 5 --target mg_core_tests mg_qt_tests
    cmake -P cmake/msvc_env.cmake -- cmake -DPOOL=test -DSLOTS=3 -DMAX_WAIT=3000 -P cmake/build_token.cmake -- ctest --preset agent-ninja-release -j 8 --timeout 900 -R "^backlog\.r8_304\.|test_provider_wire_effort|test_provider_parameters"

Expected: `provider_limits_check: OK`; the Qt tests pass. Planted fault: contextFit returning `fits` always fails ac01.
