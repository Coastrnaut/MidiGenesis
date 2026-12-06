# Quickstart: MG-884

1. Build: from the slot root, the build-token wrapper with `cmake --build --preset agent-ninja-release`.
2. Check: `build/windows-msvc-ninja/Release/mg_core_tests.exe r6_mt_engines_check tests/r6/metamorphic/engines/verdicts.json`
   prints seven `exemption ... bound holds` lines and `r6_mt_engines_check: OK`.
3. Re-record (only after an intended change): same command with `--write`; `git diff --stat` shows only the engine
   `verdicts.json` with seven rows changed.
4. CTest: `ctest --preset agent-ninja-release -R "^(core\.r6_mt_engines|core\.r6_mt_analyzers|core\.r6_mt_export)$"`.
