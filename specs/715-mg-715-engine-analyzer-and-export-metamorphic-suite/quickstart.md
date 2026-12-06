# Quickstart: metamorphic verdict suites (MG-715)

From the slot root, after a Release build (agent preset):

1. `ctest --preset agent-ninja-release -R "^core\.r6_mt_"` - three tests pass; each prints its verdict lines and
   `...: OK (...)`.
2. Regenerate a record after a deliberate engine or analyzer change:
   `build/windows-msvc-ninja/Release/mg_core_tests.exe r6_mt_engines_check tests/r6/metamorphic/engines/verdicts.json --write`
   then review the diff of the verdict file in the commit.
3. Determinism: run a check twice with `--write` to a temporary copy; the files are byte-identical.

Expected: no missing verdict; every `fails` carries a counterexample; contracts in [contracts/verdicts.md](contracts/verdicts.md).
