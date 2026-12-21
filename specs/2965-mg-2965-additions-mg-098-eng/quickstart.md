# Quickstart: MG-2965
    cmake -P cmake/msvc_env.cmake -- cmake -DSLOTS=5 -P cmake/build_token.cmake -- cmake --build --preset agent-ninja-release -j 5 --target test_render_evidence test_fluidsynth_backend test_fluidsynth_loader mg_core_tests mg_repo_check
    ctest (test pool) -R "^(test_render_evidence|test_fluidsynth_backend|test_fluidsynth_loader|governance\.(interface_index|r6_test_honesty))$"
Expected: all pass.
