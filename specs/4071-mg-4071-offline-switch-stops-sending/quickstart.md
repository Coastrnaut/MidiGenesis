# Quickstart: MG-4071

From the slot root:

    cmake -P cmake/msvc_env.cmake -- cmake -DSLOTS=6 -DMAX_WAIT=3000 -P cmake/build_token.cmake -- cmake --build --preset agent-ninja-release -j 5 --target mg_studio_tests
    cmake -P cmake/msvc_env.cmake -- cmake -DPOOL=test -DSLOTS=3 -DMAX_WAIT=3000 -P cmake/build_token.cmake -- ctest --preset agent-ninja-release --timeout 900 -V -R "^test_offline_switch_stops_sending$"

Expected: 5 cases pass; the log shows "planted fault (network settings left out of the route key): caught". On the code before
the fix the four studio cases fail (log kept beside the plan results).
