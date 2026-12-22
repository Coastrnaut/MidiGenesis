# Quickstart: MG-2355

    cmake -P cmake/msvc_env.cmake -- cmake -DSLOTS=5 -P cmake/build_token.cmake -- cmake --build --preset agent-ninja-release -j 5 --target mg_core_tests
    cmake -P cmake/msvc_env.cmake -- cmake -DPOOL=test -DSLOTS=3 -P cmake/build_token.cmake -- ctest --preset agent-ninja-release -j 8 --timeout 900 -R "^(backlog\.r8_082\.ac01|core\.privacy_summary|core\.lmstudio_prompt_log|ai\..*scope.*)$"

Expected: all pass; the log prints the planted notice without a role statement as caught. Manual: AI settings page >
local server > "What is sent and to whom" shows "Who controls what it keeps: you, ..." after the retention line.
