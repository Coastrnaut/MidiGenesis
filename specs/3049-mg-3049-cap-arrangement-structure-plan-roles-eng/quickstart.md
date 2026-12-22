# Quickstart: MG-3049

    cmake -P cmake/msvc_env.cmake -- cmake -P cmake/build_token.cmake -- cmake --build --preset agent-ninja-release -j 5 --target mg_core_tests
    cmake -P cmake/msvc_env.cmake -- cmake -DPOOL=test -P cmake/build_token.cmake -- ctest --preset agent-ninja-release -R "^mgl\.plan_roles_migration$" -j 8 --timeout 900

Expected: four "planted ...: caught" lines and "plan_roles_migration_check: OK".
