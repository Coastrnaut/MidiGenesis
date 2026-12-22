# Quickstart: MG-3848

    cmake -P cmake/msvc_env.cmake -- cmake -DSLOTS=5 -P cmake/build_token.cmake -- cmake --build --preset agent-ninja-release -j 5 --target mg_core_tests
    cmake -P cmake/msvc_env.cmake -- cmake -DPOOL=test -DSLOTS=3 -P cmake/build_token.cmake -- ctest --preset agent-ninja-release -j 8 --timeout 900 -R "^mcp\.(gate_draft_branch|evaluation)|chord_snap_gate"

Expected `mcp_gate_draft_branch_check: OK`. Then regenerate and check the interface index (group brief).
