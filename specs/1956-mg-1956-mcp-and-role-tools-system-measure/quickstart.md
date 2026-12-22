# Quickstart: MG-1956

Build and run (slot root, through the tokens):

    cmake -P cmake/msvc_env.cmake -- cmake -P cmake/build_token.cmake -- cmake --build --preset agent-ninja-release -j 5 --target mg_core_tests
    cmake -P cmake/msvc_env.cmake -- cmake -DPOOL=test -P cmake/build_token.cmake -- ctest --preset agent-ninja-release -R "^mcp\.role_tools_domain_screen$" -j 8 --timeout 900

Expected: "planted first-only screen: caught" and "role_tools_domain_screen_check: OK".
