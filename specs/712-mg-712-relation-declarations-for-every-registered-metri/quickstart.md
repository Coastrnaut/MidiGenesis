# Quickstart (MG-712)

1. Build Release (agent-ninja-release).
2. `ctest --preset agent-ninja-release -R "^core\.r6_metric_relation_declarations$"` -> passes.
3. After editing declarations: `build/windows-msvc-ninja/Release/mg_core_tests.exe r6_metric_relation_declarations_check --write .`
   regenerates docs/lab/engineering/rounds/round6/metric-relations.md (the hash changes; E41 needs a deviation entry).
