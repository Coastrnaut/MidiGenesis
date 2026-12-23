# Quickstart: MG-1376

1. Build through the build token: `cmake -P cmake/msvc_env.cmake -- cmake -P cmake/build_token.cmake -- cmake --build
   --preset agent-ninja-release --target mg_core_tests midigenesis`
2. Run: `ctest --preset agent-ninja-release -R "^(backlog\.cap_0090\.ac01_measure_retrie_accepted_song_cost|cli\.cap_0090_factory_accepted_cost|core\.factory_(run|cells))$"`
3. Expected: the planted run of the spec (cells 1-3) gives 0.600000, 0.300000, 0.250000, total 1.400000, discards
   0.550000, fallbacks 1 at 0.250000, per accepted song 0.700000; `--picks` gives 1.400000; the planted
   accepted-attempt-only report is caught; the folder hash is unchanged.
4. Operator only, never an agent: run the command on a real run folder after the run ended.
