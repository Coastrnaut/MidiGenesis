# Quickstart: MG-1960

1. Build: `cmake -P cmake/msvc_env.cmake -- cmake -DSLOTS=5 -DMAX_WAIT=3000 -P cmake/build_token.cmake -- cmake --build --preset agent-ninja-release -j 5 --target mg_core_tests midigenesis`
2. Test: `ctest --preset agent-ninja-release -R "^mgl\.chord_tone_fit_alarm$"` prints `chord_tone_fit_check: OK`.
3. Manual: a GENRE pop plan with only chord-tone melodies; `midigenesis mgl validate plan.mgl` shows the note.
4. Regressions: `ctest -R "mgl|genre|diagnostic"`; regenerate catalogues with `cmake/regen_generated.cmake`.
