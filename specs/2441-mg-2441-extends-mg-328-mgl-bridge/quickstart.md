# Quickstart: MG-2441

Build: `cmake -P cmake/msvc_env.cmake -- cmake -DSLOTS=5 -P cmake/build_token.cmake -- cmake --build --preset agent-ninja-release -j 5 --target mg_core_tests midigenesis`

Test: `ctest --preset agent-ninja-release -j 8 --timeout 900 -R "^(backlog\.r8_168\.ac01|core\.workspace_plan_bridge_standalone|core\.r6_studio_plan_apply)$"`

Expected: all pass; `backlog.r8_168.ac01` prints the two listed sections and `planted MG-328 view: caught`.
