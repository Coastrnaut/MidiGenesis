# Quickstart: MG-1047

From the slot root (`C:\GIT\MidiGenesis\.claude\worktrees\slot-2`), through the token wrappers, below normal, -j 8:

1. Configure (CMake files changed): `cmake -P cmake/msvc_env.cmake -- cmake -P cmake/build_token.cmake -- cmd //c
   "start /belownormal /wait /b cmake --preset windows-msvc-ninja & call exit %^errorlevel%"`
2. Build: same wrapper with `cmake --build --preset agent-ninja-release --target mg_oracle_stats_methods -j 8`.
3. Test: same wrapper with `-DPOOL=test` and `ctest --preset agent-ninja-release -R
   "^(oracle\.stats_methods_contract|governance\.oracle_independence)$" -j 4 --timeout 900`.

Expected: `oracle.stats_methods_contract` passes (exit 0; last line names the golden, planted, tie-defect and refusal
counts); `governance.oracle_independence` prints `real list clean, 6/6 planted cases detected`.

Manual probe: `build/windows-msvc-ninja/Release/mg_oracle_stats_methods wilcoxon_signed_rank_exact --check
tests/oracles/stats_methods/contract/goldens/wilcoxon_signed_rank_exact.json` prints `... N/N cases`.
