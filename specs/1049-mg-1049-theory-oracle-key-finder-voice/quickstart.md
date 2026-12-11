# Quickstart: MG-1049

From the slot root, through the token wrappers (below normal, -j 8):

1. Reconfigure (CMake files changed): `cmake -P cmake/msvc_env.cmake -- cmake -P cmake/build_token.cmake -- cmd //c
   "start /belownormal /wait /b cmake --preset windows-msvc-ninja & call exit %^errorlevel%"`
2. Build: `cmake --build --preset agent-ninja-release --target mg_oracle_theory -j 8` (same wrapper).
3. Test (test pool): `ctest --preset agent-ninja-release -R "^(oracle\.theory_contract|governance\.oracle_independence)$"
   -j 4 --timeout 900`.

Expected: `oracle.theory_contract` exits 0 (last line: goldens, planted rejected, 4/4 mutations caught);
`governance.oracle_independence` reports the real list clean and every planted case detected.

Probe: `mg_oracle_theory check tests/oracles/theory/contract/notes/key_12a.json` prints the result JSON;
`--profile as` exits 2.
