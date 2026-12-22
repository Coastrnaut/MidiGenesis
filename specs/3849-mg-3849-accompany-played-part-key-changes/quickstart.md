# Quickstart: MG-3849

Build and run, from the slot root, through the tokens:

    cmake -P cmake/msvc_env.cmake -- cmake -DSLOTS=5 -P cmake/build_token.cmake -- cmake --build --preset agent-ninja-release -j 5 --target mg_core_tests
    cmake -P cmake/msvc_env.cmake -- cmake -DPOOL=test -DSLOTS=3 -P cmake/build_token.cmake -- ctest --preset agent-ninja-release -j 8 --timeout 900 -R "^(core\.harmony\.(accompany_key_change|harmonize_key_change)|backlog\.cap_0180\.ac01_accompaniment_follows_played_tempo)$"

Expected: `accompany_key_change_check: OK` (two-key fixture in key per stretch, report lists 2 stretches, single-key
fixtures equal the old path, planted single-key reading caught) and the MG-1535 check still OK.
