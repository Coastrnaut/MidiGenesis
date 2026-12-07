# Quickstart: E43 migration (MG-935)

1. Build through the token (slot root): `cmake -P cmake/msvc_env.cmake -- cmake -P cmake/build_token.cmake -- cmd //c
   "start /belownormal /wait /b cmake --build --preset agent-ninja-release & call exit %^errorlevel%"`.
2. Constants: `build/windows-msvc-ninja/Release/mg_evidence.exe entry describe --entry E43 --json` lists every
   registered constant (compare with the constants census in the equivalence report).
3. Tests: `ctest --preset agent-ninja-release -R "^(research\.r7_equiv_e43|research\.r6_e43)$" --timeout 900` (pinned
   behaviours, refusals, overrides, key presence, in-process vs studio summary, bounded equivalence on D and P inputs).
4. MG-929 unchanged: `ctest --preset agent-ninja-release -R "r7_levels_summary|r7_check_set"`.
5. Equivalence report: docs/lab/engineering/rounds/round7/equivalence/e43.md (inputs and classes, per-field verdicts,
   constants census, failure-path cases, proposed path-map rows). Expected: every field identical.
